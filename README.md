# ClaudeVST

A wavetable synth plugin built with [JUCE](https://juce.com), aimed at cutting-edge EDM / bass / dubstep sound design rather than melodic or acoustic sounds — think aggressive wavetable morphing, wobbling filters, waveshaping distortion, and a UI that borrows Serum's layout without Serum's guts.

Ships as **AU** (macOS) and **VST3** + standalone app (macOS and Windows).

![ClaudeVST main UI](docs/screenshots/main-ui.png)

## Features

**Sound engine**
- Two wavetable oscillators (Sine, Triangle, Saw, Square, Pulse, and two more aggressive "Growl" and "Chaos" wavetables), each with a Wave Select + Morph blend, unison (up to 8 voices), octave/semitone/fine tuning, level, and pan
- Full mipmapping across the keyboard range for alias-free playback at any pitch
- Six filter types: SVF low/high/band-pass, Ladder, Comb, and Formant
- Waveshaping distortion (soft clip, hard clip, wavefold) with automatic oversampling

**Modulation**
- 2 LFOs (Sine, Triangle, Square, Saw, Random Sample & Hold, or **draw your own shape by hand**), tempo-syncable, per-note retrigger
- A dedicated mod envelope, 2 macro knobs, and a 4-slot modulation matrix routing any source to almost any destination
- A live modulation-indicator ring on every knob a mod slot is targeting

**Effects rack**
- Chorus, tempo-synced ping-pong delay, reverb, and a bitcrusher (bit-depth + sample-rate reduction), all in a left-hand sidebar rather than a second tab

**Presets**
- 29 factory presets grouped into Bass, Lead, Pad, Pluck, Synth, and FX categories
- Save your own presets to disk, browse everything from one dropdown
- A one-click Randomize button for instant "what does this sound like" patches

**Playing**
- On-screen piano keyboard
- Full computer-keyboard playing support, always active (no click required) — see [Usage](#usage) below for the key layout

## Requirements

**macOS** (Apple Silicon or Intel)
- [CMake](https://cmake.org) 3.22+
- Xcode Command Line Tools (`xcode-select --install`) — a full Xcode install isn't required
- Git (for the JUCE submodule)

**Windows**
- [CMake](https://cmake.org) 3.22+
- Visual Studio 2022 (Desktop development with C++ workload) or another MSVC toolchain
- Git (for the JUCE submodule)

`CMakeLists.txt` gates everything Apple-specific (the AU format, and the Objective-C++ language needed to build it) behind `if(APPLE)`, so on Windows it builds VST3 and the standalone app only — no AU, since Audio Units don't exist outside Apple platforms.

> **Note:** this project is developed and tested on macOS. The Windows path builds with only portable JUCE APIs (no macOS-specific code anywhere in `Source/`) and the CMake configuration is written to support it, but it hasn't been built/run on an actual Windows machine — if you hit a snag there, please open an issue.

## Building

```bash
git clone --recurse-submodules https://github.com/Its-Abacus/A-VST.git
cd A-VST
cmake -B build
cmake --build build --config Release
```

On Windows, pass a Visual Studio generator explicitly if CMake doesn't pick one by default, e.g. `cmake -B build -G "Visual Studio 17 2022"`.

If you already cloned without `--recurse-submodules`, pull in JUCE afterward with:

```bash
git submodule update --init --recursive
```

This builds JUCE 8.0.14 (pinned via the `JUCE` submodule) plus the plugin. Build artifacts land in:

- `build/ClaudeVST_artefacts/Release/Standalone/ClaudeVST.app` (`ClaudeVST.exe` on Windows)
- `build/ClaudeVST_artefacts/Release/VST3/ClaudeVST.vst3`
- `build/ClaudeVST_artefacts/Release/AU/ClaudeVST.component` (macOS only)

`COPY_PLUGIN_AFTER_BUILD` is enabled, so the VST3 (and AU, on macOS) are also installed straight into the OS's standard plugin folder (`~/Library/Audio/Plug-Ins/` on macOS, `%COMMONPROGRAMFILES%\VST3` on Windows) for any DAW to pick up on its next rescan.

### Running the tests

```bash
cmake --build build --config Release --target ClaudeVSTTests
./build/Tests/ClaudeVSTTests_artefacts/Release/ClaudeVSTTests
```

### Validating the AU (macOS only)

```bash
auval -v aumu Wtb1 Cvst
```

## Usage

### The interface

The left sidebar holds the effects rack (Distortion, Chorus, Delay, Reverb, Bitcrush); the main area holds two oscillator panels, the filter, the amp envelope, both LFOs, the mod envelope, macros, and the mod matrix. Every panel has a live display above its controls (wavetable shape, envelope curve, LFO shape, or filter response) that updates in real time as you turn knobs.

### Playing notes

Click the on-screen piano, or just type — the computer keyboard always plays notes, no click required first. The layout is a continuous span rather than FL Studio's overlapping two-octave scheme, with **Q landing on middle C**:

```
Black keys:  S D   G H   K L   2 3   5 6 7   9 0
White keys: Z X C V B N M , . / Q W E R T Y U I O P
                                 ^
                            middle C
```

`Page Up` / `Page Down` shift the whole keyboard up or down an octave.

### Oscillators

Click directly on an oscillator's wavetable display to pick its base wave from a popup (Sine, Triangle, Saw, Square, Pulse, Growl, Chaos). The **Morph** knob then blends from that wave toward the next one in the list — it no longer *is* the wave selector, so you can automate or modulate Morph independently of which wave you started from.

### Modulation & custom LFO shapes

![Drawing a custom LFO shape](docs/screenshots/custom-lfo.png)

Set an LFO's **Shape** dropdown to **Custom**, then click-and-drag directly on that LFO's display to paint a one-cycle waveform by hand. Double-click to reset it back to a plain sine. The shape is shared by anything modulated by that LFO, and is saved with your project and with any preset you save.

Route modulation via the four mod slots: pick a **Source** (LFO 1/2, Mod Envelope, Macro 1/2), a **Destination** (almost any oscillator, filter, or envelope parameter), and a **Depth**. Any knob currently being modulated shows a small ring around it.

### Presets

![Preset browser dropdown](docs/screenshots/preset-dropdown.png)

The preset bar's dropdown groups everything by category (Bass, Lead, Pad, Pluck, Synth, FX), with your own saved presets listed separately at the bottom under "User". Use `<` / `>` to step through presets, **Save** to name and store the current patch to disk (`~/Library/ClaudeVST/Presets/`), and **Rand** to roll a completely fresh random patch — oscillators, filter, envelopes, LFOs, mod routing, and effects all get randomized at once, with a few light guardrails so results stay generally usable (oscillator levels stay audible, effects aren't all switched on simultaneously, LFOs never land on your drawn Custom shape by chance).

## Project structure

```
Source/
  PluginProcessor.*        AudioProcessor: parameter state, presets, DSP graph
  PluginEditor.*            Top-level UI layout
  ComputerKeyboardBar.*      Computer-keyboard-to-MIDI mapping
  Parameters/                Parameter IDs, layout, and the factory preset bank
  DSP/
    Wavetable/                Mipmapped wavetable generation + oscillator
    Voice/                    Per-voice oscillator/filter/synth voice
    Filter/                   Multi-type filter wrapper
    Modulation/                LFO, mod matrix, custom LFO shape storage
    Distortion/, Effects/       Waveshaper and the effects rack
  UI/                         Custom look-and-feel and all display/panel widgets
Tests/                        JUCE UnitTest-based DSP and processor tests
```

## Acknowledgments

Built on [JUCE](https://juce.com) 8.0.14. Not affiliated with Xfer Records or Serum.
