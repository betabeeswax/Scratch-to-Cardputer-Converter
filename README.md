# Scratch to Cardputer Converter

Fresh native Cardputer ADV firmware + Scratch 3 project importer.

## What it does
- Builds firmware for the M5Stack Cardputer ADV (ESP32-S3).
- Includes a browser-based Scratch 3 `.sb3` importer.
- Reads the Scratch project archive, parses `project.json`, and exports a portable `.mbgame` project package.
- Clearly reports unsupported Scratch blocks instead of silently pretending they work.

## Build firmware
GitHub Actions builds `MCAI-Arcade-Cardputer.bin` on pushes to `main` and on manual runs. Download it from the workflow's Artifacts.

## Use the Scratch importer
Open `converter/index.html` in a modern browser (internet is required for the JSZip library), select a Scratch 3 `.sb3` file, then choose **Convert project**. The importer exports a `.mbgame` JSON package containing project metadata, sprites, costumes, and translated supported blocks.

## Current supported Scratch subset
- Events: green flag, key pressed
- Motion: move steps, turn, go to x/y, change x/y, set x/y
- Looks: show, hide, say
- Control: repeat, forever, wait
- Variables and arithmetic are preserved in the intermediate block representation for later runtime support.

Unsupported blocks are listed in the conversion report. Complex Scratch extensions, clones, pen, video sensing, cloud variables, and full Scratch VM behaviour are not supported.

## Hardware
Target: M5Stack Cardputer ADV / ESP32-S3. The firmware is a native ESP32-S3 application; it does not run a micro:bit UF2 file.

## Important
A successful firmware compile proves the firmware builds, not that every Scratch project feature runs on-device. Test imported games against the supported-block report.
