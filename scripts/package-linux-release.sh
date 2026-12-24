#!/usr/bin/env bash
# CompLab Linux Release Packager
# Packages all 15 built VST3 and LV2 plugin bundles into a clean, stripped
# release tarball with install.sh, uninstall.sh, INSTALL.txt, and SHA-256 checksum.

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT_DIR="$(cd "${SCRIPT_DIR}/.." && pwd)"

VERSION="${1:-1.0.0}"
ARCH="$(uname -m)"
PKG_NAME="CompLab-v${VERSION}-linux-${ARCH}"
DIST_DIR="${ROOT_DIR}/dist"
STAGE_DIR="${DIST_DIR}/${PKG_NAME}"
ARCHIVE="${DIST_DIR}/${PKG_NAME}.tar.gz"

PLUGINS=(
    "CompLab 124"
    "CompLab 160"
    "CompLab 2500"
    "CompLab 33609"
    "CompLab 4000"
    "CompLab 670"
    "CompLab Analyzer"
    "CompLab FET"
    "CompLab MB 4"
    "CompLab Mu"
    "CompLab Opto"
    "CompLab PWM"
    "CompLab Spectral"
    "CompLab UpDown"
    "CompLab Zener"
)

echo "=== Packaging ${PKG_NAME} ==="

rm -rf "${STAGE_DIR}"
mkdir -p "${STAGE_DIR}/vst3/Haba the Jut" "${STAGE_DIR}/lv2"

for name in "${PLUGINS[@]}"; do
    build_dir="${ROOT_DIR}/plugins/${name}/Builds/LinuxMakefile/build"
    vst3_src="${build_dir}/${name}.vst3"
    lv2_src="${build_dir}/${name}.lv2"

    if [[ ! -d "${vst3_src}" ]]; then
        echo "ERROR: Missing VST3 bundle: ${vst3_src}" >&2
        echo "Run 'make release' first." >&2
        exit 1
    fi
    if [[ ! -d "${lv2_src}" ]]; then
        echo "ERROR: Missing LV2 bundle: ${lv2_src}" >&2
        echo "Run 'make release' first." >&2
        exit 1
    fi

    cp -a "${vst3_src}" "${STAGE_DIR}/vst3/Haba the Jut/"
    cp -a "${lv2_src}"  "${STAGE_DIR}/lv2/"
done

# Strip debug symbols from staged shared objects to minimize download size
if command -v strip >/dev/null 2>&1; then
    echo "Stripping debug symbols from staged plugin binaries..."
    find "${STAGE_DIR}" -type f -name "*.so" -exec strip --strip-unneeded {} +
fi

# Include license
cp -a "${ROOT_DIR}/LICENSE" "${STAGE_DIR}/LICENSE"

# Generate user-facing install.sh
cat > "${STAGE_DIR}/install.sh" <<'INSTALL_EOF'
#!/usr/bin/env bash
# CompLab Linux Plugin Installer (VST3 & LV2)
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"

INSTALL_VST3=1
INSTALL_LV2=1
SYSTEM_WIDE=0
CUSTOM_PREFIX=""

usage() {
    cat <<EOF
CompLab Linux Installer

Usage: ./install.sh [OPTIONS]

Options:
  --vst3-only        Install only VST3 plugins
  --lv2-only         Install only LV2 plugins
  --system           Install system-wide (/usr/local/lib/vst3 and /usr/local/lib/lv2, requires sudo)
  --prefix DIR       Install under custom base directory (DIR/vst3 and DIR/lv2)
  -h, --help         Show this help message

Default (user install):
  VST3 -> ~/.vst3/Haba the Jut/
  LV2  -> ~/.lv2/
EOF
}

while [[ $# -gt 0 ]]; do
    case "$1" in
        --vst3-only) INSTALL_LV2=0 ;;
        --lv2-only)  INSTALL_VST3=0 ;;
        --system)    SYSTEM_WIDE=1 ;;
        --prefix)
            shift
            if [[ $# -eq 0 ]]; then
                echo "ERROR: --prefix requires a directory argument." >&2
                exit 1
            fi
            CUSTOM_PREFIX="$1"
            ;;
        -h|--help) usage; exit 0 ;;
        *)
            echo "Unknown option: $1" >&2
            usage
            exit 1
            ;;
    esac
    shift
done

if [[ -n "${CUSTOM_PREFIX}" ]]; then
    VST3_DEST="${CUSTOM_PREFIX}/vst3/Haba the Jut"
    LV2_DEST="${CUSTOM_PREFIX}/lv2"
elif [[ "${SYSTEM_WIDE}" -eq 1 ]]; then
    VST3_DEST="/usr/local/lib/vst3/Haba the Jut"
    LV2_DEST="/usr/local/lib/lv2"
else
    VST3_DEST="${HOME}/.vst3/Haba the Jut"
    LV2_DEST="${HOME}/.lv2"
fi

echo "=== Installing CompLab Audio Plugins ==="

if [[ "${INSTALL_VST3}" -eq 1 ]]; then
    mkdir -p "${VST3_DEST}"
    cp -a "${SCRIPT_DIR}/vst3/Haba the Jut/"*.vst3 "${VST3_DEST}/"
    echo "  [OK] Installed 15 VST3 plugins -> ${VST3_DEST}"
fi

if [[ "${INSTALL_LV2}" -eq 1 ]]; then
    mkdir -p "${LV2_DEST}"
    cp -a "${SCRIPT_DIR}/lv2/"*.lv2 "${LV2_DEST}/"
    echo "  [OK] Installed 15 LV2 plugins  -> ${LV2_DEST}"
