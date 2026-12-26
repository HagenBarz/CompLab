# CompLab

**CompLab** is an open-source suite of **14 precision dynamics processors** and a dedicated **dual-slot compressor analysis instrument (`CompLab Analyzer`)** built with C++17 and JUCE.

Every compressor in the suite models a distinct historical or modern dynamics topology — from optical T4B cells, feedback FETs, and variable-mu tubes to diode bridges, Zener limiters, PWM choppers, 4-band phase-aligned multiband dynamics, and zero-phase STFT spectral processing. All 14 processors are calibrated and verified against hardware schematics and reference measurements using the bundled `CompLab Analyzer`.

---

## Suite Overview

| Plugin | Topology / Heritage | Models / Modes | Latency (1x) | Factory Presets | Documentation |
| :--- | :--- | :--- | :---: | :---: | :--- |
| **CompLab Opto** | Optical T4B Leveling Amplifier | LA-2A Tube [1], LA-2A Tube [2], LA-3A Solid, Modern Opto | 0 smp | 20 | [Details](plugins/CompLab%20Opto/README.md) |
| **CompLab FET** | Feedback FET & Classic Limiter | 1176 Rev A, 1176 Rev D, 1176 Rev G, ADR Compex, Daking FET, Modern FET | 0 smp | 22 | [Details](plugins/CompLab%20FET/README.md) |
| **CompLab 4000** | British VCA Stereo Bus Compressor | 4000 E-Bus, 4000 G-Bus, Modern Bus | 0 smp | 19 | [Details](plugins/CompLab%204000/README.md) |
| **CompLab 2500** | American VCA Bus Compressor (OLD/NEW + Thrust) | 2500 Classic, 2500 Clean | 0 smp | 19 | [Details](plugins/CompLab%202500/README.md) |
| **CompLab 160** | Classic True-RMS Feed-Forward VCA | 160 VU [1], 160 VU [2], 160A / X, Modern RMS | 0 smp | 19 | [Details](plugins/CompLab%20160/README.md) |
| **CompLab 670** | Dual-Tube Variable-Mu Stereo Limiter | 670 Vintage, 670 Clean | 0 smp | 21 | [Details](plugins/CompLab%20670/README.md) |
| **CompLab 124** | British Studio Variable-Mu Compressor | RS124 Studio, 436B Vintage, 124 Clean | 0 smp | 22 | [Details](plugins/CompLab%20124/README.md) |
| **CompLab Mu** | Mastering Variable-Mu Tube Compressor | Mastering Tube, Iron Tube, Vintage 60s Mu, Modern Mu | 0 smp | 18 | [Details](plugins/CompLab%20Mu/README.md) |
| **CompLab 33609** | British Diode-Bridge Comp + Peak Limiter | 2254 Vintage, 33609 Bus, Modern Diode | 0 smp | 19 | [Details](plugins/CompLab%2033609/README.md) |
| **CompLab Zener** | British Console Zener-Diode Limiter | TG12413, Zener Hot, Zener Clean | 0 smp | 20 | [Details](plugins/CompLab%20Zener/README.md) |
| **CompLab PWM** | Pulse-Width Modulation Compressor | Pye 4060, STC-8 Bus, Modern PWM | 0 smp | 19 | [Details](plugins/CompLab%20PWM/README.md) |
| **CompLab UpDown** | Dual-Direction Upward + Downward Compressor | Modern Clean, Vocal Smooth, Punch Bus | 64 smp (1.33 ms @ 48 kHz) | 19 | [Details](plugins/CompLab%20UpDown/README.md) |
| **CompLab MB 4** | 4-Band Phase-Aligned Multiband Compressor | Clean Mastering, Tube SMC, VCA Console | 0 smp | 22 | [Details](plugins/CompLab%20MB%204/README.md) |
| **CompLab Spectral** | Zero-Phase STFT Spectral Dynamics Processor | Resonance Smooth, Spectral Comp, Sidechain Carve, Spectral Balance | 1024 / 2048 / 4096 smp | 28 | [Details](plugins/CompLab%20Spectral/README.md) |
| **CompLab Analyzer** | Dual-Slot A/B Compressor Measurement Suite | GEN / SLOT A / SLOT B (6 measurement views) | 0 smp | — | [Details](plugins/CompLab%20Analyzer/README.md) |

**Total:** 15 plugins (`VST3`, `LV2`, `AU`), **45 distinct compressor models/modes**, and **287 factory presets** organized by mixing & mastering application.

