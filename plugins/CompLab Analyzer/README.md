[<- Back to CompLab Suite](../../README.md)

# CompLab Analyzer

**Dual-Slot A/B Compressor Measurement & Calibration Suite**

![CompLab Analyzer](../../docs/images/complab-analyzer.png)

CompLab Analyzer is a specialized multi-instance measurement plugin built specifically to characterize, calibrate, and A/B-compare dynamics processors inside any DAW. Place one instance in **`GEN`** mode before your test routing and two instances in **`SLOT A`** and **`SLOT B`** mode after two compressors (e.g., a CompLab plugin and a reference compressor) — all instances synchronize automatically via a lock-free in-process shared bus.

---

## Measurement Views (6 Tabs)

1. **TRANSFER:** Input-to-output transfer curve (`-48 .. 0 dBFS`), static makeup gain, GR at `-6 dBFS` and `0 dBFS`, and local effective ratios (`-18..-6 dB` and `-6..0 dB`).
2. **ENVELOPE:** Step-burst transient envelope with `SteadyGR`, `Overshoot`, `Attack63` (63 % settle time), `Release63`, and optional **`MEM`** dual-burst program-dependent memory comparison (`RelShort 40 ms` vs. `RelLong 1 s`).
3. **HARMONICS:** High-resolution 1 kHz harmonic spectrum (`H2 .. H20` in dBc), total harmonic distortion (`THD %`), noise floor, and spurious peak / aliasing detector (`SpurPeak`).
4. **SIDECHAIN:** Frequency-dependent compression sensitivity (`50 Hz`, `200 Hz`, `1 kHz`, `8 kHz`) and sidechain tilt measurement.
5. **LINEAR:** Small-signal magnitude & phase response (`30 Hz .. 18 kHz`, `MaxDev`, `Ph100`, `Ph10k`), idle noise floor, and exact sample latency measurement (`Latency smp`).
6. **STEREO:** Unilateral Left-channel burst stereo link test reporting `L_GR`, `R_GR`, `Link %`, `ImgShift`, and `LR_Bal`.

---

## Controls & Workflow

| Parameter | Options | Description |
| :--- | :--- | :--- |
| **Role** | `GEN`, `SLOT A`, `SLOT B` | Assigns the plugin instance as the test-signal generator or as measurement receiver Slot A / Slot B. |
| **Mute Analyzer Output** | `On / Off` | Mutes the receiver output so test sweeps and bursts do not blast your studio monitors. |
| **Align Static Gain** | `On / Off` | Aligns static gain offsets when overlaying Slot A and Slot B transfer curves. |
| **Show Phase** | `On / Off` | Toggles phase curve overlay in the `LINEAR` view. |

- **One-Click Text Report:** Copies a structured ASCII measurement report for Slot A and Slot B directly to the clipboard for calibration logging and side-by-side comparisons.

## Typical Routing in a DAW (e.g., REAPER)

```text
[Track 1: CompLab Analyzer (GEN)]
   ├── Send -> [Track 2: Compressor A -> CompLab Analyzer (SLOT A)]
   └── Send -> [Track 3: Compressor B -> CompLab Analyzer (SLOT B)]
```

## Build

```bash
make analyzer CONFIG=Release
```
