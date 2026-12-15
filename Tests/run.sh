#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
binary="$(mktemp)"
trap 'unlink "$binary"' EXIT
for suite in adventure sky; do
    "${CXX:-g++}" -std=c++20 -Wall -Wextra -Wshadow -Werror -O2 -ISource/Glowtrail "Tests/$suite.cpp" Source/Glowtrail/Trail.cpp -o "$binary"
    "$binary"
done
