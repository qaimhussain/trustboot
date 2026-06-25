#!/usr/bin/env bash
#------------------------------------------------------------------------------
# setup.sh — Install toolchain dependencies, download FreeRTOS + micro-ecc
#
# Usage:  bash setup.sh
# Target: Ubuntu/Debian (or WSL on Windows)
#------------------------------------------------------------------------------

set -euo pipefail

FREERTOS_VERSION="V11.1.0"
FREERTOS_URL="https://github.com/FreeRTOS/FreeRTOS-Kernel/archive/refs/tags/${FREERTOS_VERSION}.tar.gz"
FREERTOS_DIR="freertos"

MICRO_ECC_REPO="https://raw.githubusercontent.com/kmackay/micro-ecc/master"
MICRO_ECC_DIR="lib/micro-ecc"

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"

# Colors
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m'

info()  { echo -e "${GREEN}[INFO]${NC}  $*"; }
warn()  { echo -e "${YELLOW}[WARN]${NC}  $*"; }
error() { echo -e "${RED}[ERROR]${NC} $*"; }

#------------------------------------------------------------------------------
# Step 1: Install system packages
#------------------------------------------------------------------------------
info "Installing toolchain and build dependencies..."
echo ""
echo "  Packages to install:"
echo "    - gcc-arm-none-eabi      (ARM cross-compiler)"
echo "    - qemu-system-arm        (QEMU ARM emulator)"
echo "    - make                   (build tool)"
echo "    - wget                   (download tool)"
echo "    - python3 + pip          (signing script)"
echo ""

sudo apt-get update -qq
sudo apt-get install -y --no-install-recommends \
    gcc-arm-none-eabi \
    binutils-arm-none-eabi \
    libnewlib-arm-none-eabi \
    libnewlib-dev \
    qemu-system-arm \
    make \
    wget \
    python3 \
    python3-pip \
    python3-venv

echo ""
info "System packages installed."

#------------------------------------------------------------------------------
# Step 2: Install Python cryptography library
#------------------------------------------------------------------------------
info "Installing Python cryptography library..."

# Try system package first, fall back to pip
if python3 -c "import cryptography" 2>/dev/null; then
    info "Python 'cryptography' already installed."
else
    # Try apt first (preferred on Ubuntu/Debian)
    if sudo apt-get install -y python3-cryptography 2>/dev/null; then
        info "Installed python3-cryptography via apt."
    else
        pip3 install --user cryptography
        info "Installed cryptography via pip."
    fi
fi

#------------------------------------------------------------------------------
# Step 3: Verify toolchain versions
#------------------------------------------------------------------------------
info "Verifying installed tools:"
echo ""
echo "  arm-none-eabi-gcc: $(arm-none-eabi-gcc --version | head -n1)"
echo "  qemu-system-arm:   $(qemu-system-arm --version | head -n1)"
echo "  make:              $(make --version | head -n1)"
echo "  python3:           $(python3 --version)"
echo "  cryptography:      $(python3 -c 'import cryptography; print(cryptography.__version__)')"
echo ""

#------------------------------------------------------------------------------
# Step 4: Download FreeRTOS kernel
#------------------------------------------------------------------------------
cd "$SCRIPT_DIR"

if [ -d "$FREERTOS_DIR/include" ] && [ -f "$FREERTOS_DIR/tasks.c" ]; then
    info "FreeRTOS kernel already present in ${FREERTOS_DIR}/. Skipping."
else
    info "Downloading FreeRTOS Kernel ${FREERTOS_VERSION}..."

    TMPDIR=$(mktemp -d)
    TARBALL="$TMPDIR/freertos-kernel.tar.gz"

    wget -q --show-progress -O "$TARBALL" "$FREERTOS_URL"

    info "Extracting required FreeRTOS files..."

    mkdir -p "$FREERTOS_DIR/include"

    ARCHIVE_PREFIX="FreeRTOS-Kernel-${FREERTOS_VERSION#V}"

    tar -xzf "$TARBALL" -C "$TMPDIR"

    # Core kernel
    cp "$TMPDIR/$ARCHIVE_PREFIX/tasks.c"   "$FREERTOS_DIR/"
    cp "$TMPDIR/$ARCHIVE_PREFIX/list.c"    "$FREERTOS_DIR/"
    cp "$TMPDIR/$ARCHIVE_PREFIX/queue.c"   "$FREERTOS_DIR/"

    # Portable layer (ARM_CM3 — compatible with CM4 without FPU)
    cp "$TMPDIR/$ARCHIVE_PREFIX/portable/GCC/ARM_CM3/port.c"       "$FREERTOS_DIR/"
    cp "$TMPDIR/$ARCHIVE_PREFIX/portable/GCC/ARM_CM3/portmacro.h"  "$FREERTOS_DIR/"

    # Heap allocator
    cp "$TMPDIR/$ARCHIVE_PREFIX/portable/MemMang/heap_4.c"         "$FREERTOS_DIR/"

    # Headers
    cp "$TMPDIR/$ARCHIVE_PREFIX/include/"*.h  "$FREERTOS_DIR/include/"

    rm -rf "$TMPDIR"

    info "FreeRTOS kernel ${FREERTOS_VERSION} installed to ${FREERTOS_DIR}/"
fi

#------------------------------------------------------------------------------
# Step 5: Download micro-ecc library
#------------------------------------------------------------------------------
cd "$SCRIPT_DIR"

if [ -f "$MICRO_ECC_DIR/uECC.c" ] && [ -f "$MICRO_ECC_DIR/uECC.h" ]; then
    info "micro-ecc already present in ${MICRO_ECC_DIR}/. Skipping."
else
    info "Downloading micro-ecc (ECDSA library)..."

    mkdir -p "$MICRO_ECC_DIR"

    wget -q --show-progress -O "$MICRO_ECC_DIR/uECC.c" \
        "${MICRO_ECC_REPO}/uECC.c"
    wget -q --show-progress -O "$MICRO_ECC_DIR/uECC.h" \
        "${MICRO_ECC_REPO}/uECC.h"

    info "micro-ecc installed to ${MICRO_ECC_DIR}/"
fi

#------------------------------------------------------------------------------
# Step 6: Summary
#------------------------------------------------------------------------------
echo ""
echo "============================================"
echo "  Setup complete!"
echo "============================================"
echo ""
echo "  Quick start (secure boot):"
echo ""
echo "    make keygen                # Generate ECDSA keypair (once)"
echo "    make clean && make all     # Build bootloader + firmware"
echo "    make sign                  # Sign the firmware"
echo "    make run                   # Launch secure boot in QEMU"
echo ""
echo "  Test tamper detection:"
echo ""
echo "    make run-tampered          # Bootloader rejects corrupted image"
echo ""
echo "  Press Ctrl-A then X to exit QEMU."
echo ""
