#include <M5Cardputer.h>
#include <ArduinoJson.h>

static const char *APP_NAME = "Scratch Arcade";
static const char *APP_VERSION = "0.1.0";
uint32_t frameCount = 0;
uint32_t lastFpsAt = 0;
uint16_t fps = 0;
String statusLine = "Ready";

void drawScreen() {
  auto &d = M5Cardputer.Display;
  d.fillScreen(0x1082);
  d.setTextColor(TFT_WHITE, 0x1082);
  d.setTextSize(2);
  d.setCursor(8, 8);
  d.println(APP_NAME);
  d.setTextSize(1);
  d.setTextColor(0x7DDF, 0x1082);
  d.setCursor(8, 34);
  d.printf("Cardputer ADV  |  v%s", APP_VERSION);
  d.drawFastHLine(8, 50, d.width() - 16, 0x4A69);
  d.setTextColor(TFT_WHITE, 0x1082);
  d.setCursor(8, 62);
  d.println("Native Scratch game runtime");
  d.setTextColor(0xBDF7, 0x1082);
  d.setCursor(8, 82);
  d.println("Import .sb3 with the web converter.");
  d.setCursor(8, 96);
  d.println("Export .mbgame, then load support");
  d.setCursor(8, 108);
  d.println("will be added in the next runtime stage.");
  d.setTextColor(0x7DDF, 0x1082);
  d.setCursor(8, d.height() - 14);
  d.printf("%s | FPS %u", statusLine.c_str(), fps);
}

void setup() {
  auto cfg = M5.config();
  M5Cardputer.begin(cfg, true);
  M5Cardputer.Display.setRotation(1);
  M5Cardputer.Display.setBrightness(140);
  drawScreen();
}

void loop() {
  M5Cardputer.update();
  frameCount++;
  const uint32_t now = millis();
  if (now - lastFpsAt >= 1000) {
    fps = frameCount;
    frameCount = 0;
    lastFpsAt = now;
    drawScreen();
  }

  if (M5Cardputer.Keyboard.isChange() && M5Cardputer.Keyboard.isPressed()) {
    auto state = M5Cardputer.Keyboard.keysState();
    if (!state.word.empty()) {
      statusLine = String("Key: ") + state.word[0];
      drawScreen();
    }
  }
  delay(5);
}
