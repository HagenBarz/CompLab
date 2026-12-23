[<- Back to CompLab Suite](../../README.md)

# CompLab 124

**British Studio Variable-Mu Tube Compressor**

![CompLab 124](../../docs/images/complab-124.png)

CompLab 124 models the legendary Abbey Road RS124 modified Altec 436B Variable-Mu tube compressor — featuring the signature **HOLD** control (freezing/extending release recovery for huge sustain), 6-step **Recovery**, continuous **Attack**, **SuperFuse / Smash** parallel-style aggressive mode, and three distinct tube/clean voices.

---

## Models

| Model | Character |
| :--- | :--- |
| **RS124 Studio** | Classic British studio modification: creamy Variable-Mu balance, controlled low-end transformer weight, and musical 6-position recovery. |
| **436B Vintage** | Earlier unmodified American Altec 436B character: woollier, warmer saturation and grittier midrange bloom. |
| **124 Clean** | Transparent modern Variable-Mu curve without vintage tube/transformer coloration. |

---

## Controls

| Parameter | Range / Options | Description |
| :--- | :--- | :--- |
| **124 Model** | `RS124 Studio`, `436B Vintage`, `124 Clean` | Selects circuit voicing and output stage. |
| **Input Control** | `0.00 .. 10.00` | Drives input gain into the Variable-Mu tube stage. |
| **Output** | `-24.0 .. +24.0 dB` | Post-compression makeup gain. |
| **Hold** | `0.00 .. 10.00` | Modulates discharge current to hold gain reduction and extend sustain smoothly. |
| **Recovery** | `1`, `2`, `3`, `4`, `5`, `6` | Six stepped recovery time constants (`1` fastest .. `6` slowest). |
| **Attack** | `5.0 .. 60.0 ms` | Continuous attack time (`14.5 ms` default studio calibration). |
| **Smash** | `Off / On` | High-drive SuperFuse mode for explosive drum room and snare crushing. |
| **SC HPF** | `20 .. 250 Hz` | 2nd-order Butterworth sidechain high-pass filter. |
| **External Sidechain** | `Off / On` | External sidechain keying. |
| **Mix** | `0 .. 100 %` | Parallel dry/wet blend. |
| **Stereo** | `Linked`, `Dual Mono` | Peak-linked stereo detection or independent L/R channels. |
| **Oversampling** | `1x`, `2x`, `4x` | Polyphase halfband oversampling (`0 / 2 / 3` smp latency). |
| **Bypass** | `Off / On` | Click-free 6 ms crossfade bypass. |

---

## Factory Presets (22)

Organized into **Factory** (1), **Drums** (6), **Bass & Guitars** (4), **Bus & Mix** (4), **Vocals** (3), **Mastering** (2), and **Special & FX** (2).

## Typical Applications

- Classic 60s bass hold, upright bass, and vintage guitars
- Drum room sustain, SuperFuse parallel snare smash, and overheads glue
- Velvet vocal leveling and gentle tube mastering kiss

## Build

```bash
make 124 CONFIG=Release
```
