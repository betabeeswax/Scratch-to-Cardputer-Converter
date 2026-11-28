# Scratch to Cardputer Converter

Native Cardputer ADV firmware with a browser-based Scratch 3 importer and an early on-device `.mbgame` interpreter.

## Put games on the Cardputer

1. Format a microSD card as FAT32.
2. Create a folder named `Games` on the card (the firmware also creates it).
3. Copy converted `.mbgame` files into that folder.
4. Insert the card into the Cardputer ADV and turn it on.
5. Select a game with **W/S**, press **Enter** to run it, and press **Q** to return to the game list.

The firmware reads games from `/Games` on the microSD card. It does not load games from the USB drive or internal flash yet.

## Use the Scratch importer

Open the [web converter](https://betabeeswax.github.io/Scratch-to-Cardputer-Converter/converter/), select a Scratch 3 `.sb3` project, then choose **Convert project**. The browser exports a `.mbgame` JSON package.

## Current runtime support

The first interpreter stage can load a `.mbgame` JSON file and execute a limited set of blocks for the first non-stage sprite. Keyboard input includes letters, digits, punctuation, Space, Enter, Tab, Backspace/Delete, Escape, and the Cardputer's Fn-layer arrow keys. Scratch `when key pressed` scripts are triggered when a matching key is pressed; `any` is also supported. In the game menu, use W/S or the Fn-layer Up/Down arrows, Enter to launch, and R to rescan. In a game, use Fn+grave/Esc to return to the menu.

Supported Scratch block types:
- Green-flag scripts
- Key-pressed scripts for typed keys
- Move steps, turn left/right, go to x/y, change x/y, set x/y
- Show, hide, say
- Wait, repeat, forever (forever loops are capped to keep the device responsive)

The current on-device renderer uses a simple circle placeholder for the sprite. It does **not** draw the embedded Scratch costume images yet. Multiple sprites, clone behavior, collision detection, sounds, pen, broadcasts, variables, operators, and most other Scratch features are not implemented in this first runtime stage. The converter preserves and reports block types, but preservation does not mean the firmware can execute every block.

## Build firmware

GitHub Actions builds `MCAI-Arcade-Cardputer.bin` on pushes to `main` and on manual runs. Download the firmware from the repository's [Releases](https://github.com/betabeeswax/Scratch-to-Cardputer-Converter/releases) page after the build completes.

## Hardware

Target: M5Stack Cardputer ADV / ESP32-S3. The microSD card uses SPI pins SCK 40, MISO 39, MOSI 14, CS 12. This is native ESP32-S3 firmware, not a micro:bit UF2.
