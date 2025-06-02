#!/bin/bash

MODULE_NAME="syscall_monitor"
KO_PATH="${MODULE_NAME}.ko"
PROC_DIR="/proc/${MODULE_NAME}"
CONTROL_FILE="${PROC_DIR}/control"
MONITOR_FILE="${PROC_DIR}/monitor"

echo "== Syscall Monitor Full Test =="

sudo dmesg -C

# 1. unloading previous driver
if lsmod | grep -q "^$MODULE_NAME"; then
    echo "[*] Removing existing module..."
    sudo rmmod "$MODULE_NAME"
    sleep 1
fi

# 2. checking for .ko file
if [ ! -f "$KO_PATH" ]; then
    echo "[!] $KO_PATH not found. Run build.sh first."
    exit 1
fi

# 3. inserting module
echo "[*] Inserting module..."
if ! sudo insmod "$KO_PATH"; then
    echo "[!] Failed to insert module."
    exit 1
fi
sleep 1

# 4. check procfs layout
if [ ! -e "$CONTROL_FILE" ] || [ ! -e "$MONITOR_FILE" ]; then
    echo "[!] Required proc entries not found under $PROC_DIR."
    sudo rmmod "$MODULE_NAME"
    exit 1
fi

# 5. control file tests
echo "[*] Reading control state:"
if ! cat "$CONTROL_FILE"; then
    echo "[!] Failed to read from $CONTROL_FILE."
    sudo rmmod "$MODULE_NAME"
    exit 1
fi
echo

echo "[*] startlogging"
if ! echo "startlogging" | sudo tee "$CONTROL_FILE" > /dev/null; then
    echo "[!] Failed to start logging."
    sudo rmmod "$MODULE_NAME"
    exit 1
fi

echo "[*] setsyscalllevel 3"
if ! echo "setsyscalllevel 3" | sudo tee "$CONTROL_FILE" > /dev/null; then
    echo "[!] Failed to set syscall level."
    sudo rmmod "$MODULE_NAME"
    exit 1
fi

gcc "tests/test_syscall.c" -o "test_syscall.out" || exit 1
./"test_syscall.out"

echo "[*] block /usr/bin/nano"
if ! echo "block /usr/bin/nano" | sudo tee "$CONTROL_FILE" > /dev/null; then
    echo "[!] Failed to block /usr/bin/nano."
    sudo rmmod "$MODULE_NAME"
    exit 1
fi

read -p "[*] Press Enter to continue and stop logging..."
echo "[*] unblock /usr/bin/nano"
if ! echo "unblock /usr/bin/nano" | sudo tee "$CONTROL_FILE" > /dev/null; then
    echo "[!] Failed to unblock /usr/bin/nano."
    sudo rmmod "$MODULE_NAME"
    exit 1
fi
echo "[*] setsyscalllevel 1"
if ! echo "setsyscalllevel 1" | sudo tee "$CONTROL_FILE" > /dev/null; then
    echo "[!] Failed to set syscall level."
    sudo rmmod "$MODULE_NAME"
    exit 1
fi

echo "[*] block /usr/bin/nano"
if ! echo "block /usr/bin/nano" | sudo tee "$CONTROL_FILE" > /dev/null; then
    echo "[!] Failed to block /usr/bin/nano."
    sudo rmmod "$MODULE_NAME"
    exit 1
fi

echo "[*] Running blocked binary: /usr/bin/nano"
timeout 3s /usr/bin/nano 2>/dev/null || echo "(nano exited or was blocked)"

echo "[*] Reading logs to ensure /usr/bin/nano is not present..."
if sudo cat "$MONITOR_FILE" | grep -q "/usr/bin/nano"; then
    echo "[!] Test failed: nano is present in monitor log despite being blocked."
    sudo rmmod "$MODULE_NAME"
    exit 1
else
    echo "[+] Test passed: nano was successfully blocked and not logged."
fi

# Wait for user input before continuing
read -p "[*] Press Enter to continue and stop logging..."

# Wait for user input before continuing
read -p "[*] Press Enter to continue and stop logging..."

echo "[*] stoplogging"
if ! echo "stoplogging" | sudo tee "$CONTROL_FILE" > /dev/null; then
    echo "[!] Failed to stop logging."
    sudo rmmod "$MODULE_NAME"
    exit 1
fi

read -p "[*] Press Enter to continue..."
# 6. read from monitor file
echo "[*] Attempting to read from monitor:"
cat "$MONITOR_FILE" || echo "(no logs yet)"

# 7. cleanup
echo "[*] Removing module..."
if ! sudo rmmod "$MODULE_NAME"; then
    echo "[!] Failed to remove module."
    exit 1
fi

echo "[*] All tests passed successfully."
