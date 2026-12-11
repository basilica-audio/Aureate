# Architecture

## Signal flow

```mermaid
flowchart LR
    IN[Input] --> WF["Wow/Flutter<br/>modulated delay"]
    WF --> GLUE["Glue compressor<br/>VCA or Vari-Mu"]
    GLUE --> DRIVE[Drive<br/>0-24 dB]
    DRIVE --> UP[4x oversample]
    UP --> WLP[Warmth<br/>low-pass]
    WLP --> BUMP[Head bump]
    BUMP --> SAT["Saturator<br/>Tape/Console/Valve"]
    SAT --> IRON[Iron]
    IRON --> TILT[Tone]
    TILT --> TRIM[HF/LF Trim]
    TRIM --> HISS[Hiss]
    HISS --> DOWN[4x downsample]
    DOWN --> AG[Auto Gain]
    AG --> MIX[Dry/Wet Mix]
    IN -.->|delayed dry path| MIX
    MIX --> OUT[Output trim]
    OUT --> FINAL[Output]
```

Everything from the Warmth low-pass through Hiss runs in the 4x oversampled domain; the rest runs at the host rate. `AureateEngine` (`src/dsp/AureateEngine.{h,cpp}`) owns the chain. Output is applied after the mix, so it scales dry and wet together.

Glue (disabled), Iron (0%), HQ (Classic) and Auto Gain (off) are skipped at their defaults rather than run at a neutral setting. `tests/EngineTests.cpp` checks that this matches a build with those stages force-bypassed, and `tests/StateTests.cpp` compares against a v0.2.1 reference render.

## Module map

| Directory | Responsibility |
|---|---|
| `src/dsp` | `AureateEngine` (the chain), `TapeSaturator` (the three Character curves), `AdaaShapers` (their antiderivatives, for HQ), `GlueCompressor` (both compressor laws), `IronStage` (transformer model), `RealtimeCoefficients` (allocation-free filter updates). No dependency on the processor, UI or presets. |
| `src/params` | Parameter IDs and the `AudioProcessorValueTreeState` layout. |
| `src/presets` | `PresetManager` (factory and user presets, import/export, dirty state, startup default), `PresetBar` (UI), `Localisation` (German). |
| `src/gui` | Editor components: knobs, toggles, VU needle, glow overlay, plate lettering, keyboard stepping. |
| `src/PluginProcessor.*` | Host plumbing: parameters to engine, latency reporting, meter values, state save/load and migration. |
| `src/PluginEditor.*` | The faceplate editor and preset bar. See [`gui-mapping.md`](gui-mapping.md). |

## Latency

Reported latency is the sum of two values fixed at `prepare()` time:

- the 4x oversampler (`juce::dsp::Oversampling`, half-band polyphase IIR, integer latency);
- the Wow/Flutter base delay of 6 ms, rounded to whole samples.

No parameter changes it. The dry path goes through `juce::dsp::DryWetMixer` with `setWetLatency()` set to the same value, so Mix at 0% (with Output at 0 dB) is a delayed copy of the input. The mixer's delay capacity is 8192 samples, enough for the total latency at 192 kHz. `tests/SampleRateSweepTests.cpp` and `tests/LatencyTests.cpp` cover 44.1-192 kHz.

## Wow/Flutter

A Lagrange-interpolated delay line modulated by two sine LFOs: wow at 0.7 Hz (up to 2.5 ms depth) and flutter at 11 Hz (up to 0.35 ms). Each control scales only its own depth. The 6 ms base delay is always present, and at 0%/0% it is a pure integer-sample delay. Modulation is shared by both channels.

## Saturator

All three curves have the form `f(x + bias) - f(bias)`, so silence stays silent and a nonzero bias gives asymmetric ceilings.

| Character | `f(v)` | Maximum bias from Warmth |
|---|---|---|
| Tape | `tanh(v)` | 0.12 |
| Console | `2 * tanh(v / 2)` | 0.10 |
| Valve | `sign(v) * (1 - exp(-abs(v)))` | 0.30 |

Bias adds up to +/-0.3 on top, and the combined value is clamped to +/-0.9.

HQ quality applies first-order antiderivative anti-aliasing to the same curves. It runs in the same oversampled region with the same reported latency. Its averaging adds half a sample of delay at the oversampled rate. `TapeSaturator` is left as it was, so Classic keeps the v0.2.1 sample path.

## Warmth, Tone, Trim and Hiss

- Warmth sets a low-pass from 20 kHz (0%) to 3 kHz (100%), a peak at 80 Hz (Q 0.9) from 0 to +1.5 dB, and the saturator bias.
- Tone moves a 200 Hz low shelf and a 4 kHz high shelf in opposite directions, up to +/-6 dB. It is not a single-pivot tilt.
- HF Trim and LF Trim are shelves at 8 kHz and 150 Hz, +/-6 dB.
- Hiss is independent noise per channel through a fixed +4 dB high shelf at 4 kHz. The generator is re-seeded on `reset()`, so renders are reproducible. At 0% no noise is added.

## Glue compressor

A feedback compressor at the host rate with no added latency. Both laws use one mono-summed sidechain, and the detector reads the signal after the gain cell, one sample late. The knee and the ratio-dependent attack come from that loop; no knee curve is programmed.

- **VCA:** dB-domain timing network. Auto release uses two time constants.
- **Vari-Mu:** softplus dead-zone sidechain, current-limited rectifier, three-capacitor release network, and a gain cell derived from a published triode law.

The detector high-pass is first order and bypassed at 20 Hz. Enabling the section crossfades over 10 ms and changing the law over 30 ms.

## Iron

A leaky flux integrator (backward Euler, 10 Hz corner), a saturating core with a small offset, and the exact inverse of the integrator, followed by a 35 Hz resonance and a high cut. Flux rises as frequency falls, so distortion is stronger at low frequencies. A bilinear integrator was rejected because its inverse has an undamped pole at Nyquist. The two filters use double-precision coefficients and state because 35 Hz at the oversampled rate is not accurate enough in single precision.

## Parameter smoothing

Drive and Output ramp per sample inside `juce::dsp::Gain`. Filter, bias, Wow, Flutter, Hiss, Iron and Mix targets are smoothed over 50 ms and read once per block; `DryWetMixer` adds its own ramp to Mix. `prepare()` seeds the smoothers with the current values.

## State

State is the APVTS tree as XML with a `stateSchema` attribute (currently 3). Older states get the newer parameters at their defaults. A v0.1.0 `wow_flutter` value is copied to both `wow` and `flutter`.

## Real-time safety

- `processBlock()` uses `juce::ScopedNoDenormals`.
- DSP buffers, filters and delay lines are allocated in `prepare()`.
- Per-block filter coefficients are computed on the stack and written into existing storage (`RealtimeCoefficients.h`). `tests/AllocationTests.cpp` checks for heap allocation on the audio thread.
- Filter frequencies are clamped below Nyquist.
- Parameters are read through `getRawParameterValue()` atomics.
- `PresetManager` runs on the message thread; its parameter listener only stores an atomic flag.
