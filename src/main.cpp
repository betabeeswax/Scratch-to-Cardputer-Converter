#include <M5Cardputer.h>
#include <ArduinoJson.h>
#include <SPI.h>
#include <SD.h>
#include <math.h>
#include <vector>

#define SD_CS 12
#define SD_SCK 40
#define SD_MISO 39
#define SD_MOSI 14
#define MAX_GAMES 40
#define MAX_STEPS 500

String games[MAX_GAMES];
int gameCount = 0;
int selectedGame = 0;
bool sdReady = false;
bool gameRunning = false;
bool quitRequested = false;
String statusLine = "Starting...";
JsonDocument gameDoc;
JsonObject blocks;
JsonArray targets;
float actorX = 0, actorY = 0, actorDirection = 90, actorSize = 100;
bool actorVisible = true;
String actorName = "Sprite";
String speech = "";
uint32_t lastFrame = 0;

static const uint16_t BG = 0x1082;
static const uint16_t ACCENT = 0x5D9F;
static const uint16_t MUTED = 0x7DDF;

void drawHeader(const char *title) {
  auto &d = M5Cardputer.Display;
  d.fillScreen(BG);
  d.setTextColor(TFT_WHITE, BG);
  d.setTextSize(strlen(title) > 18 ? 1 : 2);
  d.setCursor(8, strlen(title) > 18 ? 11 : 7);
  d.println(title);
  d.drawFastHLine(8, 31, d.width() - 16, ACCENT);
}

void scanGames() {
  gameCount = 0;
  if (!sdReady) return;
  SD.mkdir("/Games");
  File dir = SD.open("/Games");
  if (!dir || !dir.isDirectory()) return;
  File entry = dir.openNextFile();
  while (entry && gameCount < MAX_GAMES) {
    String name = String(entry.name());
    if (!entry.isDirectory() && name.endsWith(".mbgame")) {
      if (!name.startsWith("/")) name = "/Games/" + name;
      games[gameCount++] = name;
    }
    entry.close();
    entry = dir.openNextFile();
  }
  dir.close();
}

void drawMenu() {
  drawHeader("Scratch to Cardputer");
  auto &d = M5Cardputer.Display;
  d.setTextSize(1);
  d.setTextColor(MUTED, BG);
  d.setCursor(9, 39);
  d.println(sdReady ? "microSD: ready  |  /Games" : "microSD not found");
  if (!sdReady) {
    d.setCursor(9, 58); d.println("Insert a microSD card and restart.");
    d.setCursor(9, 74); d.println("Use FAT32 format.");
  } else if (!gameCount) {
    d.setCursor(9, 58); d.println("No .mbgame files found.");
    d.setCursor(9, 74); d.println("Copy games into the Games folder.");
  } else {
    for (int i = 0; i < gameCount && i < 5; ++i) {
      d.setCursor(9, 54 + i * 15);
      d.setTextColor(i == selectedGame ? TFT_BLACK : TFT_WHITE,
                     i == selectedGame ? ACCENT : BG);
      String name = games[i].substring(games[i].lastIndexOf('/') + 1);
      if (name.length() > 32) name = name.substring(0, 29) + "...";
      d.printf("%c %s", i == selectedGame ? '>' : ' ', name.c_str());
    }
    d.setTextColor(MUTED, BG);
    d.setCursor(9, 116);
    d.println("W/S or arrows: select  ENTER: play");
    d.setCursor(9, 129);
    d.println("R: rescan  |  In game: Q = menu");
  }
  d.setTextColor(MUTED, BG);
  d.setCursor(9, 128);
  d.print(statusLine);
}

