[<- Back to CompLab Suite](../../README.md)

# CompLab Mu

**Mastering Variable-Mu Tube Compressor**

![CompLab Mu](../../docs/images/complab-mu.png)

CompLab Mu delivers four distinct Variable-Mu tube mastering voices — from classic velvety mastering tube glue and iron-transformer punch to vintage 60s broadcast warmth and an ultra-clean Modern Mu mode — with switchable `Comp / Limit` ratios, continuous Attack/Recovery, and **Linked / Dual Mono / Mid/Side** stereo operation.

---

## Models

| Model | Character |
| :--- | :--- |
| **Mastering Tube** | Classic stereo mastering Variable-Mu: silky H2-dominant tube stage, smooth low-end transformer contour, and gentle progressive ~1.5:1–3:1 ratio. |
| **Iron Tube** | Heavy transformer-coupled mastering Variable-Mu: assertive H3 iron core saturation, subtle high-frequency transformer roll-off, and punchy bus density. |
| **Vintage 60s Mu** | Rich early-60s broadcast tube compressor: lush bass transformer bloom, generous even/odd harmonic texture, and creamy leveling. |
| **Modern Mu** | Linear, ultra-clean Variable-Mu dynamics with zero transformer or tube coloration. |

---

## Controls

| Parameter | Range / Options | Description |
| :--- | :--- | :--- |
| **Mu Model** | `Mastering Tube`, `Iron Tube`, `Vintage 60s Mu`, `Modern Mu` | Selects tube bias curve, transformer contour, and harmonic stage. |
| **Input** | `-12.0 .. +24.0 dB` | Drives the tube input stage. |
| **Output** | `-24.0 .. +24.0 dB` | Post-compression makeup amplifier. |
| **Threshold** | `-30.0 .. 0.0 dB` | Variable-Mu knee threshold. |
| **Mode** | `Comp`, `Limit` | Switches between smooth progressive compression and firmer peak limiting. |
| **Attack** | `0 .. 100 %` | Continuous attack speed (`0 %` fastest .. `100 %` slowest). |
| **Recovery** | `0 .. 100 %` | Continuous release time (`0 %` fastest .. `100 %` slowest). |
| **SC HPF** | `20 .. 250 Hz` | 2nd-order Butterworth sidechain high-pass filter. |
| **External Sidechain** | `Off / On` | External sidechain keying. |
| **Mix** | `0 .. 100 %` | Parallel dry/wet blend. |
| **Stereo** | `Linked`, `Dual Mono`, `Mid/Side` | Peak-linked stereo, Dual Mono, or Mid/Side mastering processing. |
| **Oversampling** | `1x`, `2x`, `4x` | Polyphase halfband oversampling (`0 / 2 / 3` smp latency). |
| **Bypass** | `Off / On` | Click-free 6 ms crossfade bypass. |

---

## Factory Presets (18)

Organized into **Factory** (1), **Mastering** (6), **Mix Bus** (4), **Instruments** (4), **Vocals** (2), and **Special & FX** (1).

## Typical Applications

- Two-bus mastering glue and Mid/Side stereo polish
- Velvety pop/R&B mix-bus cohesion and drum-bus analog cushion
- Pure mastering tube stage color (`Threshold` high, 0 dB GR)

## Build

```bash
make mu CONFIG=Release
```
