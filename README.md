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

**Total:** 15 plugins (`VST3`, `LV2`, `AU`, `Standalone`), **45 distinct compressor models/modes**, and **287 factory presets** organized by mixing & mastering application.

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

## Repository Layout

```text
CompLab/
├── CMakeLists.txt            # Cross-platform CMake build (Linux, Windows, macOS)
├── Makefile                  # Linux Projucer/LinuxMakefile orchestrator
├── LICENSE                   # GNU General Public License v3.0
├── README.md                 # Suite overview, gallery, and build instructions
├── .github/workflows/        # Automated cross-platform GitHub Release CI
├── scripts/                  # Local Linux release packager
├── complab_shared/           # Shared JUCE module (DSP, Presets, UI, REAPER bridge)
└── plugins/
    ├── CompLab Opto/         # Individual plugin project (README.md, .jucer, Source/, Builds/)
    ├── CompLab FET/
    ├── ...
    └── CompLab Analyzer/
```

---

## Prebuilt Downloads

Prebuilt cross-platform releases are available on the **[Releases](https://github.com/HagenBarz/CompLab/releases)** page:

- **Linux (`x86_64`):** `VST3` + `LV2` (`tar.gz` with `install.sh` / `uninstall.sh`)
- **Windows (`x64`):** `VST3` (`zip` with `install.bat` / `uninstall.bat`)
- **macOS (`Universal arm64 + x86_64`):** `VST3` + `AU` (`zip` with `install.sh` / `uninstall.sh`, ad-hoc signed)

---

## Building from Source

### Cross-Platform CMake Build (Linux, Windows, macOS)

CMake automatically fetches JUCE 8 (or uses a local checkout via `-DCOMPLAB_JUCE_DIR=/path/to/JUCE`):

```bash
# Configure (builds VST3+LV2 on Linux, VST3 on Windows, VST3+AU on macOS)
cmake -B build-cmake -DCMAKE_BUILD_TYPE=Release

# Build all 15 plugins
cmake --build build-cmake --config Release --parallel
```

To build a macOS Universal Binary (`arm64 + x86_64`), pass `-DCMAKE_OSX_ARCHITECTURES="arm64;x86_64"`.

### Linux Makefile Build (Projucer)

### Requirements

- **Compiler:** GCC or Clang with C++17 support
- **JUCE:** JUCE 8 source tree (with `modules/` directory)
- **System libraries (Linux):** `alsa`, `freetype2`, `fontconfig`, `libcurl`, `gtk+-3.0`, `webkit2gtk-4.1` (or `4.0`), `pkg-config`

On Arch Linux:
```bash
sudo pacman -S base-devel pkgconf alsa-lib freetype2 fontconfig curl gtk3 webkit2gtk-4.1
```

On Debian / Ubuntu:
```bash
sudo apt install build-essential pkg-config libasound2-dev libfreetype-dev libfontconfig1-dev libcurl4-openssl-dev libgtk-3-dev libwebkit2gtk-4.1-dev
```

### Build Commands

By default, the Makefiles look for JUCE modules at `$(HOME)/git/JUCE/modules`. You can override this path via `JUCE_MODULES_DIR`:

```bash
# Full optimized Release build (LTO, VST3 + LV2 + Standalone) for all 15 plugins
make release JUCE_MODULES_DIR=/path/to/JUCE/modules -j$(nproc)

# Build a single plugin in Release mode
make spectral CONFIG=Release JUCE_MODULES_DIR=/path/to/JUCE/modules -j$(nproc)

# Fast iteration build (-O3 without LTO, VST3 only, isolated build/fast directory)
make fet FAST=1

# Build only VST3 or LV2 across the whole suite
make release TARGET=VST3
make release TARGET=LV2

# Clean all Debug and Release build artifacts
make clean
```

Built plugins are automatically copied to your user plugin directories during the build:
- **VST3:** `~/.vst3/Haba the Jut/`
- **LV2:** `~/.lv2/`
- **Standalone:** `plugins/<Plugin>/Builds/LinuxMakefile/build/`

Run `make help` to see all available plugin targets and options.

---

## License

CompLab is released under the **GNU General Public License v3.0 (GPL-3.0)**. See [LICENSE](LICENSE) for full terms.
