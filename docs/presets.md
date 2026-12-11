# Factory presets

Aureate ships 14 factory presets, embedded in the plugin from `presets/factory/*.json`. They are starting points chosen by design, not transcriptions of any hardware or commercial preset (see [`design-brief.md`](design-brief.md) §6).

Loading a preset first resets every parameter to its default, then applies the preset's values.

| Preset | Category | Intent |
|---|---|---|
| **Default** | Init | Every parameter at its default, and what a new instance loads unless you have set your own default. This is not a bypass: Drive is 6 dB and Warmth 35%. |
| **String Section Glue** | Bus | A cohesion pass for a divisi string bus - Tape character, modest Drive/Warmth, a touch of brightening Tone. |
| **Brass Bloom** | Bus | A little push for a brass bus without grit - Console character (transparent at this level), light positive Bias/Tone/HF Trim. |
| **Choir Warmth** | Bus | Gentle darkening and roundness for a choral bus - Tape character, higher Warmth, negative Tone and HF Trim, a touch of LF Trim weight. |
| **Orchestral Submix Cohesion** | Bus | A pass for an orchestral submix before it meets the rest of the mix - Console character, everything else at default. |
| **Master Glue (Subtle)** | Master | A sparing master-bus pass - low Drive/Warmth and a 45% Mix, so the effect stays additive rather than defining. |
| **Vintage Tape Pad** | FX | Deliberate worn-tape character for sustained pads/mellotron-style patches - negative Bias/Tone, plus Wow, Flutter, and Hiss all engaged together. |
| **Valve Push** | Bus | The most aggressively asymmetric/even-harmonic option, for a section that wants audible tube-style push - Valve character, high Drive/Warmth/Bias. |
| **Parallel Grit (New York)** | Bus | A heavily driven wet signal (Valve, high Drive/Warmth) blended under a clean dry signal at 50% Mix - a classic parallel-processing technique. |
| **Console Summing Sheen** | Bus | The "least characterful until pushed" Console archetype at a level where it stays mostly transparent - low Drive/Warmth, a touch of brightening Tone. |
| **Air & Weight** | Bus | A Trim-forward preset showcasing HF/LF Trim independent of Tone/Warmth - positive HF and LF Trim, everything else near-neutral. |
| **Iron Bus Weight** | Bus | Console, default Drive and Warmth. Glue: VCA, -4 dB threshold, 4:1, 3 ms attack, 0.6 s release, +2 dB makeup, 100 Hz sidechain filter. Iron 65%, HQ, Output -1 dB. |
| **Orchestral Bus Glue** | Bus | Console, Drive 4 dB, Warmth 20%. Glue: VCA, -6 dB threshold, 2:1, 10 ms attack, Auto release, +2.5 dB makeup, 80 Hz sidechain filter. No Iron, HQ. |
| **Soft Tube Glue** | Bus | Valve, Drive 3 dB, Warmth 30%, Tone -6%. Glue: Vari-Mu, -10 dB threshold, 2:1, Auto release, +3 dB makeup, 60 Hz sidechain filter. HQ. |

Only **Vintage Tape Pad** uses Wow, Flutter or Hiss.