void renderActor() {
  auto &d = M5Cardputer.Display;
  d.fillScreen(BG);
  d.setTextSize(1);
  d.setTextColor(MUTED, BG);
  d.setCursor(5, 3);
  d.printf("%s  |  Q: menu", actorName.c_str());
  if (actorVisible) {
    int cx = d.width() / 2 + (int)actorX;
    int cy = d.height() / 2 - (int)actorY;
    int radius = constrain((int)(7 * actorSize / 100.0f), 3, 22);
    d.fillCircle(cx, cy, radius, ACCENT);
    int noseX = cx + (int)(cos(actorDirection * PI / 180.0f) * radius);
    int noseY = cy - (int)(sin(actorDirection * PI / 180.0f) * radius);
    d.fillCircle(noseX, noseY, 2, TFT_WHITE);
    d.drawCircle(cx, cy, radius, TFT_WHITE);
  }
  if (speech.length()) {
    d.fillRoundRect(8, d.height() - 31, d.width() - 16, 23, 4, TFT_WHITE);
    d.setTextColor(TFT_BLACK, TFT_WHITE);
    d.setCursor(13, d.height() - 24);
    String msg = speech;
    if (msg.length() > 34) msg = msg.substring(0, 31) + "...";
    d.print(msg);
  }
}

String fieldValue(JsonObject block, const char *field) {
  JsonVariant v = block["fields"][field];
  if (v.is<JsonArray>()) return v[1] | "";
  if (v.is<const char*>()) return v.as<String>();
  return "";
}

JsonVariant inputValue(JsonObject block, const char *input) {
  JsonVariant v = block["inputs"][input];
  if (!v.is<JsonArray>() || v.as<JsonArray>().size() < 2) return JsonVariant();
  JsonVariant data = v[1];
  if (data.is<JsonArray>()) {
    JsonArray a = data.as<JsonArray>();
    if (a.size() > 1 && a[1].is<JsonVariant>()) return a[1];
    if (a.size() > 1) return a[1];
  }
  if (data.is<const char*>()) {
    const char *id = data.as<const char*>();
    if (blocks.containsKey(id)) return blocks[id];
  }
  return data;
}

float numberInput(JsonObject block, const char *name, float fallback = 0) {
  JsonVariant v = inputValue(block, name);
  if (v.is<float>() || v.is<int>()) return v.as<float>();
  if (v.is<const char*>()) return v.as<String>().toFloat();
  return fallback;
}

String textInput(JsonObject block, const char *name, const String &fallback = "") {
  JsonVariant v = inputValue(block, name);
  if (v.is<const char*>()) return v.as<String>();
  if (v.is<float>() || v.is<int>()) return String(v.as<float>());
  return fallback;
}

bool pollQuit() {
  M5Cardputer.update();
  return M5Cardputer.Keyboard.isKeyPressed('q') ||
         M5Cardputer.Keyboard.isKeyPressed('Q');
}

std::vector<String> readScratchKeys() {
  std::vector<String> result;
  auto k = M5Cardputer.Keyboard.keysState();
  bool hasW = false, hasA = false, hasS = false, hasD = false;
  for (char c : k.word) {
    String key(c);
    key.toLowerCase();
    result.push_back(key);
    if (key == "w") hasW = true;
    if (key == "a") hasA = true;
    if (key == "s") hasS = true;
    if (key == "d") hasD = true;
  }
  if (M5Cardputer.Keyboard.isKeyPressed(' ')) result.push_back("space");
  if (k.enter) result.push_back("enter");
  // WASD are no-Fn substitutes for Scratch arrow keys. Keep the letter
  // event too, so projects using either control style can respond.
  if (hasW) result.push_back("up arrow");
  if (hasS) result.push_back("down arrow");
  if (hasA) result.push_back("left arrow");
  if (hasD) result.push_back("right arrow");
  if (M5Cardputer.Keyboard.isKeyPressed(KEY_TAB)) result.push_back("tab");
  if (M5Cardputer.Keyboard.isKeyPressed(KEY_BACKSPACE)) result.push_back("backspace");
  if (k.del) result.push_back("delete");
  return result;
}

bool keyInList(const std::vector<String> &keys, const String &wanted) {
  for (const String &key : keys) if (key == wanted) return true;
  return false;
}

