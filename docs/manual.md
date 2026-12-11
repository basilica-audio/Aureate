<p align="center"><img src="assets/icon.png" alt="Aureate icon" width="120"/></p>

# Aureate User Manual

## What Aureate is

Aureate is a saturation and bus-compression plugin for strings, brass, choir and other layered or bussed material. It works on mono and stereo tracks (input and output layouts must match).

Typical places for it:

- A **string or brass bus**, with a little Drive and Warmth.
- An **orchestral or choir submix**, before it meets the rest of the mix.
- The **mix bus**, with low Drive and Mix well under 100%.

## Signal flow

```
input -> Wow/Flutter -> Glue compressor -> Drive
      -> [4x oversampled: Warmth low-pass -> head bump -> saturator -> Iron
         -> Tone -> HF/LF Trim -> Hiss]
      -> downsample -> Auto Gain -> Dry/Wet Mix -> Output -> output
```

See [`architecture.md`](architecture.md) for technical detail.

## The editor

The faceplate has:

- **Knobs:** Drive, Warmth, Tone, Output, Mix, Bias, Character, Glue Threshold, Glue Makeup, Iron.
- **Toggles:** Glue, Auto Gain, Glue Model, Quality. The up position is the default (Off, Off, VCA, Classic). They are not labelled on the panel: Glue is upper left, Auto Gain upper right, Glue Model lower left, Quality lower right.
- **VU needle:** output peak level, with 0 VU at -18 dBFS.
- **Vent glow:** brightens with Glue gain reduction.
- **Preset bar** and a window scale button (100, 150 or 200%).

**Wow, Flutter, Hiss, HF Trim, LF Trim, Glue Ratio, Glue Attack, Glue Release and Glue SC Filter have no control on the panel.** Set them through your host's automation or generic parameter view, or through presets.

Double-click a knob to reset it. Shift-drag for fine adjustment. With keyboard focus, arrow keys step by 1% of the range, Shift+arrow by 0.1%, Page Up/Down by 10%, and Home/End jump to the ends; stepped controls move one position. Screen-reader increment and decrement actions still use the parameter's smallest step.

## Latency

The reported latency is the 4x oversampler's latency plus a fixed 6 ms delay used by Wow/Flutter, which is present even when both are at 0%. It depends on the sample rate; no parameter changes it.

## Gain staging

The default Drive and Warmth assume an input around **-18 dBFS RMS**. A hot or limited bus will saturate much more at the same settings.

## Parameter reference

| Parameter | Range | Default | What it does |
|---|---|---|---|
| **Drive** | 0 to 24 dB | 6 | Gain into the saturator. |
| **Warmth** | 0 to 100% | 35 | Three things at once: saturator asymmetry (amount depends on Character), a low-pass from 20 kHz down to 3 kHz, and an 80 Hz bump of up to +1.5 dB. |
| **Bias** | -100 to 100% | 0 | Extra asymmetry added to Warmth's, without changing the filtering. |
| **Character** | Tape / Console / Valve | Tape | Saturation curve. Tape: tanh, the most odd-harmonic of the three. Console: a soft knee that stays closer to linear until driven hard. Valve: exponential, the most asymmetric and even-harmonic. |
| **Tone** | -100 to 100% | 0 | Shelves at 200 Hz and 4 kHz moving in opposite directions. Negative is darker, positive brighter. |
| **HF Trim** | -6 to 6 dB | 0 | High shelf at 8 kHz. |
| **LF Trim** | -6 to 6 dB | 0 | Low shelf at 150 Hz. |
| **Wow** | 0 to 100% | 0 | Slow pitch drift (0.7 Hz). |
| **Flutter** | 0 to 100% | 0 | Faster pitch shimmer (11 Hz). |
| **Hiss** | 0 to 100% | 0 | Tape-style noise. 0% adds none. |
| **Mix** | 0 to 100% | 100 | Latency-compensated dry/wet blend. At 0% you hear the input, delayed by the reported latency. |
| **Output** | -24 to 24 dB | 0 | Trim after the mix, applied to dry and wet together. |
| **Glue** | Off / On | Off | Enables the compressor, which sits before Drive. |
| **Glue Model** | VCA / Vari-Mu | VCA | VCA: predictable bus compression that follows the Attack switch. Vari-Mu: softer knee, fixed attack behaviour and programme-dependent release. |
| **Glue Threshold** | -30 to 10 dB | 0 | Relative to -18 dBFS RMS: at 0 dB a sine at -18 dBFS RMS sits at threshold. The detector reads peaks, so a signal at threshold already gets a little gain reduction. In Vari-Mu, threshold, ratio and knee interact. |
| **Glue Ratio** | 2:1 / 4:1 / 10:1 | 2:1 | Compression amount above threshold. In the feedback loop, higher ratios also attack faster and have a narrower knee. |
| **Glue Attack** | 0.1 / 0.3 / 1 / 3 / 10 / 30 ms | 10 ms | VCA attack time constant. Ignored by Vari-Mu. |
| **Glue Release** | 0.1 / 0.3 / 0.6 / 1.2 s / Auto | Auto | Release time. Auto recovers quickly from short peaks and slowly after sustained compression. See the Vari-Mu note below. |
| **Glue Makeup** | 0 to 12 dB | 0 | Static gain after the compressor. |
| **Glue SC Filter** | 20 to 500 Hz | 20 | High-pass on the detector only. Raise it to stop low end from pumping the mix. 20 Hz is off. |
| **Iron** | 0 to 100% | 0 | Output-transformer stage after the saturator: low-frequency distortion, a small 35 Hz resonance and slight high-frequency rounding. 0% skips it. |
| **Quality** | Classic / HQ | Classic | HQ adds anti-aliasing to the saturator curves, at the same latency, using more CPU. |
| **Auto Gain** | Off / On | Off | Reduces the wet level to offset most of what Drive adds, so you can compare Drive settings. It is a fixed correction per Character, calibrated with pink noise from 0 to 18 dB of Drive; it does not measure your signal. |

