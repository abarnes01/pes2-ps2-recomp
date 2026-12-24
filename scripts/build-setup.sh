#!/usr/bin/env bash
# Builds "PES2 Setup.exe" (Windows, in Git Bash). Needs the engine's tools: bash engine/scripts/setup.sh --native-only
set -euo pipefail
cd "$(dirname "$0")/../setup"
bin="$(cd ../engine/tools/portable/llvm-mingw/bin && pwd)"; tmp="$(mktemp -d)"; trap 'rm -rf "$tmp"' EXIT
"$bin/windres" setup.rc "$tmp/setup.o"
"$bin/clang++" -std=c++20 -O2 -Wall -Wextra -municode -mwindows -static -s -DUNICODE -D_WIN32_WINNT=0x0A00 setup.cpp "$tmp/setup.o" -o "../PES2 Setup.exe" -lcomctl32 -lole32 -luuid -lshell32 -lgdi32
ls -l "../PES2 Setup.exe"
