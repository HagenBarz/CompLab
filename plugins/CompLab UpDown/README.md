[<- Back to CompLab Suite](../../README.md)

# CompLab UpDown

**Dual-Direction Upward & Downward Compressor**

![CompLab UpDown](../../docs/images/complab-updown.png)

CompLab UpDown combines simultaneous **low-level upward compression** (bringing up quiet details, whispers, sustain tails, and room energy) and **high-level downward compression** (controlling loud peaks) behind an exact **64-sample lookahead** (1.333 ms @ 48 kHz) — delivering effortless density and instant loudness with an adjustable upward **Floor** gate to keep background noise down.

---

## Models

| Model | Character |
| :--- | :--- |
| **Modern Clean** | Ultra-transparent dual-direction engine (`0.0000 %` THD, `0.000 dB` linear) with zero-overshoot 64-sample lookahead. |
| **Vocal Smooth** | Gentle tube-asymmetric output warmth tailored for intimate vocals, dialogue, and acoustic instruments. |
| **Punch Bus** | Solid-state output push with firmer low-mid authority for drum buses, parallel thickeners, and energetic mix buses. |

---

## Controls

| Parameter | Range / Options | Description |
| :--- | :--- | :--- |
| **UpDown Mode** | `Modern Clean`, `Vocal Smooth`, `Punch Bus` | Selects output stage voicing. |
| **Low Level (Up)** | `0.00 .. 10.00` | Upward compression depth — lifts quiet signal passages below the upward knee. |
| **High Level (Down)** | `0.00 .. 10.00` | Downward compression depth — tames loud peaks above the downward knee. |
| **Output** | `-24.0 .. +24.0 dB` | Clean post-stage output level. |
| **Up Floor** | `-80.0 .. -36.0 dBFS` | Noise-floor guard — prevents upward compression from lifting room hiss or silence. |
| **Mix** | `0 .. 100 %` | Latency-aligned parallel dry/wet blend. |
| **Stereo** | `Linked`, `Dual Mono` | Peak-linked stereo detection or independent L/R channels. |
| **Oversampling** | `1x`, `2x`, `4x` | Polyphase halfband oversampling (automatically reports total lookahead + OS latency). |
| **Bypass** | `Off / On` | Latency-aligned 6 ms click-free crossfade bypass. |

---

## Latency & Transport Handling

- **Latency (1x):** `64 samples` (1.333 ms @ 48 kHz), automatically compensated via DAW PDC.
- **Transport Seek Flush:** Built-in loop-wrap-safe playhead seek detection flushes the lookahead buffer cleanly on manual DAW seeks without disrupting seamless loop playback.

## Factory Presets (19)

Organized into **Factory** (1), **Vocals** (4), **Bass & Guitars** (4), **Drums** (4), **Keys & Synths** (2), **Mastering** (2), and **Special & FX** (2).

## Typical Applications

- Vocal presence, breath/whisper bring-up, and podcast/dialogue leveling
- Solidifying bass weight and acoustic guitar sustain bloom
- Drum room energy lift, snare ghost-note enhancement, and mastering micro-dynamics

## Build

```bash
make updown CONFIG=Release
```
