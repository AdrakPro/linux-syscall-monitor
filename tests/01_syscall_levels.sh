#!/bin/bash

set -euo pipefail
source tests/common.sh

CONTROL_ENTRY="/proc/syscall_monitor/control"
MONITOR_ENTRY="/proc/syscall_monitor/monitor"
TEST_EXEC="$(realpath /tmp/test_prog)"

gcc -o "$TEST_EXEC" tests/execute_syscalls.c

get_logged_syscalls() {
    grep "proc_exe=\"$TEST_EXEC\"" "$MONITOR_ENTRY" | sed -n 's/\[sys_\(.*\)\/[0-9]\+\].*/\1/p' | sort -u
}

test_level_logging() {
    local level=$1
    shift
    local -a expected_syscalls=("$@")

    echo "setsyscalllevel $level" | sudo tee $CONTROL_ENTRY >/dev/null
    echo "startlogging" | sudo tee $CONTROL_ENTRY >/dev/null
    reset_monitor

    sudo "$TEST_EXEC"

    local -a logged_syscalls
    mapfile -t logged_syscalls < <(get_logged_syscalls)

    local result=0
    for syscall in "${expected_syscalls[@]}"; do
        if ! printf '%s\n' "${logged_syscalls[@]}" | grep -q "^$syscall$"; then
            echo "[!] Level $level missing syscall '$syscall'"
            result=1
        fi
    done

    if [ $result -eq 0 ]; then
        echo "[+] Level $level"
    fi
    return $result
}

echo "[*] Testing syscall level logging..."
failed=0

level3=(
    #"fork"
    "vfork" "execve" "execveat"
)
test_level_logging 3 "${level3[@]}" || failed=1

level2=(
    "chown" "lchown" "fchown" "fchownat"
    "chmod" "fchmod" "fchmodat"
    #"${level3[@]}"
)
test_level_logging 2 "${level2[@]}" || failed=1

level1=(
    "open" "openat" #"open_by_handle_at"
    "write" "writev" "pwrite64" "pwritev" "pwritev2"
    #"${level2[@]}"
)
test_level_logging 1 "${level1[@]}" || failed=1

if [ $failed -eq 1 ]; then
    echo "[!] Syscall level logging test failed. Exiting..."
    exit 1
fi

echo "[*] Checking for unexpected syscalls from background/signaled processes..."
echo "setsyscalllevel 1" | sudo tee $CONTROL_ENTRY >/dev/null
reset_monitor

(
    trap '' TERM
    sleep 2
) &
dummy_pid=$!

kill -TERM "$dummy_pid"
wait "$dummy_pid" 2>/dev/null || true

sleep 0.1
if grep "proc_exe=\"$TEST_EXEC\"" "$MONITOR_ENTRY" | grep -q .; then
    echo "[!] Unexpected syscall logged during inheritance"
    exit 1
else
    echo "[+] No syscalls logged from signal"
fi

rm -f $TEST_EXEC
echo "[+] All syscall level tests passed."
exit 0
