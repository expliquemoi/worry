#!/usr/bin/env bash
# Build Worry.exe for Windows 10 and 11 (MinGW-w64 in MSYS2).
# Desktop core: shared GLFW + OpenGL window and keyboard/gamepad input.
set -euo pipefail
cd "$(dirname "$0")"
cmake -S ../desktop -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build -j4
cp build/Worry.exe Worry.exe
echo "built windows/Worry.exe"
