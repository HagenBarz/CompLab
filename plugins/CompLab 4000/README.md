[<- Back to CompLab Suite](../../README.md)

# CompLab 4000

**British Quad-VCA Stereo Bus Compressor**

![CompLab 4000](../../docs/images/complab-4000.png)

CompLab 4000 models the legendary British console center-section VCA bus compressors in chronological order — from the punchy early-80s 4000 E-Bus to the transformerless 4000 G-Bus glue standard and a transparent Modern Bus variant, complete with program-dependent dual-stage `AUTO` release and Blackmer RMS detection.

---

## Models

| Model | Character |
| :--- | :--- |
| **4000 E-Bus** | Early-80s discrete dbx-202 Black-Can VCA character: tighter knee, faster bite, subtle H2/H3 warmth, and gentle 14 Hz console low-end contour. |
| **4000 G-Bus** | Late-80s transformerless Quad-VCA standard: dead-flat linear response, classic odd-harmonic VCA comb, smooth 2.6 dB knee, and musical dual-stage `AUTO` release. |
| **Modern Bus** | Ultra-clean mastering bus VCA (`THD < 0.006 %`) for maximum transparency. |

---

## Controls

| Parameter | Range / Options | Description |
| :--- | :--- | :--- |
| **Bus Model** | `4000 E-Bus`, `4000 G-Bus`, `Modern Bus` | Selects VCA revision and analog output stage. |
| **Threshold** | `-40.0 .. 0.0 dB` | Compression threshold. |
| **Makeup** | `-12.0 .. +24.0 dB` | Output makeup gain. |
| **Ratio** | `1.2 .. 20.0 : 1` | Continuous ratio (covers classic `1.5`, `2`, `3`, `4`, `10`, `20:1`). |
| **Attack** | `0.10 .. 30.0 ms` | Continuous attack time (covers classic `0.1`, `0.3`, `1`, `3`, `10`, `30 ms`). |
| **Release** | `50 .. 2000 ms` | Continuous manual release time. |
| **Auto Release** | `Off / On` | Program-dependent dual-stage RC release (fast on transients, slow on sustained material). |
| **SC HPF** | `20 .. 250 Hz` | Keeps sub-bass energy from pumping the mix bus. |
| **External Sidechain** | `Off / On` | Keys the VCA detector from an external track. |
| **Mix** | `0 .. 100 %` | Parallel bus compression blend. |
| **Stereo** | `Linked`, `Dual Mono` | Peak-linked stereo detection or independent L/R channels. |
| **Oversampling** | `1x`, `2x`, `4x` | Polyphase halfband oversampling (`0 / 2 / 3` smp latency). |
| **Bypass** | `Off / On` | Click-free 6 ms crossfade bypass. |

---

## Factory Presets (19)

Organized into **Factory** (1), **Mix Bus** (5), **Mastering** (3), **Drums** (4), **Instruments** (4), and **Special & FX** (2).

## Typical Applications

- Classic mix-bus "glue" (`2:1` or `4:1`, `10–30 ms` attack, `AUTO` release, `SC HPF 60–90 Hz`)
- Punchy drum bus and parallel New York compression
- Transparent mastering dynamics (`Modern Bus`)

## Build

```bash
make 4000 CONFIG=Release
```
