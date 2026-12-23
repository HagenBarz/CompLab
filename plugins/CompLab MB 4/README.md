[<- Back to CompLab Suite](../../README.md)

# CompLab MB 4

**4-Band Phase-Aligned Multiband Compressor & Upward Expander**

![CompLab MB 4](../../docs/images/complab-mb4.png)

CompLab MB 4 splits audio into four frequency bands using a zero-latency, phase-aligned **Linkwitz-Riley** crossover (`LR2 12 dB/oct` or `LR4 24 dB/oct`, summing to 0.000 dB flat magnitude), with bipolar **RANGE** (`-24 .. +12 dB`) on every band for both capped downward compression and upward transient expansion, per-band **Solo / Bypass / EXT Sidechain**, zero-comb phase-aligned parallel **Mix**, and three dedicated 64-bit output stages.

---

## Models

| Model | Character |
| :--- | :--- |
| **Clean Mastering** | Ultra-transparent mastering multiband (`0.0000 %` THD at 1 kHz, `0.000 dB` flat crossover sum, 2-pole band-scaled True-RMS detection). |
| **Tube SMC** | Warm tube multiband inspired by classic hardware mastering units: smooth H2-rich harmonics and silky low-end weight. |
| **VCA Console** | Crisp British/American console VCA multiband: tight odd-harmonic punch and subtle console contour. |

---

## Controls

### Global & Crossover

| Parameter | Range / Options | Description |
| :--- | :--- | :--- |
| **MB4 Model** | `Clean Mastering`, `Tube SMC`, `VCA Console` | Selects per-band dynamics character and 64-bit output stage. |
| **Crossover Slope** | `12 dB` (LR2), `24 dB` (LR4) | Switches between gentle 12 dB/oct and surgical 24 dB/oct Linkwitz-Riley crossovers. |
| **Crossover 1 / 2 / 3** | `35..1000 Hz`, `100..5000 Hz`, `400..15000 Hz` | Smooth real-time band split frequencies (16-sample sub-block modulation while dragging). |
| **Mix** | `0 .. 100 %` | Phase-aligned parallel dry/wet blend (zero comb filtering). |
| **Output** | `-18.0 .. +18.0 dB` | Master output trim. |
| **Stereo** | `Linked`, `Dual Mono` | Peak-linked stereo detection or independent L/R channels. |
| **Oversampling** | `1x`, `2x`, `4x` | Polyphase halfband oversampling (`0 / 2 / 3` smp latency). |
| **Bypass** | `Off / On` | Click-free 6 ms crossfade bypass. |

### Per-Band Controls (Bands 1–4: Low, Low-Mid, High-Mid, High)

| Parameter | Range / Options | Description |
| :--- | :--- | :--- |
| **Threshold** | `-48.0 .. 0.0 dB` | Band compression/expansion threshold. |
| **Ratio** | `1.0 .. 20.0 : 1` | Band ratio. |
| **Attack / Release** | `0.5 .. 150 ms` / `20 .. 1500 ms` | Independent per-band ballistics. |
| **Range** | `-24.0 .. +12.0 dB` | Negative = maximum downward GR cap; Positive = upward expansion boost. |
| **Gain** | `-12.0 .. +12.0 dB` | Per-band makeup / tonal balance gain. |
| **Solo / Bypass / EXT** | `Off / On` | Audition band, bypass band dynamics, or key band from band-split external sidechain. |

---

## Factory Presets (22)

Organized into **Factory** (1), **Mastering** (6), **Mix Bus** (3), **Vocals** (3), **Bass & Low-End** (3), **Drums** (2), **Expansion** (2), and **Special & Sidechain** (2).

## Typical Applications

- Transparent mastering tonal balance and silky `LR2 12 dB` gentle glue
- Sub-bass locking, vocal de-essing/de-mudding, and guitar palm-mute control
- Upward transient & snare lift using positive `+RANGE` expansion

## Build

```bash
make mb4 CONFIG=Release
```
