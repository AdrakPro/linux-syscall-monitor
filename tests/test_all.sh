#!/bin/bash

set -e

echo "== Running All Syscall Monitor Tests =="

for script in tests/0*_*.sh; do
    echo
    echo "== Running: $script =="
    bash "$script"
done

echo
echo "== All Tests Completed =="
