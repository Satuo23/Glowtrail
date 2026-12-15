#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
: "${ZIG:=zig}"
mkdir -p Preview
"${ZIG}" c++ -target wasm32-freestanding -std=c++20 -nostdlib -fno-exceptions -fno-rtti -fno-builtin -Wl,--no-entry -Wl,--export-dynamic -Wl,--export={storage,bytes,start,revision,saving,commands,stride,render,at,tap,steer,key,sound,music} -ISource/Glowtrail -O3 Tools/wasm.cpp Source/Glowtrail/Trail.cpp -o Preview/game.wasm
python Tools/web.py "$@"
