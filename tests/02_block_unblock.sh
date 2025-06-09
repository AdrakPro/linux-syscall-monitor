#!/bin/bash

source tests/common.sh

TARGET_BIN=$(realpath /bin/sleep)
ARGS="1"

echo "[*] Attempting to run $TARGET_BIN $ARGS..."
if timeout 3s $TARGET_BIN $ARGS 2>/dev/null; then
    echo "[+] $TARGET_BIN works."
else
    fail "$TARGET_BIN could not be started before blocking"
fi

echo "[*] Blocking $TARGET_BIN..."
echo "block $TARGET_BIN" | sudo tee "$CONTROL_FILE" >/dev/null

echo "[*] Attempting to run $TARGET_BIN while blocked..."
if timeout 3s $TARGET_BIN $ARGS 2>/dev/null; then
    fail "$TARGET_BIN should have been blocked"
else
    echo "[+] $TARGET_BIN was successfully blocked."
fi

echo "[*] Unblocking $TARGET_BIN..."
echo "unblock $TARGET_BIN" | sudo tee "$CONTROL_FILE" >/dev/null

echo "[*] Attempting to run $TARGET_BIN after unblocking..."
if timeout 3s $TARGET_BIN $ARGS 2>/dev/null; then
    echo "[+] $TARGET_BIN was successfully unblocked and executed."
else
    fail "$TARGET_BIN should have been unblocked"
fi

echo "stoplogging" | sudo tee "$CONTROL_FILE" >/dev/null
echo "[*] Disabled logging."

echo "[+] Blocking/unblocking logic works as expected."
