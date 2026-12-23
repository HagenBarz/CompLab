[<- Back to CompLab Suite](../../README.md)

# CompLab 33609

**British Diode-Bridge Compressor & Independent Peak Limiter**

![CompLab 33609](../../docs/images/complab-33609.png)

CompLab 33609 models classic British diode-bridge bus dynamics in chronological order (`2254 Vintage`, `33609 Bus`, `Modern Diode`) with independently switchable **Compressor** and **Peak Limiter** sections, authentic Marinair output transformer resonance, silky H2-dominant diode-bridge harmonics, Blackmer-smooth sidechain detection, and dual-stage **A1 / A2** auto-recovery modes.

---

## Models

| Model | Character |
| :--- | :--- |
| **2254 Vintage** | Discrete late-60s Class-A diode bridge: thicker transformer low-end resonance, bolder harmonic grit, and explosive drum/vocal weight. |
| **33609 Bus** | Classic British broadcast & mastering bus compressor: silky H2-dominant diode-bridge sheen, subtle Marinair 30 Hz transformer bloom (+0.3 dB), soft ~2.4:1 effective knee at 3:1, and musical `A1`/`A2` auto-recovery. |
| **Modern Diode** | Clean, linear modern diode-bridge architecture without transformer roll-off or coloration. |

---

## Controls

| Parameter | Range / Options | Description |
| :--- | :--- | :--- |
| **Diode Model** | `2254 Vintage`, `33609 Bus`, `Modern Diode` | Selects diode-bridge saturation and transformer model. |
| **Compressor In** | `Off / On` | Enables or bypasses the compressor section (allows Limiter-only use). |
| **Comp Threshold** | `-36.0 .. 0.0 dB` | Compressor threshold. |
| **Makeup** | `-6.0 .. +24.0 dB` | Compressor makeup gain (placed before the Peak Limiter, just like hardware). |
| **Ratio** | `1.1 .. 6.0 : 1` | Continuous ratio starting at mastering-friendly `1.1:1`. |
| **Comp Attack** | `Fast`, `Slow` | Authentic diode-bridge attack timing. |
| **Comp Recovery** | `100 ms`, `400 ms`, `800 ms`, `1500 ms`, `A1`, `A2` | Four fixed recovery times plus two program-dependent dual-stage auto-release curves. |
| **Limiter** | `Off / On` | Enables the independent post-makeup Peak Limiter section. |
| **Limiter Threshold** | `-24.0 .. 0.0 dB` | Peak limiter threshold. |
| **Limiter Attack** | `Fast`, `Slow` | Fast peak catch or slower punch-preserving limiter attack. |
| **Limiter Recovery** | `50 ms`, `100 ms`, `200 ms`, `800 ms`, `A1`, `A2` | Six authentic limiter recovery settings. |
| **SC HPF** | `20 .. 250 Hz` | 2nd-order Butterworth sidechain high-pass filter. |
| **External Sidechain** | `Off / On` | External sidechain keying. |
| **Mix** | `0 .. 100 %` | Parallel dry/wet blend. |
| **Stereo** | `Linked`, `Dual Mono` | Diode-OR peak-linked stereo detection or independent L/R channels. |
| **Oversampling** | `1x`, `2x`, `4x` | Polyphase halfband oversampling (`0 / 2 / 3` smp latency). |
| **Bypass** | `Off / On` | Click-free 6 ms crossfade bypass. |

---

## Factory Presets (19)

Organized into **Factory** (1), **Mix Bus** (4), **Drums** (4), **Mastering** (3), **Bass & Guitars** (3), **Vocals** (2), and **Special & FX** (2).

## Typical Applications

- Classic British mix-bus glue (`33609 Bus`, `A1`, `1.5–3:1`) + gentle peak-limiter safety net
- Explosive 2254 drum room, parallel drum crush, and thick rock vocals
- Mastering `1.2:1` Dual-Mono wide polish (`A2`) or Limiter-only peak catching

## Build

```bash
make 33609 CONFIG=Release
```
