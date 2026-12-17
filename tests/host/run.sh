#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
build=$(mktemp -d)
trap 'rm -rf "$build"' EXIT

count=0
for test in tests/host/*_test.cpp; do
    [ -f "$test" ] || continue
    echo "=== $test ==="
    set -- src/display.cpp src/trainer.cpp
    if [ "$test" = tests/host/wiring_test.cpp ]; then
        set -- "$@" -Itests/host/stubs src/main.cpp
    fi
    g++ -std=c++11 -Wall -Wextra -Werror -Iinclude "$test" "$@" -o "$build/test"
    "$build/test"
    count=$((count + 1))
done
[ "$count" -gt 0 ] || { echo "Тесты не найдены" >&2; exit 1; }
echo "Пройдено тестовых программ: $count"
