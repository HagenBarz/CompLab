[<- Back to CompLab Suite](../../README.md)

# CompLab Zener

**British Console Zener-Diode Limiter**

![CompLab Zener](../../docs/images/complab-zener.png)

CompLab Zener models the iconic Abbey Road TG12413 Zener-diode bridge compressor/limiter from late-60s British recording consoles — with authentic **Comp (~2.1:1)**, **Limit (hard limiting)**, and **THD (pure Zener saturation without compression)** modes, 6-position stepped **Recovery**, continuous **Attack**, and three distinct voicing options.

---

## Models

| Model | Character |
| :--- | :--- |
| **TG12413** | Calibrated British console Zener bridge: clean H3-led Zener harmonic comb (~0.05 % THD), subtle console low-end roll-off (-0.5 dB @ 30 Hz) and gentle air sheen (+0.3 dB @ 18 kHz), ~5 ms attack, and classic 2.1:1 Comp / hard Limit behavior. |
| **Zener Hot** | Overdriven Zener diode bridge for aggressive rock drums, fuzzy bass, guitar bark, and creative saturation FX. |
| **Zener Clean** | Ultra-clean transparent Zener dynamics retaining the exact TG12413 envelope behavior without analog transformer/diode coloration. |

---

## Controls

| Parameter | Range / Options | Description |
| :--- | :--- | :--- |
| **Zener Model** | `TG12413`, `Zener Hot`, `Zener Clean` | Selects diode drive level and console stage contour. |
| **Input** | `-12.0 .. +24.0 dB` | Drives the signal against the fixed Zener bridge threshold (analogous to hardware Hold). |
| **Output** | `-24.0 .. +24.0 dB` | Post-compression output trim / makeup. |
| **Mode** | `Comp`, `Limit`, `THD` | `Comp` = classic ~2.1:1 British glue; `Limit` = firm Zener limiting; `THD` = pure diode color with 0 dB GR. |
| **Recovery** | `1`, `2`, `3`, `4`, `5`, `6` | Six stepped recovery times (`1` fastest .. `6` slowest). |
| **Attack** | `1.0 .. 50.0 ms` | Continuous attack time (`8.0 ms` default, ~5 ms classic console setting). |
| **SC HPF** | `20 .. 250 Hz` | 2nd-order Butterworth sidechain high-pass filter. |
| **External Sidechain** | `Off / On` | External sidechain keying. |
| **Mix** | `0 .. 100 %` | Parallel dry/wet blend. |
| **Stereo** | `Linked`, `Dual Mono` | Peak-linked stereo detection or independent L/R channels. |
| **Oversampling** | `1x`, `2x`, `4x` | Polyphase halfband oversampling (`0 / 2 / 3` smp latency). |
| **Bypass** | `Off / On` | Click-free 6 ms crossfade bypass. |

---

## Factory Presets (20)

Organized into **Factory** (1), **Drums** (5), **Mix Bus** (3), **Color & THD** (3), **Bass & Guitars** (3), **Mastering** (2), **Vocals** (2), and **Special & FX** (1).

## Typical Applications

- Classic 69 British drum rooms, parallel drum crush, and snare grit
- Mix-bus glue and subtle console sheen (`TG12413` or `Zener Clean`)
- Pure Zener harmonic warmth in `THD` mode (zero gain reduction)

## Build

```bash
make zener CONFIG=Release
```
