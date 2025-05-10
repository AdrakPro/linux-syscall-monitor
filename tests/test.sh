#!/bin/bash

MODULE_NAME="syscall_monitor"
KO_PATH="${MODULE_NAME}.ko"
PROC_FILE="/proc/syscallmon"

echo "== Syscall Monitor Full Test =="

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

if [ ! -e "$PROC_FILE" ]; then
    echo "[!] $PROC_FILE not found. Module may not have loaded."
    sudo rmmod "$MODULE_NAME"
    exit 1
fi

# 4. tests

echo "[*] Reading initial message:"
if ! cat "$PROC_FILE"; then
    echo "[!] Failed to read initial message from $PROC_FILE."
    sudo rmmod "$MODULE_NAME"
    exit 1
fi
echo

echo "[*] startlogging"
if ! echo "startlogging" | sudo tee "$PROC_FILE" > /dev/null; then
    echo "[!] Failed to start logging."
    sudo rmmod "$MODULE_NAME"
    exit 1
fi

echo "[*] setsyscalllevel 2"
if ! echo "setsyscalllevel 2" | sudo tee "$PROC_FILE" > /dev/null; then
    echo "[!] Failed to set syscall level."
    sudo rmmod "$MODULE_NAME"
    exit 1
fi

echo "[*] block /usr/bin/nano"
if ! echo "block /usr/bin/nano" | sudo tee "$PROC_FILE" > /dev/null; then
    echo "[!] Failed to block /usr/bin/nano."
    sudo rmmod "$MODULE_NAME"
    exit 1
fi

echo "[*] unblock /usr/bin/nano"
if ! echo "unblock /usr/bin/nano" | sudo tee "$PROC_FILE" > /dev/null; then
    echo "[!] Failed to unblock /usr/bin/nano."
    sudo rmmod "$MODULE_NAME"
    exit 1
fi

echo "[*] stoplogging"
if ! echo "stoplogging" | sudo tee "$PROC_FILE" > /dev/null; then
    echo "[!] Failed to stop logging."
    sudo rmmod "$MODULE_NAME"
    exit 1
fi

# 5. cleanup
echo "[*] Removing module..."
if ! sudo rmmod "$MODULE_NAME"; then
    echo "[!] Failed to remove module."
    exit 1
fi

echo "[*] All tests passed successfully."
