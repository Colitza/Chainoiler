#!/bin/sh
# Teste pe PC: ./test/run.sh
set -e
cd "$(dirname "$0")/.."
out=$(mktemp -d); trap 'rm -rf "$out"' EXIT
g++ -std=c++17 -Wall -Wextra -g -fsanitize=address,undefined test/test_core.cpp lib/core/dial.cpp -o "$out/t"
"$out/t"