fi

echo ""
echo "Done! Rescan plugins in your DAW (REAPER, Ardour, Bitwig, Carla, etc.)."
INSTALL_EOF
chmod +x "${STAGE_DIR}/install.sh"

# Generate user-facing uninstall.sh
cat > "${STAGE_DIR}/uninstall.sh" <<'UNINSTALL_EOF'
#!/usr/bin/env bash
# CompLab Linux Plugin Uninstaller (VST3 & LV2)
set -euo pipefail

SYSTEM_WIDE=0
CUSTOM_PREFIX=""

usage() {
    cat <<EOF
CompLab Linux Uninstaller

Usage: ./uninstall.sh [OPTIONS]

Options:
  --system           Remove system-wide installation (/usr/local/lib/vst3 and /usr/local/lib/lv2)
  --prefix DIR       Remove from custom base directory (DIR/vst3 and DIR/lv2)
  -h, --help         Show this help message
EOF
}

while [[ $# -gt 0 ]]; do
    case "$1" in
        --system) SYSTEM_WIDE=1 ;;
        --prefix)
            shift
            if [[ $# -eq 0 ]]; then
                echo "ERROR: --prefix requires a directory argument." >&2
                exit 1
            fi
            CUSTOM_PREFIX="$1"
            ;;
        -h|--help) usage; exit 0 ;;
        *)
            echo "Unknown option: $1" >&2
            usage
            exit 1
            ;;
    esac
    shift
done

if [[ -n "${CUSTOM_PREFIX}" ]]; then
    VST3_DEST="${CUSTOM_PREFIX}/vst3/Haba the Jut"
    LV2_DEST="${CUSTOM_PREFIX}/lv2"
elif [[ "${SYSTEM_WIDE}" -eq 1 ]]; then
    VST3_DEST="/usr/local/lib/vst3/Haba the Jut"
    LV2_DEST="/usr/local/lib/lv2"
else
    VST3_DEST="${HOME}/.vst3/Haba the Jut"
    LV2_DEST="${HOME}/.lv2"
fi

PLUGINS=(
    "CompLab 124"
    "CompLab 160"
    "CompLab 2500"
    "CompLab 33609"
    "CompLab 4000"
    "CompLab 670"
    "CompLab Analyzer"
    "CompLab FET"
    "CompLab MB 4"
    "CompLab Mu"
    "CompLab Opto"
    "CompLab PWM"
    "CompLab Spectral"
    "CompLab UpDown"
    "CompLab Zener"
)

echo "=== Uninstalling CompLab Audio Plugins ==="

for name in "${PLUGINS[@]}"; do
    rm -rf "${VST3_DEST}/${name}.vst3"
    rm -rf "${LV2_DEST}/${name}.lv2"
done
rmdir "${VST3_DEST}" 2>/dev/null || true

echo "  [OK] Removed CompLab VST3 and LV2 plugins."
UNINSTALL_EOF
chmod +x "${STAGE_DIR}/uninstall.sh"

# Detect minimum required glibc version from one built plugin for transparent docs
GLIBC_REQ="$(objdump -T "${STAGE_DIR}/vst3/Haba the Jut/CompLab Opto.vst3/Contents/${ARCH}-linux/CompLab Opto.so" 2>/dev/null | grep -oE 'GLIBC_[0-9]+\.[0-9]+' | sort -Vu | tail -n 1 || echo "GLIBC")"

cat > "${STAGE_DIR}/INSTALL.txt" <<TXT_EOF
CompLab v${VERSION} - Linux (${ARCH}) Prebuilt Release
======================================================

Included (15 plugins, both VST3 and LV2):
  - CompLab Opto, FET, 4000, 2500, 160, 670, 124, Mu
  - CompLab 33609, Zener, PWM, UpDown, MB 4, Spectral
  - CompLab Analyzer (dual-slot A/B measurement suite)

Quick Install (current user):
  ./install.sh

Options:
  ./install.sh --vst3-only          Install VST3 only (~/.vst3/Haba the Jut/)
  ./install.sh --lv2-only           Install LV2 only (~/.lv2/)
  sudo ./install.sh --system        Install system-wide (/usr/local/lib/...)
  ./uninstall.sh                    Remove all CompLab plugins

System Requirements:
  - Linux ${ARCH} with ${GLIBC_REQ} or newer (e.g., Arch Linux / rolling distros)
  - Runtime libraries: alsa-lib, freetype2, fontconfig, libcurl
  - On older LTS distributions (older glibc), please build from source:
      make release JUCE_MODULES_DIR=/path/to/JUCE/modules -j\$(nproc)

License: GNU General Public License v3.0 (see LICENSE)
TXT_EOF

# Create compressed archive & SHA-256 checksum (named <basename>.sha256)
CHECKSUM="${DIST_DIR}/${PKG_NAME}.sha256"
rm -f "${ARCHIVE}" "${CHECKSUM}" "${ARCHIVE}.sha256"
tar -C "${DIST_DIR}" -czf "${ARCHIVE}" "${PKG_NAME}"
(cd "${DIST_DIR}" && sha256sum "${PKG_NAME}.tar.gz" > "${PKG_NAME}.sha256")

# Clean staging folder to keep dist/ tidy
rm -rf "${STAGE_DIR}"

echo ""
echo "=== Release Package Ready ==="
ls -lh "${ARCHIVE}" "${CHECKSUM}"
cat "${CHECKSUM}"