String scratchKeyName(String key) {
  key.trim();
  key.toLowerCase();
  if (key == "up") return "up arrow";
  if (key == "down") return "down arrow";
  if (key == "left") return "left arrow";
  if (key == "right") return "right arrow";
  if (key == "return") return "enter";
  if (key == "any key") return "any";
  return key;
}

void runStack(const char *firstId, int depth = 0);

void dispatchScratchKeyEvents(const std::vector<String> &newKeys) {
  for (const String &pressed : newKeys) {
    for (JsonPair p : blocks) {
      JsonObject b = p.value().as<JsonObject>();
      if (!(bool)(b["topLevel"] | false)) continue;
      if (String((const char*)(b["opcode"] | "")) != "event_whenkeypressed") continue;
      String wanted = scratchKeyName(fieldValue(b, "KEY_OPTION"));
      if (wanted == pressed || wanted == "any") {
        String id = p.key().c_str();
        runStack(id.c_str());
        renderActor();
        if (quitRequested) return;
      }
    }
  }
}

void runStack(const char *firstId, int depth) {
  if (!firstId || depth > 12) return;
  String current = firstId;
  int steps = 0;
  while (current.length() && steps++ < MAX_STEPS && !quitRequested) {
    if (pollQuit()) { quitRequested = true; break; }
    if (!blocks.containsKey(current)) break;
    JsonObject b = blocks[current];
    String op = b["opcode"] | "";
    String next = b["next"] | "";

    if (op == "motion_movesteps") {
      float n = numberInput(b, "STEPS");
      actorX += cos(actorDirection * PI / 180.0f) * n;
      actorY += sin(actorDirection * PI / 180.0f) * n;
      renderActor();
    } else if (op == "motion_turnright") {
      actorDirection += numberInput(b, "DEGREES");
      renderActor();
    } else if (op == "motion_turnleft") {
      actorDirection -= numberInput(b, "DEGREES");
      renderActor();
    } else if (op == "motion_gotoxy") {
      actorX = numberInput(b, "X"); actorY = numberInput(b, "Y"); renderActor();
    } else if (op == "motion_changexby") {
      actorX += numberInput(b, "DX"); renderActor();
    } else if (op == "motion_changeyby") {
      actorY += numberInput(b, "DY"); renderActor();
    } else if (op == "motion_setx") {
      actorX = numberInput(b, "X"); renderActor();
    } else if (op == "motion_sety") {
      actorY = numberInput(b, "Y"); renderActor();
    } else if (op == "looks_show") {
      actorVisible = true; renderActor();
    } else if (op == "looks_hide") {
      actorVisible = false; renderActor();
    } else if (op == "looks_say") {
      speech = textInput(b, "MESSAGE"); renderActor();
    } else if (op == "control_wait") {
      float seconds = constrain(numberInput(b, "DURATION"), 0, 10);
      uint32_t until = millis() + (uint32_t)(seconds * 1000);
      while ((int32_t)(until - millis()) > 0 && !quitRequested) {
        if (pollQuit()) quitRequested = true;
        delay(10);
      }
    } else if (op == "control_repeat" || op == "control_forever") {
      String sub = "";
      JsonVariant sv = inputValue(b, "SUBSTACK");
      if (sv.is<JsonObject>()) sub = sv["id"] | "";
      else if (sv.is<const char*>()) sub = sv.as<String>();
      int count = op == "control_forever" ? 200 : constrain((int)numberInput(b, "TIMES"), 0, 200);
      for (int i = 0; i < count && !quitRequested; ++i) {
        if (pollQuit()) { quitRequested = true; break; }
        if (sub.length()) runStack(sub.c_str(), depth + 1);
        if (op == "control_forever") delay(10);
      }
    }
    current = next;
  }
}

