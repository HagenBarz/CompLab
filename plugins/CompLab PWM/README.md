[<- Back to CompLab Suite](../../README.md)

# CompLab PWM

**Pulse-Width Modulation Compressor**

![CompLab PWM](../../docs/images/complab-pwm.png)

CompLab PWM models ultra-fast Pulse-Width Modulation (chopper) gain-reduction circuits — spanning the legendary British Pye 4060 broadcast/studio compressor (with authentic transformer warmth, H2-dominant harmonics, and classic HF roll-off), the open and glassy Crane Song STC-8 bus voice, and a surgical zero-distortion Modern PWM mode.

---

## Models

| Model | Character |
| :--- | :--- |
| **Pye 4060** | Classic British PWM broadcast limiter: warm H2-dominant harmonic profile (~0.17 % THD), authentic transformer low-end & 18 kHz roll-off, ~3.5 ms attack, and punchy ~156 ms decay. |
| **STC-8 Bus** | Modern-classic mastering & mix-bus PWM: subtle, refined harmonic sheen (~0.045 % THD) and open, glassy top end (+0.2 dB @ 18 kHz). |
| **Modern PWM** | Ultra-fast (0.05 ms) transparent PWM dynamics (`0.0001 %` THD, `0.000 dB` flat response) for surgical peak control. |

---

## Controls

| Parameter | Range / Options | Description |
| :--- | :--- | :--- |
| **PWM Model** | `Pye 4060`, `STC-8 Bus`, `Modern PWM` | Selects chopper characteristics, ballistics, and output stage. |
| **Threshold** | `-40.0 .. 0.0 dB` | Compression threshold. |
| **Makeup** | `-12.0 .. +24.0 dB` | Output makeup gain. |
| **Ratio** | `1.5 .. 50.0 : 1` | Continuous ratio up to hard peak limiting. |
| **Attack** | `0.05 .. 25.0 ms` | Ultra-fast 50 us transient clamp up to punchy 25 ms snap. |
| **Decay** | `50 .. 2000 ms` | Manual release / decay time. |
| **Auto Decay** | `Off / On` | Program-dependent dual-stage PWM decay. |
| **SC HPF** | `20 .. 250 Hz` | 2nd-order Butterworth sidechain high-pass filter. |
| **External Sidechain** | `Off / On` | External sidechain keying. |
| **Mix** | `0 .. 100 %` | Parallel dry/wet blend. |
| **Stereo** | `Linked`, `Dual Mono` | Peak-linked stereo detection or independent L/R channels. |
| **Oversampling** | `1x`, `2x`, `4x` | Polyphase halfband oversampling (`0 / 2 / 3` smp latency). |
| **Bypass** | `Off / On` | Click-free 6 ms crossfade bypass. |

---

## Factory Presets (19)

Organized into **Factory** (1), **Drums** (5), **Vocals** (3), **Bass & Guitars** (3), **Mix Bus** (3), **Mastering** (2), and **Special & FX** (2).

## Typical Applications

- Ultra-fast drum bus snap, snare crack, and Pye room-mic smash
- Broadcast/pop vocal control and open STC-8 mix-bus & mastering glue
- Surgical peak limiting (`Modern PWM`)

## Build

```bash
make pwm CONFIG=Release
```
