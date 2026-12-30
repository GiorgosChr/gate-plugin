# Gate

Gate and expander with hysteresis, hold and lookahead. VST3, Audio Unit, LV2 and standalone, for macOS, Windows and Linux. Part of the [plugins](https://github.com/GiorgosChr/plugins) collection.

![Gate](docs/screenshot.png)

[![Build](https://github.com/GiorgosChr/gate-plugin/actions/workflows/build.yml/badge.svg)](https://github.com/GiorgosChr/gate-plugin/actions/workflows/build.yml)

## Features

- Five styles: Classic, Vocal, Drums, Guitar, Expander
- Hysteresis against chattering
- Lookahead up to 10 ms
- Sidechain low and high cut, external sidechain, sidechain listening
- Ratio from gentle expansion to a hard gate, adjustable range
- Scrolling level history and live transfer curve
- Presets, undo, A/B comparison, resizable window, latency-compensated bypass
- 64-bit processing, 44.1 to 192 kHz, no allocations or locks on the audio thread

## Build

You need CMake 3.22 or newer and a C++20 compiler (Xcode 14, Visual Studio 2022 or GCC 11 and newer).

```sh
git clone --recursive --shallow-submodules https://github.com/GiorgosChr/gate-plugin.git
cd gate-plugin
cmake -B build
cmake --build build --config Release --parallel
```

The plugins appear under `build/gate-plugin_artefacts/Release`. Add `-DPC_COPY_PLUGINS=ON` to the first `cmake` command to install them into your user plugin folders as well.

On Linux, install JUCE's dependencies first: `libasound2-dev libfreetype-dev libfontconfig1-dev libx11-dev libxcomposite-dev libxcursor-dev libxext-dev libxi-dev libxinerama-dev libxrandr-dev libxrender-dev`.

## Test

```sh
./build/gate-plugin-tests            # everything, in parallel
./build/gate-plugin-tests --filter=CPU
```

The latest recorded run passed 85 of 85 checks. Every measurement, with its limit, is in [docs/test-results.md](docs/test-results.md).

## Documentation

- [Manual](docs/manual.md)
- [Parameters and presets](docs/parameters.md)
- [DSP reference](docs/dsp.md)
- [Measured results](docs/test-results.md)
- [CLAUDE.md](CLAUDE.md): architecture, decisions, known issues, plans

## Licence

The source code in this repository is under the [MIT licence](LICENSE).

It is built with [JUCE](https://juce.com), whose modules are available under the AGPLv3 or a commercial JUCE licence. **Compiled plugins contain JUCE.** Without a commercial JUCE licence, distribute binaries under the terms of the AGPLv3, which includes offering the complete source. See [THIRD_PARTY.md](THIRD_PARTY.md).
