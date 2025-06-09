#!/bin/bash

source tests/common.sh

insert_module

echo "[*] Trying to remove module..."
if sudo rmmod "$MODULE_NAME" 2>&1 | grep -E -q "in use|Device or resource busy"; then
    echo "[+] rmmod correctly refused to unload module."
else
    fail "Module should be locked, but rmmod succeeded"
fi
