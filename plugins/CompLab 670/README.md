[<- Back to CompLab Suite](../../README.md)

# CompLab 670

**Dual-Tube Variable-Mu Stereo Limiter**

![CompLab 670](../../docs/images/complab-670.png)

CompLab 670 models the monumental 6386 remote-cutoff dual-triode Variable-Mu limiter with six authentic stepped **Time Constants** (including dual-stage program-dependent positions `5` and `6`), continuous **DC Threshold** (simultaneously controlling threshold and progressive variable-mu knee/ratio), transformer-coupled tube stage, and authentic **Lat/Vert (Mid/Side)** matrix operation.

---

## Models

| Model | Character |
| :--- | :--- |
| **670 Vintage** | Full transformer-coupled push-pull 6386 tube stage: rich, velvety harmonic bloom, lush low-end weight, and classic mastering glue. |
| **670 Clean** | Clean transparent Variable-Mu dynamics retaining the exact 670 ballistics and progressive ratio curve without vintage transformer/tube saturation. |

---

## Controls

| Parameter | Range / Options | Description |
| :--- | :--- | :--- |
| **670 Stage** | `670 Vintage`, `670 Clean` | Switches between vintage tube/transformer coloration and clean output. |
| **Input** | `-12.0 .. +24.0 dB` | Drives the signal into the Variable-Mu tube stage. |
| **DC Threshold** | `0.00 .. 10.00` | Sets both effective threshold and progressive knee/ratio slope (higher = firmer limiting). |
| **Time Constant** | `1`, `2`, `3`, `4`, `5`, `6` | Six authentic attack/release settings (`1–4` fast-to-slow fixed; `5–6` dual-stage program-dependent). |
| **SC HPF** | `20 .. 250 Hz` | 2nd-order Butterworth sidechain high-pass filter. |
| **External Sidechain** | `Off / On` | External sidechain keying. |
| **Stereo** | `Linked`, `Dual Mono`, `Lat/Vert` | Stereo Linked, Dual Mono, or classic Lateral/Vertical (Mid/Side) mastering matrix. |
| **Mix** | `0 .. 100 %` | Parallel dry/wet blend. |
| **Out Trim** | `-24.0 .. +24.0 dB` | Clean output level trim. |
| **Oversampling** | `1x`, `2x`, `4x` | Polyphase halfband oversampling (`0 / 2 / 3` smp latency). |
| **Bypass** | `Off / On` | Click-free 6 ms crossfade bypass. |

---

## Factory Presets (21)

Organized into **Factory** (1), **Mastering** (5), **Mix Bus** (4), **Vocals** (3), **Drums** (3), **Instruments** (3), and **Special & FX** (2).

## Typical Applications

- Mastering glue and Lat/Vert (Mid/Side) stereo width sculpting
- Lush vocal, piano, acoustic, and orchestral bus sheen
- Warm drum-room and parallel mix-bus weight

## Build

```bash
make 670 CONFIG=Release
```