---

## Gallery

| | | |
| :---: | :---: | :---: |
| [![CompLab Opto](docs/images/complab-opto.png)](plugins/CompLab%20Opto/README.md)<br>**[CompLab Opto](plugins/CompLab%20Opto/README.md)** | [![CompLab FET](docs/images/complab-fet.png)](plugins/CompLab%20FET/README.md)<br>**[CompLab FET](plugins/CompLab%20FET/README.md)** | [![CompLab 4000](docs/images/complab-4000.png)](plugins/CompLab%204000/README.md)<br>**[CompLab 4000](plugins/CompLab%204000/README.md)** |
| [![CompLab 2500](docs/images/complab-2500.png)](plugins/CompLab%202500/README.md)<br>**[CompLab 2500](plugins/CompLab%202500/README.md)** | [![CompLab 160](docs/images/complab-160.png)](plugins/CompLab%20160/README.md)<br>**[CompLab 160](plugins/CompLab%20160/README.md)** | [![CompLab 670](docs/images/complab-670.png)](plugins/CompLab%20670/README.md)<br>**[CompLab 670](plugins/CompLab%20670/README.md)** |
| [![CompLab 124](docs/images/complab-124.png)](plugins/CompLab%20124/README.md)<br>**[CompLab 124](plugins/CompLab%20124/README.md)** | [![CompLab Mu](docs/images/complab-mu.png)](plugins/CompLab%20Mu/README.md)<br>**[CompLab Mu](plugins/CompLab%20Mu/README.md)** | [![CompLab 33609](docs/images/complab-33609.png)](plugins/CompLab%2033609/README.md)<br>**[CompLab 33609](plugins/CompLab%2033609/README.md)** |
| [![CompLab Zener](docs/images/complab-zener.png)](plugins/CompLab%20Zener/README.md)<br>**[CompLab Zener](plugins/CompLab%20Zener/README.md)** | [![CompLab PWM](docs/images/complab-pwm.png)](plugins/CompLab%20PWM/README.md)<br>**[CompLab PWM](plugins/CompLab%20PWM/README.md)** | [![CompLab UpDown](docs/images/complab-updown.png)](plugins/CompLab%20UpDown/README.md)<br>**[CompLab UpDown](plugins/CompLab%20UpDown/README.md)** |
| [![CompLab MB 4](docs/images/complab-mb4.png)](plugins/CompLab%20MB%204/README.md)<br>**[CompLab MB 4](plugins/CompLab%20MB%204/README.md)** | [![CompLab Spectral](docs/images/complab-spectral.png)](plugins/CompLab%20Spectral/README.md)<br>**[CompLab Spectral](plugins/CompLab%20Spectral/README.md)** | [![CompLab Analyzer](docs/images/complab-analyzer.png)](plugins/CompLab%20Analyzer/README.md)<br>**[CompLab Analyzer](plugins/CompLab%20Analyzer/README.md)** |

---

## Core Architecture & Features

- **Zero-Allocation Real-Time DSP:** Every audio path is strictly lock-free and allocation-free, with denormal protection, high-precision inline `fastTanh` / `fastLog2` / `fastExp2`, and Chebyshev harmonic saturation stages.
- **Polyphase Halfband Oversampling (`1x / 2x / 4x`):** Built-in HIIR elliptic allpass halfband oversampling (`complab_shared/DSP/Oversampler.h`) with > 80 dB (2x) and > 107 dB (4x) stopband rejection and automatic host latency reporting.
- **Click-Free Bypass & Transport Reset:** 6 ms C1 smoothstep bypass crossfade across all 14 compressors (zero overhead when settled), full `AudioProcessor::reset()` flushing, and loop-wrap-safe playhead seek detection for buffered engines (`Spectral` and `UpDown`).
- **Peak-Linked Stereo & External Sidechain:** Stereo detection preserves full gain reduction and stereo image on unilateral bursts, alongside Dual Mono (and Mid/Side or Lat/Vert where authentic), 2nd-order Butterworth sidechain HPF, external sidechain bus support, and wet/dry parallel mix.
- **Scalable Vector UI & DAW Integration:**
  - Proportionally resizable custom JUCE vector interfaces (`ScalableEditor.h`) with persisted per-instance window size.
  - **REAPER Embedded MCP/TCP UI** (VST3) and **LV2 Inline Display** metering support.
  - Built-in cross-session Factory & User Preset Manager (`PresetManager.h`).

