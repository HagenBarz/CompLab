[<- Back to CompLab Suite](../../README.md)

# CompLab 2500

**American VCA Stereo Bus Compressor with Tone & Thrust Architecture**

![CompLab 2500](../../docs/images/complab-2500.png)

CompLab 2500 models the iconic American VCA bus compressor featuring switchable **OLD** (feedback) and **NEW** (feed-forward) topologies, three-position **Knee** (`Hard / Med / Soft`), the trademark **Thrust** sidechain loudness filter (`Norm / Med / Loud`), variable **L/R Link** with link filter shaping (`Off / HP / LP / BP`), manual/auto makeup, and 2520 discrete op-amp / transformer output stage.

---

## Models

| Model | Character |
| :--- | :--- |
| **2500 Classic** | Discrete 2520 op-amp and output transformer stage: punchy low-mid authority, subtle harmonic weight, and authentic American console snap. |
| **2500 Clean** | Transformerless clean VCA path preserving the exact OLD/NEW/Thrust dynamics without output coloration. |

---

## Controls

| Parameter | Range / Options | Description |
| :--- | :--- | :--- |
| **Output Stage** | `2500 Classic`, `2500 Clean` | Switches between 2520 transformer color and clean output. |
| **Threshold** | `-40.0 .. 0.0 dB` | Compression threshold. |
| **Makeup** | `-24.0 .. +24.0 dB` | Manual makeup gain (active when `Makeup Mode = Manual`). |
| **Makeup Mode** | `Manual`, `Auto` | Switches between manual makeup and automatic threshold/ratio gain compensation. |
| **Ratio** | `1.5 .. 20.0 : 1` | Continuous compression ratio. |
| **Attack** | `0.03 .. 30.0 ms` | Ultra-fast 30 us peak catch up to punchy 30 ms bus attack. |
| **Release** | `50 .. 3000 ms` | Continuous release time. |
| **Tone Type** | `Old`, `New` | `Old` = vintage feedback detection; `New` = punchier feed-forward detection. |
| **Tone Knee** | `Hard`, `Med`, `Soft` | Three-stage knee shaping. |
| **Tone Thrust** | `Norm`, `Med`, `Loud` | Patented sidechain tilt filter protecting low-end punch while controlling upper mids. |
| **SC HPF** | `20 .. 250 Hz` | Additional sidechain high-pass filter. |
| **External Sidechain** | `Off / On` | External sidechain keying. |
| **L/R Link** | `0 .. 100 %` | Continuous stereo linking from Dual Mono (`0 %`) to full Stereo Link (`100 %`). |
| **Link Shape** | `Off`, `HP`, `LP`, `BP` | Frequency-selective stereo link filter (e.g., `LP` links bass tightly while leaving highs wide). |
| **Mix** | `0 .. 100 %` | Parallel dry/wet blend. |
| **Out Trim** | `-18.0 .. +18.0 dB` | Clean final output trim (works in both Manual and Auto makeup modes). |
| **Oversampling** | `1x`, `2x`, `4x` | Polyphase halfband oversampling (`0 / 2 / 3` smp latency). |
| **Bypass** | `Off / On` | Click-free 6 ms crossfade bypass. |

---

## Factory Presets (19)

Organized into **Factory** (1), **Mix Bus** (5), **Drums** (4), **Mastering** (2), **Bass & Guitars** (3), **Vocals & Keys** (2), and **Special & FX** (2).

## Typical Applications

- Aggressive rock, hip-hop, and EDM mix-bus punch (`OLD + Loud` or `NEW + Med`)
- Drum bus slam and kick/snare transient authority
- Wide stereo mastering using 50 % `L/R Link` + `LP` Link Shape

## Build

```bash
make 2500 CONFIG=Release
```
