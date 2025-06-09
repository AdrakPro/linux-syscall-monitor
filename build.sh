#!/bin/bash

MODULE_NAME="syscall_monitor"
KO_FILE="${MODULE_NAME}.ko"

if [ "$1" == "clean" ]; then
    echo "== Cleaning build files =="
    make clean
    exit 0
fi

check_prereq() {
    command -v "$1" >/dev/null 2>&1
}

MISSING=0
WSL2=0

echo "== Checking prerequisites =="

for cmd in gcc make ccache; do
    if ! check_prereq $cmd; then
        echo "[!] $cmd not found."
        MISSING=1
    fi
done

if ! dpkg -s build-essential >/dev/null 2>&1; then
    echo "[!] build-essential not installed."
    MISSING=1
fi

if grep -qi microsoft /proc/version && uname -r | grep -q "WSL2"; then
    WSL2=1
fi

KBUILD="/lib/modules/$(uname -r)/build"
if [ ! -d "$KBUILD" ]; then
    echo "[!] Kernel headers not found at $KBUILD"
    if [ $WSL2 -eq 1 ]; then
        echo "ERROR: You are running under WSL2. Automatic installation of kernel headers is not supported."
        echo "To build kernel modules on WSL2, you need to manually match and install the kernel headers."
        echo "Solution for reference: https://stackoverflow.com/questions/79295182/how-to-get-wsl2-kernel-headers"
        echo "See also: https://github.com/microsoft/WSL2-Linux-Kernel"
        echo "Or try:"
        echo "  git clone https://github.com/microsoft/WSL2-Linux-Kernel.git"
        echo "  # Follow build instructions in the repo to match your kernel version."
        exit 1
    else
        echo "Try installing them with:"
        echo "  sudo apt install linux-headers-$(uname -r)"
        MISSING=1
    fi
fi

if [ $MISSING -eq 1 ] && [ $WSL2 -eq 0 ]; then
    echo "== Installing missing prerequisites =="
    sudo apt update
    sudo apt install gcc make ccache build-essential linux-headers-$(uname -r) -y
elif [ $MISSING -eq 1 ] && [ $WSL2 -eq 1 ]; then
    echo "ERROR: Missing prerequisites and running under WSL2. Please install them manually."
    exit 1
fi

THREADS=$(nproc)

# Detect kernel architecture
ARCH_BIT=64
if [ "$(uname -m)" = "i686" ] || [ "$(uname -m)" = "i386" ]; then
    ARCH_BIT=32
fi

echo "== Building $MODULE_NAME for $ARCH_BIT-bit architecture with $THREADS threads =="

ccache make -j$THREADS ARCH_BIT=$ARCH_BIT

if [ $? -ne 0 ]; then
    echo "[!] Build failed."
    exit 1
fi

if [ ! -f "$KO_FILE" ]; then
    echo "[!] Error: $KO_FILE not found."
    exit 1
fi

echo "[*] Build successful: $KO_FILE"
