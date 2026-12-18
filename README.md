# NzChordz

*English · [Español](README.es.md)*

Eight chord pads that play another instrument. You give each pad a chord (root, type, inversion and octave), and hitting the pad sends that chord as MIDI notes to whatever instrument is listening. VST3 for macOS, built in C++ with [JUCE](https://juce.com). A companion to [NzDrum](https://github.com/SantiagoArcucci/NzDrum).

NzChordz makes no sound of its own.

## How to use it

- **Pick a chord:** under each pad, the menus set the root (C to B), the type, the inversion and the octave. The pad shows the chord's name (`Fmaj7`, `Gm7`, `Am7/G`) and the exact notes it sends.
- **Types:** maj, m, dim, aug, sus2, sus4, 6, m6, 7, maj7, m7, m7b5, dim7, m(maj7), add9, m(add9), 9, maj9 and m9.
- **Inversions:** `Root` plays the chord from the root up. `Inv 1` moves the lowest note up an octave, `Inv 2` the two lowest, and so on. The name shows the new bass note as a slash chord (`C/E`).
- **Octave:** the octave of the root before inverting, in Studio Pro's naming (C3 is middle C, MIDI 60).
- **Playing:**
  - **Computer keyboard:** `Q W E R` play pads 1 to 4 and `A S D F` pads 5 to 8, like the layout on screen. Click the NzChordz window first so it gets the keys. The chord sounds while the key is down.
  - **Mouse:** click and hold a pad.
  - **MIDI:** notes C1 to G1 (36 to 43) play pads 1 to 8, with the velocity you play. Any other note passes through untouched, so a keyboard can also play the instrument directly.
- **Velocity:** the slider in the header sets the velocity for the mouse and the computer keyboard. It's a host parameter.
- **Two pads at once:** when two held chords share a note, it's sent once and only stops when the last pad using it is released.
- **Presets:** `Save...` writes the 8 chords to a `.nzchordz` file (by default in `Documents/NzChordz Presets`), and `Load...` reads one back. The header shows the name of the last preset saved or loaded. Studio Pro's own preset menu for the plugin works too.
- **Saving:** the Studio Pro session stores the 8 chords, the velocity, the preset name and the window size.
- **Window size:** drag the bottom right corner (75 % to 200 %).

## Using it in Fender Studio Pro

Studio Pro doesn't load third-party MIDI effects in its Note FX slot, so NzChordz goes on a track of its own, and the instrument's track takes it as its MIDI input:

1. Drag **NzChordz** onto a new instrument track.
2. Make (or pick) the track of the instrument you want to play, for example Mai Tai.
3. In that track's **input** selector (in the track header or the Inspector), choose **NzChordz** instead of your keyboard.
4. Turn on **monitoring** (the speaker button) on that instrument track so you hear it, and leave it on. With Studio Pro's "Instrument Input Follows Selection" option, selecting another track (the NzChordz one, for example) turns that track's monitoring off, so it goes quiet. Turn it on by hand, or switch the option off in Preferences > Advanced > Devices.
5. Play the pads. To record, arm the **instrument** track and press record: the chord notes land on it, ready to edit in the piano roll.

To play a different instrument, switch the input of the other track to NzChordz, or set several tracks to listen to it at once.

If you play the pads from a MIDI keyboard, the NzChordz track needs that keyboard as its input, with monitoring on.

### About the computer keyboard

Some hosts get the key even when the plugin uses it, and several of these letters are Studio Pro shortcuts (Q is quantize, for example). If that gets in the way, play the pads from MIDI (C1 to G1): a MIDI keyboard, or Studio Pro's on-screen QWERTY keyboard.

## Installing

Download the zip from the [latest release](https://github.com/SantiagoArcucci/NzChordz/releases/latest) and follow the `INSTALL.txt` inside it. In short:

1. Copy `NzChordz.vst3` to `~/Library/Audio/Plug-Ins/VST3`.
2. The build isn't signed with an Apple Developer ID, so macOS blocks it. Remove the quarantine mark in Terminal:
   ```bash
   xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/NzChordz.vst3
   ```
3. Restart the DAW or rescan plugins.

Requires macOS 11 or later (Apple Silicon or Intel).

## Building (macOS)

Requirements: Xcode with the Command Line Tools and CMake 3.22 or later (`brew install cmake`). CMake downloads JUCE 9.0.5 the first time.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --target NzChordz_VST3 --parallel
```

When it finishes, the plugin is copied to `~/Library/Audio/Plug-Ins/VST3/NzChordz.vst3`. To skip the copy, configure with `-DNZCHORDZ_COPY_AFTER_BUILD=OFF`.

## Tests

The tests check the chord notes and names, the MIDI that comes out for pads hit from MIDI, the mouse and the keyboard, shared notes between pads, and saving and loading state and presets:

```bash
cmake --build build --target NzChordzTests --parallel
./build/NzChordzTests_artefacts/Release/NzChordzTests
```

`NzChordzTests --snapshot ui.png 2` renders the window to a PNG at 2x without a DAW.

## CI

Every push and pull request builds the universal VST3 on GitHub Actions, runs the tests, validates it with [pluginval](https://github.com/Tracktion/pluginval) and uploads it as an artifact. Pushing a tag like `v0.1.0` that matches the version in `CMakeLists.txt` and has a section in `CHANGELOG.md` publishes a GitHub Release with the zip.

## License

GPLv3 (see `LICENSE`). JUCE is used under the AGPLv3, so the compiled plugin is distributed under the terms of the AGPLv3.