---

## Formats

- VST3 (Linux, macOS, Windows)
- LV2 (Linux)
- AU (macOS)

## Downloads & Installation

Prebuilt binaries for **Linux (`x86_64`)**, **macOS (Universal `arm64` + `x86_64`, macOS 11+)**, and **Windows (`x86_64`)** are available on the [Releases](https://github.com/HagenBarz/CompLab/releases) page as `.zip` archives with matching `.sha256` checksum files.

### Linux (`x86_64`)

```bash
unzip CompLab-vX.Y.Z-linux-x86_64.zip
cd CompLab-vX.Y.Z-linux-x86_64
./install.sh
```

Supports `--vst3-only`, `--lv2-only`, `--uninstall`, and `sudo ./install.sh --system`.

Manual plugin folders:
- **VST3:** `~/.vst3/Haba the Jut/`
- **LV2:** `~/.lv2/`

### macOS (Universal `arm64` + `x86_64`)

```bash
unzip CompLab-vX.Y.Z-macos-universal.zip
cd CompLab-vX.Y.Z-macos-universal
./install.sh
```

Release builds are ad-hoc signed (not Apple-notarized); `./install.sh` automatically clears `com.apple.quarantine`. Use `./install.sh --uninstall` to remove.

Manual plugin folders:
- **VST3:** `~/Library/Audio/Plug-Ins/VST3/Haba the Jut/`
- **AU:** `~/Library/Audio/Plug-Ins/Components/`

### Windows (`x86_64`)

Extract `CompLab-vX.Y.Z-windows-x86_64.zip` and right-click `install.bat` → **Run as administrator** (use `uninstall.bat` to remove).

Manual plugin folder:
- **VST3:** `C:\Program Files\Common Files\VST3\Haba the Jut\`

### Verifying Checksums

```bash
# Linux
sha256sum -c CompLab-vX.Y.Z-linux-x86_64.sha256

# macOS
shasum -a 256 -c CompLab-vX.Y.Z-macos-universal.sha256
```

```powershell
# Windows (PowerShell)
Get-FileHash .\CompLab-vX.Y.Z-windows-x86_64.zip -Algorithm SHA256
Get-Content .\CompLab-vX.Y.Z-windows-x86_64.sha256
```

---

## Building from Source

### CMake (Recommended, Cross-Platform)

Requirements:

- CMake 3.22+
- A C++17 compiler (GCC/Clang on Linux, Xcode/Clang on macOS, MSVC on Windows)
- JUCE 9 (fetched automatically via CMake `FetchContent`, or pass a local checkout via `-DJUCE_DIR=/path/to/JUCE`)

Configure and build (Release):

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
```

To automatically copy all 15 plugins to your plugin directories after building (including VST3 into `.../VST3/Haba the Jut/`), add `-DPLUGIN_COPY_AFTER_BUILD=ON`.

---

## Repository Layout

```text
CompLab/
├── .github/workflows/build.yml  # Cross-platform CI & Release workflow
├── CMakeLists.txt               # Cross-platform CMake build (Linux, Windows, macOS)
├── LICENSE                      # GNU General Public License v3.0
├── README.md                    # Suite overview, gallery, and build instructions
├── complab_shared/              # Shared JUCE module (DSP, Presets, UI, REAPER bridge)
├── docs/images/                 # Plugin UI screenshots
└── plugins/
    ├── CompLab Opto/            # Individual plugin project (README.md, .jucer, Source/)
    ├── CompLab FET/
    ├── ...
    └── CompLab Analyzer/
```

---

## Credits & Third-Party Libraries

- **[JUCE Framework](https://juce.com/) ([GitHub](https://github.com/juce-framework/JUCE))**  
  Cross-platform C++ audio plugin and GUI framework by Raw Material Software Limited.  
  *License: GNU General Public License v3.0 (GPL-3.0) / JUCE Commercial License.*

- **[Steinberg VST3 Interface](https://www.steinberg.net/)**  
  VST is a registered trademark of Steinberg Media Technologies GmbH.

---

## License

Because this project uses the open-source edition of the **JUCE** framework, it is distributed under the **[GNU General Public License v3.0 (GPL-3.0)](LICENSE)**.

---

## Author

**Hagen Barz** – [hagenbarz.de](https://hagenbarz.de)
