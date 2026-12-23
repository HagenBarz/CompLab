[<- Back to CompLab Suite](../../README.md)

# CompLab 160

**Classic True-RMS Feed-Forward VCA Compressor**

![CompLab 160](../../docs/images/complab-160.png)

CompLab 160 models the unmistakable punch and snap of classic American True-RMS feed-forward VCA compressors — featuring two distinct calibrated 160 VU hardware voices, the OverEasy 160A/X studio workhorse, a clean Modern RMS mode, and authentic tri-color **Below / OverEasy / Above** threshold zone LEDs.

---

## Models

| Model | Character |
| :--- | :--- |
| **160 VU [1]** | Classic vintage 160 VU voice: warm H2/H3 VCA harmonic saturation, subtle transformer low/high contour, fixed program-dependent attack/release (~13.5 ms / ~57 ms), and unmistakable drum punch. |
| **160 VU [2]** | Tighter, cleaner 160 VU hardware voice: ultra-linear response, crisp transient snap, and fast RMS recovery. |
| **160A / X** | Later rackmount revision supporting switchable `Hard` / `OverEasy` knee for smooth vocals, guitars, and bass alongside hard drum duties. |
| **Modern RMS** | Linear, ultra-clean True-RMS feed-forward VCA with zero harmonic coloration. |

---

## Controls

| Parameter | Range / Options | Description |
| :--- | :--- | :--- |
| **160 Model** | `160 VU [1]`, `160 VU [2]`, `160A / X`, `Modern RMS` | Selects hardware revision, RMS ballistics, and output stage. |
| **Threshold** | `-40.0 .. 0.0 dB` | Compression threshold (monitored by the tri-color Below/OverEasy/Above LEDs). |
| **Compression** | `1.0 .. 50.0 : 1` | Compression ratio up to `INF:1` brickwall limiting. |
| **Output Gain** | `-24.0 .. +24.0 dB` | Post-VCA makeup gain. |
| **Knee** | `Hard`, `OverEasy` | Switches between classic hard knee and smooth OverEasy soft knee (`160A/X` & `Modern RMS`). |
| **SC HPF** | `20 .. 250 Hz` | 2nd-order Butterworth sidechain high-pass filter. |
| **External Sidechain** | `Off / On` | External sidechain keying. |
| **Mix** | `0 .. 100 %` | Parallel dry/wet blend. |
| **Stereo** | `Linked`, `Dual Mono` | Peak-linked stereo detection or independent L/R channels. |
| **Oversampling** | `1x`, `2x`, `4x` | Polyphase halfband oversampling (`0 / 2 / 3` smp latency). |
| **Bypass** | `Off / On` | Click-free 6 ms crossfade bypass. |

---

## Factory Presets (19)

Organized into **Factory** (1), **Drums** (7), **Bass & Guitars** (4), **Vocals** (3), **Bus & Mix** (2), and **Special & FX** (2).

## Typical Applications

- Kick thump, snare crack, toms, and percussion snap
- Brickwall electric & slap bass locking
- OverEasy acoustic guitar and vocal leveling

## Build

```bash
make 160 CONFIG=Release
```
