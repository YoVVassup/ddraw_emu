#!/usr/bin/env bash
# Build and run the D3D9 visual regression test.
# Requires RA2_GAME_DIR (or GAME_DIR): path to the game directory.
# Skips cleanly (exit 0) if the directory or original DLL is missing.
set -euo pipefail
cd "$(dirname "$0")/.."

if [ -z "${RA2_GAME_DIR:-}" ]; then
    echo "[visual-regression-d3d9] SKIP: RA2_GAME_DIR not set"
    exit 0
fi

bash tests/build_visual_regression.sh

# Build D3D9 DLL if needed.
if [ ! -f "bin/mingw/Release/ddraw.dll" ]; then
    cmake -S . -B Build/mingw-d3d9 -G Ninja -D DDRAW_DIRECT3D=ON -D CMAKE_BUILD_TYPE=Release >/dev/null
    ninja -C Build/mingw-d3d9
fi

DLL="$(pwd)/bin/mingw/Release/ddraw.dll"
REF="$(pwd)/tests/reference_menu_d3d9.bmp"

DDRAW_D3D9_REF=1 ./tests/visual_regression_test.exe "$DLL" "$REF"