## Presets

The preset bar steps through presets with `<` and `>`; click the name for the Factory and User lists and **Set current as default**.

- **Save** overwrites the current user preset; **Save As** creates one; **Delete** removes a user preset.
- **Import** accepts a single `.basilicapreset` file, which is loaded (use Save As to keep it), or a `.zip` bank, whose presets are added to your User list and replace any with the same name.
- **Export** writes the selected preset to a file.

There are 14 factory presets; see [`presets.md`](presets.md).

User presets are stored in `~/Library/Audio/Presets/Basilica Audio/Aureate/` (macOS) or `%APPDATA%\Basilica Audio\Aureate\Presets\` (Windows). v0.5.0 and earlier use `Yves Vogl` in place of `Basilica Audio`; see [`branding.md`](branding.md).

The preset bar is shown in German when the system language is German.

## Known limitations

- The voicing is based on published circuit analysis and triode laws, not on measurements of hardware.
- Iron's third-harmonic distortion rises by about 10 dB per octave towards low frequencies, less than the 12 dB of an ideal flux model.
- The VCA knee is about 2.2 dB wide at 2:1 and under 1 dB at 4:1 and 10:1.
- In Vari-Mu, the release markings 0.1 / 0.3 / 0.6 / 1.2 s correspond to measured 37% recovery times of about 0.3 / 0.8 / 2 / 5 s.
- Classic and HQ renders do not null against each other, because HQ adds a sub-sample delay.
- The compressor models dynamics only, not the distortion of a hardware gain cell.
- No CPU benchmarks are published.
- Not included: tape pre/de-emphasis, M/S processing, input calibration, a gain-reduction meter, and other oversampling options.
- Pre-1.0: breaking changes to saved state are possible. No AAX. macOS release builds are Developer ID signed, notarized and stapled; Windows builds are not code-signed.

## Upgrading from v0.2.x

No action needed. The parameters added in v0.3.0 default to off or neutral and those stages are skipped, so existing sessions sound the same, with the same latency.

## Upgrading from v0.1.x

A v0.1 session loads, and its Wow/Flutter value is copied to both Wow and Flutter. It can sound different: v0.2.0 changed the Console curve and reduced how much asymmetry Warmth adds for Tape and Console.

## Tips

- Pick the Character first, then set Drive and Warmth.
- For darkening or weight without more asymmetry, use the trim shelves, or offset Warmth with negative Bias.
- For parallel saturation, drive hard and lower Mix.
- Match levels with Output before comparing settings.
