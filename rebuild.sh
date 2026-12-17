#!/bin/sh
set -eu
cd "$(dirname "$0")"

echo "=== Хостовые тесты ==="
sh tests/host/run.sh
echo "=== Сборка прошивки и merged.bin ==="
pio run -e esp32-c3
