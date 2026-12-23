[<- Back to CompLab Suite](../../README.md)

# CompLab Opto

**Optical T4B Leveling Amplifier**

![CompLab Opto](../../docs/images/complab-opto.png)

CompLab Opto models classic electro-optical leveling amplifiers driven by an electroluminescent panel and CdS photocell (T4B) with authentic two-stage program-dependent release memory, tube and solid-state output stages, and an R37 high-frequency sidechain emphasis control.

---

## Models

| Model | Character |
| :--- | :--- |
| **LA-2A Tube [1]** | Classic tube leveling amplifier: warm H2-dominant harmonic profile, gentle high-frequency roll-off, classic ~11 ms attack and ~180 ms dual-stage release memory. |
| **LA-2A Tube [2]** | Tighter, punchier LA-2A hardware revision: faster release (~65 ms), slightly higher limiting ratio, and crisp transient articulation. |
| **LA-3A Solid** | Solid-state optical leveler: clean odd-harmonic character, subtle high-frequency sheen, forward midrange presence, and ~100 ms release. |
| **Modern Opto** | Ultra-clean, linear-response modern optical dynamics without transformer coloration. |

---

## Controls

| Parameter | Range / Options | Description |
| :--- | :--- | :--- |
| **Opto Model** | `LA-2A Tube [1]`, `LA-2A Tube [2]`, `LA-3A Solid`, `Modern Opto` | Selects photocell ballistics, knee, and analog output stage. |
| **Peak Reduction** | `0.00 .. 10.00` | Drives the optical sidechain to set compression depth. |
| **Gain** | `0.00 .. 10.00` | Audio-taper output makeup amplifier (`3.24` = unity gain). |
| **Mode** | `Comp`, `Limit` | Switches between classic ~3:1–4:1 compression and high-ratio limiting. |
| **Emphasis** | `0.00 .. 10.00` | R37 sidechain high-frequency pre-emphasis (tames vocal sibilance & harsh highs). |
| **SC HPF** | `20 .. 250 Hz` | 2nd-order Butterworth sidechain high-pass filter (`20 Hz` = off). |
| **External Sidechain** | `Off / On` | Keys the optical detector from the external sidechain input. |
| **Mix** | `0 .. 100 %` | Parallel dry/wet blend. |
| **Out Trim** | `-18.0 .. +18.0 dB` | Clean post-stage output trim. |
| **Stereo** | `Linked`, `Dual Mono` | Peak-linked stereo detection or independent L/R channels. |
| **Oversampling** | `1x`, `2x`, `4x` | Polyphase halfband oversampling (`0 / 2 / 3` smp latency). |
| **Bypass** | `Off / On` | Click-free 6 ms crossfade bypass. |

---

## Factory Presets (20)

Organized into **Factory** (2), **Vocals** (5), **Bass & Guitars** (5), **Keys & Strings** (2), **Drums & Bus** (3), **Mastering** (1), and **Special & FX** (2).

## Typical Applications

- Lead and backing vocals (especially as a 2nd leveling stage after `CompLab FET`)
- Electric & acoustic bass smoothing
- Forward electric guitars and acoustic strums (`LA-3A Solid`)
- Strings, piano, overheads, and gentle mix-bus leveling

## Build

```bash
make opto CONFIG=Release
```
