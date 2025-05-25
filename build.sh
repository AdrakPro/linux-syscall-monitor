#!/bin/bash

MODULE_NAME="syscall_monitor"
KO_FILE="${MODULE_NAME}.ko"

THREADS=$(nproc)

echo "== Building $MODULE_NAME with $THREADS threads =="

make clean
make -j$THREADS

if [ $? -ne 0 ]; then
    echo "[!] Build failed."
    exit 1
fi

if [ ! -f "$KO_FILE" ]; then
    echo "[!] Error: $KO_FILE not found."
    exit 1
fi

echo "[*] Build successful: $KO_FILE"
