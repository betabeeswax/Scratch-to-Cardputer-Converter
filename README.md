# Scratch to Cardputer Converter

A simple, standalone `.mbgame` player for the M5Stack Cardputer ADV, plus a browser-based Scratch 3 converter. This firmware is **not an operating system**: it boots straight into the game list and runs `.mbgame` files from microSD.

## The Cardputer is an MBGames player

When powered on, the firmware opens the game list directly. Choose a `.mbgame` file and press Enter to play; press Q to return to the list. There is no MCAI OS, desktop, app launcher, or operating-system layer.

## Put games on the Cardputer

1. Format a microSD card as FAT32.
2. Create a folder named `Games` on the card (the firmware also creates it).
3. Copy converted `.mbgame` files into that folder.
4. Insert the card into the Cardputer ADV and turn it on.
5. Select a game with **W/S**, press **Enter** to run it, and press **Q** to return to the game list.

The firmware reads games from `/Games` on the microSD card. It does not load games from the USB drive or internal flash yet.

## Use the Scratch importer

Open the [Scratch to Cardputer converter](https://betabeeswax.github.io/Scratch-to-Cardputer-Converter/), select a Scratch 3 `.sb3` project, then choose **Convert project**. The browser exports a `.mbgame` JSON package.

## Current runtime support

The first interpreter stage can load a `.mbgame` JSON file and execute a limited set of blocks for the first non-stage sprite. Keyboard input includes letters, digits, punctuation, Space, Enter, Tab, and Backspace/Delete. **No Fn layer is needed for game controls:** W/A/S/D also trigger Scratch Up/Left/Down/Right arrow-key events, while still triggering their normal W/A/S/D letter events. In the game menu, use W/S to select, Enter to launch, and R to rescan. In a game, press Q to return to the menu.

Supported Scratch block types:
- Green-flag scripts
- Key-pressed scripts for typed keys
- Move steps, turn left/right, go to x/y, change x/y, set x/y
- Show, hide, say
- Wait, repeat, forever (forever loops are capped to keep the device responsive)

The current on-device renderer uses a simple circle placeholder for the sprite. It does **not** draw the embedded Scratch costume images yet. Multiple sprites, clone behavior, collision detection, sounds, pen, broadcasts, variables, operators, and most other Scratch features are not implemented in this first runtime stage. The converter preserves and reports block types, but preservation does not mean the firmware can execute every block.

## Build firmware

GitHub Actions builds `Scratch-to-Cardputer.bin` on pushes to `main` and on manual runs. Download the firmware from the repository's [Releases](https://github.com/betabeeswax/Scratch-to-Cardputer-Converter/releases) page after the build completes.

## Hardware

Target: M5Stack Cardputer ADV / ESP32-S3. The microSD card uses SPI pins SCK 40, MISO 39, MOSI 14, CS 12. This is native ESP32-S3 firmware, not a micro:bit UF2.
