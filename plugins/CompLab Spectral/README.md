[<- Back to CompLab Suite](../../README.md)

# CompLab Spectral

**Zero-Phase STFT Spectral Dynamics Processor**

![CompLab Spectral](../../docs/images/complab-spectral.png)

CompLab Spectral is a high-resolution, zero-phase frequency-domain dynamics processor built on an **8x (87.5 %) overlap-add `Hann^2` COLA STFT engine** with fused Radix-4 dual-real stereo FFTs, peak-preserving `O(N)` main-lobe spectral smoothing (`0.0000 %` THD, `<-106 dBFS` spurious sidebands, `0.0000 dB` linear reconstruction), **4 interactive frequency-shaping nodes**, **4 processing modes** (including bipolar upward + downward **Spectral Balance / OTT** and external sidechain spectral matching), and an interactive real-time pre/post/GR spectrum display.

---

## Modes

| Mode | Description |
| :--- | :--- |
| **Resonance Smooth** | Adaptive resonance suppressor: dynamically tracks narrow spectral peaks relative to their local half-octave neighborhood and tames harshness without dulling the track. |
| **Spectral Comp** | Multi-bin downward spectral compressor operating against a perceptual pink-noise-calibrated target contour shaped by `Tilt` and the 4 nodes. |
| **Sidechain Carve** | Dynamic frequency unmasking: imprints an external sidechain spectrum (e.g., vocal or kick) to carve exact space out of a backing bus or bass track. |
| **Spectral Balance** | Bipolar Upward + Downward spectral OTT / target balancing with a smooth `-68 .. -54 dBFS` noise-floor gate — lifts quiet frequency valleys while compressing hot peaks (or matches an external reference track when `EXT` is enabled). |

---

## Controls

| Parameter | Range / Options | Description |
| :--- | :--- | :--- |
| **Spectral Mode** | `Resonance Smooth`, `Spectral Comp`, `Sidechain Carve`, `Spectral Balance` | Selects spectral dynamics algorithm. |
| **FFT Resolution** | `1K (Fast)`, `2K (Balanced)`, `4K (Surgical)` | STFT window size (`1024 / 2048 / 4096` samples exact PDC latency). |
| **Depth** | `0 .. 100 %` | Maximum cut (`0..24 dB`) and upward boost (`0..12 dB` in Spectral Balance). |
| **Threshold** | `-48.0 .. +18.0 dB` | Broadband-calibrated spectral threshold / target level (consistent across 1K/2K/4K). |
| **Sharpness** | `0 .. 100 %` | Controls knee, slope, and spectral selectivity from broad tonal glue to surgical notches. |
| **Attack / Release** | `1.0 .. 100 ms` / `20 .. 1000 ms` | Per-bin temporal ballistics in the dB domain. |
| **Tilt** | `-6.0 .. +6.0 dB/oct` | Tilts the spectral sensitivity / target curve across frequency. |
| **Low Focus / High Focus** | `20 .. 8000 Hz` / `200 .. 20000 Hz` | Smooth focus mask restricting spectral processing to a chosen frequency band. |
| **4 Interactive Nodes** | `Freq (30..16k Hz)`, `Sensitivity (-12..+12 dB)`, `Q (0.5..6.0)` | Draggable bell nodes directly on the spectrum display (mouse wheel adjusts Q) to weight sensitivity or shape the target curve. |
| **Stereo** | `Linked`, `Dual Mono`, `Mid/Side` | Peak-linked stereo, independent L/R, or Mid/Side spectral processing. |
| **External Sidechain** | `Off / On` | Keys `Sidechain Carve` or provides reference spectrum matching in `Spectral Balance`. |
| **Delta Listen** | `Off / On` | Phase-exact audition of the removed/modified spectral energy. |
| **Mix / Output** | `0 .. 100 %` / `-18.0 .. +18.0 dB` | Zero-comb frequency-domain parallel mix and output trim. |
| **Bypass** | `Off / On` | Zero-CPU ring-buffer bypass with exact COLA overlap seeding and click-free transitions. |

---

## Latency & Transport Handling

- **Latency:** Exact `1024 / 2048 / 4096` samples (for `1K / 2K / 4K`), reported via DAW PDC and maintained identically in Bypass.
- **Transport Seek Flush:** Loop-wrap-safe playhead jump detection + `reset()` immediately clears STFT ring/overlap/FIFO buffers with a smooth ~3 ms anti-click tail on manual DAW seeks.

## Factory Presets (28)

Organized into **Factory** (4), **Vocals** (5), **Instruments** (5), **Drums** (4), **Mix Bus** (4), **Mastering** (3), and **Sidechain Unmask** (3).

## Build

```bash
make spectral CONFIG=Release
```
