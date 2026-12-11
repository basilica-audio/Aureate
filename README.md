<p align="center"><img src="docs/assets/icon.png" alt="Aureate icon" width="160"/></p>

# Aureate

A saturation and bus-compression plugin for strings, brass, choir and other layered or bussed material. AU, VST3 and Standalone.

[![CI](https://github.com/basilica-audio/aureate/actions/workflows/ci.yml/badge.svg)](https://github.com/basilica-audio/aureate/actions/workflows/ci.yml)
[![License: AGPL v3](https://img.shields.io/badge/License-AGPL%20v3-blue.svg)](https://www.gnu.org/licenses/agpl-3.0)

> **Pre-1.0.** Binaries for macOS and Windows are on the [Releases](../../releases) page. macOS builds are signed with a Developer ID certificate, notarized and stapled; Windows builds are not code-signed. Breaking changes are possible until v1.0.0.

<!-- ==BEGIN BODY== -->
## Features

- **Saturator**, 4x oversampled, with three characters (Tape: tanh; Console: soft knee; Valve: exponential).
- **Drive** (0-24 dB), **Warmth** (asymmetry, high-frequency rolloff and an 80 Hz bump) and **Bias** (extra asymmetry).
- **Glue compressor** ahead of Drive, with VCA and Vari-Mu laws, stepped ratio, attack and release, makeup and a sidechain high-pass. Off by default.
- **Iron** transformer stage, off at 0%.
- **Tone** (low/high shelf pair), **HF Trim** and **LF Trim**.
- **Wow**, **Flutter** and **Hiss**, off by default.
- **Quality** (Classic or HQ anti-aliasing), **Auto Gain**, latency-compensated **Mix** and **Output**.
- 14 factory presets, user presets, and a preset bar localised in German.
- Mono and stereo. Latency is reported to the host.

Some parameters have no control on the plugin panel; see the [manual](docs/manual.md#the-editor).

## Signal flow

```
input -> Wow/Flutter -> Glue compressor -> Drive
      -> [4x oversampled: Warmth low-pass -> head bump -> saturator -> Iron
         -> Tone -> HF/LF Trim -> Hiss]
      -> downsample -> Auto Gain -> Dry/Wet Mix -> Output -> output
```

## Roadmap

Tracked in GitHub [milestones](../../milestones) and [issues](../../issues).
<!-- ==END BODY== -->

## Documentation

- [`docs/manual.md`](docs/manual.md) — the user manual: what every control does, and how to use it
- [`docs/presets.md`](docs/presets.md) — what each factory preset is for
- [`CHANGELOG.md`](CHANGELOG.md) — what shipped in each release
- [`docs/architecture.md`](docs/architecture.md) — DSP design, latency and real-time safety
- [Aureate on basilica-audio.github.io](https://basilica-audio.github.io/website/aureate/) — the product page (English and German)

## Installation

Download the archive for your platform from the [Releases](../../releases) page and copy the plugin bundles into the standard locations. Each archive also contains the Standalone application. The macOS build is universal (arm64 and x86_64) and targets macOS 11 or later.

**macOS**

| Format | Path |
|---|---|
| AU (Component) | `~/Library/Audio/Plug-Ins/Components/` |
| VST3 | `~/Library/Audio/Plug-Ins/VST3/` |

If Logic Pro doesn't pick up the plugin after installing, force a rescan by resetting the AU cache:

```sh
killall -9 AudioComponentRegistrar
auval -a
```

**Windows**

| Format | Path |
|---|---|
| VST3 | `C:\Program Files\Common Files\VST3\` |

## Building from source

Requires JUCE 8.0.18-security, C++20, and CMake ≥ 3.24. See [`docs/building.md`](docs/building.md) for full prerequisites and step-by-step build/test commands for macOS and Windows.

```sh
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```

## License

Aureate is licensed under the [GNU Affero General Public License v3.0](LICENSE) (AGPLv3).

This project uses [JUCE](https://juce.com) 8, whose open-source tier is licensed under AGPLv3 (as of JUCE 8; JUCE 7 and earlier used GPLv3), which is why this project is AGPLv3 rather than GPLv3. See [`docs/adr/0002-agplv3-licensing.md`](docs/adr/0002-agplv3-licensing.md) for the full reasoning.

VST is a registered trademark of Steinberg Media Technologies GmbH.

Aureate is an independent open-source project and is not affiliated with, endorsed by, or sponsored by any plugin manufacturer.