bool loadAndRun(const String &path) {
  File file = SD.open(path, FILE_READ);
  if (!file) { statusLine = "Cannot open game"; return false; }
  if (file.size() > 1500000) { file.close(); statusLine = "Game too large (1.5 MB max)"; return false; }
  gameDoc.clear();
  DeserializationError err = deserializeJson(gameDoc, file);
  file.close();
  if (err) { statusLine = String("Bad .mbgame: ") + err.c_str(); return false; }
  if (String((const char*)(gameDoc["format"] | "")) != "mbgame") {
    statusLine = "Not an .mbgame file"; return false;
  }
  targets = gameDoc["targets"].as<JsonArray>();
  if (targets.isNull() || targets.size() == 0) { statusLine = "Game has no sprites"; return false; }
  JsonObject actor;
  for (JsonObject t : targets) if (!(bool)(t["isStage"] | false)) { actor = t; break; }
  if (actor.isNull()) actor = targets[0];
  actorName = actor["name"] | "Sprite";
  actorX = actor["x"] | 0.0f; actorY = actor["y"] | 0.0f;
  actorDirection = actor["direction"] | 90.0f;
  actorSize = actor["size"] | 100.0f;
  actorVisible = actor["visible"] | true;
  speech = "";
  blocks = actor["blocks"].as<JsonObject>();
  if (blocks.isNull()) { statusLine = "No blocks in this sprite"; return false; }

  drawHeader("Starting game...");
  M5Cardputer.Display.setTextSize(1);
  M5Cardputer.Display.setCursor(8, 48);
  M5Cardputer.Display.println(actorName);
  delay(400);
  renderActor();
  quitRequested = false;
  // Run green-flag scripts first.
  for (JsonPair p : blocks) {
    JsonObject b = p.value().as<JsonObject>();
    if ((bool)(b["topLevel"] | false) && String((const char*)(b["opcode"] | "")) == "event_whenflagclicked") {
      String id = p.key().c_str();
      runStack(id.c_str());
      renderActor();
    }
    if (quitRequested) break;
  }
  // Dispatch Scratch "when key pressed" events on fresh key-downs.
  std::vector<String> previousKeys;
  while (!quitRequested) {
    M5Cardputer.update();
    auto state = M5Cardputer.Keyboard.keysState();
    if (M5Cardputer.Keyboard.isKeyPressed('q') || M5Cardputer.Keyboard.isKeyPressed('Q')) { quitRequested = true; break; }
    std::vector<String> currentKeys = readScratchKeys();
    std::vector<String> newKeys;
    for (const String &key : currentKeys) {
      if (!keyInList(previousKeys, key)) newKeys.push_back(key);
    }
    if (!newKeys.empty()) dispatchScratchKeyEvents(newKeys);
    previousKeys = currentKeys;
    delay(8);
  }
  return true;
}

void setup() {
  auto cfg = M5.config();
  M5Cardputer.begin(cfg, true);
  M5Cardputer.Display.setRotation(1);
  M5Cardputer.Display.setBrightness(140);
  SPI.begin(SD_SCK, SD_MISO, SD_MOSI, SD_CS);
  sdReady = SD.begin(SD_CS, SPI, 25000000);
  if (sdReady) {
    SD.mkdir("/Games");
    scanGames();
    statusLine = "Ready";
  } else statusLine = "Insert microSD";
  drawMenu();
}

void loop() {
  M5Cardputer.update();
  if (M5Cardputer.Keyboard.isChange() && M5Cardputer.Keyboard.isPressed()) {
    auto k = M5Cardputer.Keyboard.keysState();
    bool moved = false;
    for (char c : k.word) {
      if ((c == 'w' || c == 'W') && selectedGame > 0) { selectedGame--; moved = true; }
      else if ((c == 's' || c == 'S') && selectedGame + 1 < gameCount) { selectedGame++; moved = true; }
      else if (c == 'r' || c == 'R') { scanGames(); selectedGame = 0; moved = true; }
    }
    if (moved) drawMenu();
    if (k.enter && sdReady && gameCount > 0) {
      statusLine = "Loading...";
      drawMenu();
      bool ok = loadAndRun(games[selectedGame]);
      statusLine = ok ? "Game ended" : statusLine;
      scanGames();
      drawMenu();
    }
  }
  delay(10);
}
