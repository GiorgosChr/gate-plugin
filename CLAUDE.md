# Gate (gate-plugin)

Gate and expander with hysteresis, hold and lookahead. One of nine plugins built on [plugin-core](https://github.com/GiorgosChr/plugin-core); the collection, development guides and Claude Code skills are in [plugins](https://github.com/GiorgosChr/plugins).

Keep this file, `docs/manual.md` and `docs/dsp.md` in step with the code. `docs/test-results.md`, `docs/parameters.md` and `docs/screenshot.png` are generated; never edit them by hand.

## Architecture

| File | Contents |
|---|---|
| `source/Processor.h`, `.cpp` | style table, parameters, presets, signal flow |
| `source/Editor.h`, `.cpp` | history, transfer curve, controls |
| `tests/Tests.cpp` | Plugin-specific measurements, screenshot settings, list of transparent settings |
| `CMakeLists.txt` | One `pc_add_plugin` call |
| `libs/plugin-core` | Submodule: DSP, `PluginBase`, UI kit, test harness, `pc_add_plugin` |
| `libs/JUCE` | Submodule, pinned to 9.0.7 |

`Processor` derives from `pc::PluginBase` and overrides `prepare`, `clear`, `render`, `latency`, `maxLatency` and `createEditor`. The base class handles buses, state, presets, undo, A/B, bypass, metering and the 64-sample grid. `render()` works in place on at most 64 samples of 64-bit audio.

The plugin has an optional stereo sidechain bus; `render()` receives it as the second argument, or null when the host leaves it unconnected.

Parameters are declared in `layout()` at the top of `Processor.cpp` and read through `pc::ParamRef`. **IDs and choice orders are part of saved projects: append, never rename or reorder.** The plugin code `Gate` and manufacturer code `Gchr` must not change either.

`Editor` derives from `pc::EditorBase`. Its constructor must call `open()` as the last statement.

## DSP

### Detector

Peak detection with a fall time per style (3 to 15 ms). The fall bridges the zero crossings of low notes, so a drop-tuned guitar does not open and close the gate in every cycle.

### Curve and state

Downward expansion with a soft knee (the compressor curve of Giannoulis, Massberg and Reiss, mirrored) and limited range. The gate has a state: once open, its threshold is lowered by the hysteresis until the level falls below it.

Opening uses the attack time, closing waits for the hold and then uses the release. All smoothing is in decibels, so the closing sounds even down to the full range.

### Lookahead

With lookahead on, the audio is delayed by 10 ms and the detector by 10 ms minus the knob's value.

## Technical decisions

- Smoothing in decibels rather than in linear gain: a 60 dB closing would otherwise end abruptly.
- Lookahead latency is fixed when on, so the knob can be automated.
- Nothing from ZL-Audio's (A)GPL code is reused, so that this source can be MIT.

## Dependencies

JUCE 9.0.7 (AGPLv3 or commercial) and plugin-core (MIT, includes the Inter typeface under OFL 1.1). See `THIRD_PARTY.md`.

## Build

```sh
git submodule update --init            # not --recursive
cmake -B build && cmake --build build --config Release --parallel
```

When the plugin is part of the `plugins` workspace, that build supplies JUCE and plugin-core, and the submodules here stay empty.

## Testing

```sh
./build/gate-plugin-tests                       # all cases, each in its own process; CPU cases last, alone
./build/gate-plugin-tests --filter=CPU          # cases whose name contains the text
./build/gate-plugin-tests --no-timing           # on shared machines: CPU figures without limits
./build/gate-plugin-tests --report=docs/test-results.md
./build/gate-plugin-tests --parameters=docs/parameters.md
./build/gate-plugin-tests --screenshot=docs/screenshot.png
PC_RECORDINGS=~/some/audio ./build/gate-plugin-tests     # adds real recordings, every preset
```

A failing measurement is a bug until proven otherwise: fix the code, or show that the expectation was wrong and write down why. Do not widen a limit to make a test pass.

## Actual results

2026-12-30, Apple Silicon, macOS: **85 of 85 checks passed**. pluginval 1.0.4 (VST3, strictness 10) and `auval -strict` (AU) passed. Selected figures; the full list is in `docs/test-results.md`:

| Measurement | Result |
|---|---|
| 1:2, input -60 dBFS: gain | -20.000 dB |
| 41.2 Hz, 2 dB above threshold: deviation from the input | -200.000 dB |
| Hysteresis 12 dB: level at which the gate closes | -42.005 dBFS |
| With lookahead: energy of the first 30 ms of each hit | -2.23e-06 dB |
| With lookahead: bleed between hits | -56.851 dB |
| default settings, stereo, 48 kHz: share of one core | 0.121 % |
| default settings, stereo, 192 kHz: share of one core | 0.492 % |

## Known issues

- Release times shorter than one cycle of the note close the gate inside the waveform and are heard as a click. This is inherent in fast gating; lengthen the release or the hold.
- Binaries are not signed or notarised.

## Development history

- 1.0.0 (December 2026): first version.

## Future tasks

- MIDI trigger input and output
- Ducking mode
