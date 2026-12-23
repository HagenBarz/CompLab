[<- Back to CompLab Suite](../../README.md)

# CompLab FET

**Feedback FET Limiter & Classic British/American FET Suite**

![CompLab FET](../../docs/images/complab-fet.png)

CompLab FET combines six distinct FET dynamics circuits in one ultra-fast feedback topology — spanning early Bluestripe and Blackface 1176 revisions, the transformerless Rev G, the British ADR Compex F760X-RS (complete with fixed 500 us attack and signature FET/limiter character), Class-A Daking bus punch, and a clean Modern FET.

---

## Models

| Model | Character |
| :--- | :--- |
| **1176 Rev A** | Early Bluestripe character: bold harmonic grit, forward presence, and aggressive transient grab. |
| **1176 Rev D** | Classic Blackface low-noise LN stage: balanced transformer warmth, tight punch, and versatile vocal/drum control. |
| **1176 Rev G** | Silverface transformerless input stage: cleaner, faster, and more open top end. |
| **ADR Compex** | British F760X-RS FET compressor/limiter: fixed ultra-fast attack, distinct knee/ratio structure, explosive drum room and rock bass character. |
| **Daking FET** | Discrete Class-A transformer-coupled FET with auto-release behavior, ideal for buses and guitars. |
| **Modern FET** | Transparent, ultra-fast peak shaving without vintage transformer roll-off or harmonic coloration. |

---

## Controls

| Parameter | Range / Options | Description |
| :--- | :--- | :--- |
| **FET Model** | `1176 Rev A`, `1176 Rev D`, `1176 Rev G`, `ADR Compex`, `Daking FET`, `Modern FET` | Selects FET circuit topology, ballistics, and output stage. |
| **Input** | `-24.0 .. +24.0 dB` | Drives signal into the fixed-threshold FET gain reduction stage. |
| **Output** | `-24.0 .. +24.0 dB` | Post-compression makeup amplifier. |
| **Attack** | `1.00 .. 7.00` | Authentic 1176-style dial (`1` = slowest, `7` = fastest microsecond grab). |
| **Release** | `1.00 .. 7.00` | Authentic 1176-style dial (`1` = slowest, `7` = fastest recovery). |
| **Ratio** | `4:1`, `8:1`, `12:1`, `20:1`, `ALL` | Classic stepped ratios plus British-mode `ALL` (All-Buttons-In). |
| **SC HPF** | `20 .. 250 Hz` | 2nd-order Butterworth sidechain high-pass filter. |
| **External Sidechain** | `Off / On` | Keys the FET detector from the external sidechain input. |
| **Mix** | `0 .. 100 %` | Parallel dry/wet blend. |
| **Stereo** | `Linked`, `Dual Mono` | Peak-linked stereo detection or independent L/R channels. |
| **Oversampling** | `1x`, `2x`, `4x` | Polyphase halfband oversampling (`0 / 2 / 3` smp latency). |
| **Bypass** | `Off / On` | Click-free 6 ms crossfade bypass. |

---

## Factory Presets (22)

Organized into **Factory** (1), **Vocals** (5), **Drums** (7), **Bass & Guitars** (5), **Bus & Mix** (2), and **Special & FX** (2).

## Typical Applications

- Lead vocal peak control (1st stage before `CompLab Opto`)
- Snare crack, kick transient shaping, and All-Buttons / Compex drum room smash
- Rock & DI bass lock, funk guitar snap, and Class-A guitar bus punch

## Build

```bash
make fet CONFIG=Release
```
