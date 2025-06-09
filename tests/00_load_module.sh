#!/bin/bash

source tests/common.sh

insert_module

echo "[*] Checking procfs entries..."
[ -e "$CONTROL_FILE" ] || fail "Missing control file"
[ -e "$MONITOR_FILE" ] || fail "Missing monitor file"

echo "[+] Module and procfs structure verified."
