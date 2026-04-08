# Morse

Pebble watchapp for typing **International Morse** with the watch buttons. The decoded text is shown on screen. 

Build targets in [`package.json`](package.json): **aplite**, **basalt**, **chalk**, **diorite**, **emery**, **flint**, **gabbro** (original Pebble through Pebble Time Round 2). Layout uses `PBL_IF_ROUND_ELSE` for round vs rectangular screens. On **round** watches with only three physical buttons, **Select** is whatever the firmware maps (often **Up + Down** together on Pebble Time Round).

- **Up** = dit (·), **Down** = dah (–) (registered on **button press**, not after release, so you can tap quickly)
- **Select** decodes the current pattern into a letter; with an empty pattern, **Select** adds a space
- **Back** exits the app

## Build

```bash
pebble build
pebble install --emulator basalt
# or: aplite | chalk | diorite | emery | flint | gabbro
```

The `.pbw` filename follows your project folder name (see Pebble SDK).

## Screenshots (emulator)

The SDK can grab a PNG straight from the emulator at the correct resolution for each platform:

```bash
# One file per platform: screenshots/aplite.png, basalt.png, …
./take-screenshots.sh

# Or a custom output directory
./take-screenshots.sh ./store-assets/screens

# One-shot: build, install each emulator, save timestamped files under screenshots/
pebble screenshot --all-platforms --no-open
```

Listing screenshots on the Rebble store should be **unframed** (raw emulator captures are fine).

## Store banner (Basalt)

Rebble’s submit flow asks for a **Basalt** banner at **exactly 720×320 px**. This repo includes one at [`store-assets/banner_basalt_720x320.png`](store-assets/banner_basalt_720x320.png).

## Source

- `src/c/morse_codec.*` — ITU Morse patterns
- `src/c/translator_window.c` — UI
- `src/c/morse.c` — entry point

C-only (`enableMultiJS: false`).
