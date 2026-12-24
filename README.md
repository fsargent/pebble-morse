# Morse for Pebble

Learn International Morse code one letter at a time, type with the watch buttons, or use your watch’s microphone to decode nearby Morse tones.

[Get Morse on the Pebble Appstore](https://apps.repebble.com/bd7e27f266ad47c6a841bcf7) · [Report a problem](https://github.com/fsargent/pebble-morse/issues) · [License](LICENSE)

**Version 1.1 preview.** The store currently offers 1.0 for button input. The guide, trainer, microphone decoder and editing improvements below are in the 1.1 source build.

| Trainer | Guide | Type | Listen |
| :---: | :---: | :---: | :---: |
| ![Copying the dot and dash for A](store-assets/screens/gabbro_1_trainer.png) | ![C selected in the guide](store-assets/screens/gabbro_2_guide.png) | ![A with R and W as the next choices](store-assets/screens/gabbro_3_type.png) | ![Listen ready at 12 words per minute](store-assets/screens/gabbro_4_listen.png) |

*Pebble Round 2 emulator, version 1.1. Listen requires a microphone and compatible firmware.*

## Your first word

Open **Type**. Press **Up** for a dot, **Down** for a dash, and **Select** after each letter. There’s no timer, so pause as long as you like.

| Letter | Morse | Buttons |
| --- | --- | --- |
| S | · · · | Up × 3, Select |
| O | − − − | Down × 3, Select |
| S | · · · | Up × 3, Select |

You should see **SOS**. Tap Select again for a space. Hold Select for half a second to undo the last mark or, if the pattern is empty, the last character.

The large letter previews your entry. The smaller letters show what the next dot or dash would produce. A **+** means you need more marks to finish the character. An impossible mark gives a short buzz and leaves your pattern intact.

## Learn with the guide and trainer

1. Open **Guide** and scroll with Up and Down. It covers A–Z, digits 0–9, period, comma and question mark.
2. Press **Select** on a character to practice it. Copy the pattern above the line. Your attempt appears below it.
3. Tap **Select** to check your answer. If you miss, try again. The trainer brings that character back for review.
4. After three correct answers, the pattern disappears. Tap **Select** before entering any marks to reveal a hint.

**Back** returns to the guide or main menu. You can switch modes without losing the text you typed. Closing the app clears the session.

## Listen to Morse tones

Grant Morse microphone access in the Pebble phone app. Open **Listen**, set the sender’s speed with Up or Down, then press **Select** to start. Try a steady 600–800 Hz tone at 12 words per minute. Press **Select** again to stop. Back also stops the microphone. Starting a new session clears the transcript.

Audio stays on the watch. Morse processes each frame in memory and never saves or transmits recordings.

The experimental decoder looks for tones between 400 and 1000 Hz in 20 ms frames. It expects standard Morse spacing. Background sounds, extra pauses and uneven keying can cause errors. A question mark can mean an unrecognized character. The decoder has been tested with simulated signals. Real-world microphone accuracy still needs validation.

## Build and test

Use Pebble SDK 4.44 and a C11 compiler. From the project root, run

```sh
sh tests/run.sh
pebble build
pebble install --emulator gabbro
```

Run `bash take-screenshots.sh` to refresh the store images on all seven emulators.

The test suite checks editing and decoding across 200 combinations of speed and pitch with simulated noise. The build targets aplite, basalt, chalk, diorite, emery, flint and gabbro.

- [Watch interface and practice flow](src/c/translator_window.c)
- [Morse alphabet](src/c/morse_codec.c) and [text editor](src/c/editor.c)
- [Microphone decoder](src/c/listener.c)
- [Store screenshots](store-assets/screens)

Created by [Felix Sargent](https://github.com/fsargent).
