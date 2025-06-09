#!/bin/bash

MODULE_NAME="syscall_monitor"
KO_PATH="${MODULE_NAME}.ko"
PROC_DIR="/proc/${MODULE_NAME}"
CONTROL_FILE="${PROC_DIR}/control"
MONITOR_FILE="${PROC_DIR}/monitor"
TEST_SYSCALL_BIN="tests/test_syscall.out"
TEST_LEVELS_BIN="tests/test_levels.out"

function reset_monitor() {
    cat $MONITOR_ENTRY >/dev/null 2>&1 || true
}

function fail() {
    echo "[!] $1"
    exit 1
}

function insert_module() {
    if lsmod | grep -qw "$MODULE_NAME"; then
        echo "[*] Module '$MODULE_NAME' already loaded."
    else
        if [ ! -f "$KO_PATH" ]; then
            fail "Kernel module '$KO_PATH' not found. Please run './build.sh' first."
        fi

        echo "[*] Inserting module..."
        sudo insmod "$KO_PATH" || fail "Module insertion failed"
        sleep 1
        echo "[+] Module inserted successfully."
    fi
}

function remove_module() {
    if lsmod | grep -q "^$MODULE_NAME"; then
        echo "[*] Attempting to remove module..."
        if sudo rmmod "$MODULE_NAME"; then
            echo "[+] Module removed successfully."
        else
            echo "[i] Expected failure if module is locked in memory."
        fi
    else
        echo "[*] Module '$MODULE_NAME' not currently loaded."
    fi
}
