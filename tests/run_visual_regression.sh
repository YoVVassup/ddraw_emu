#!/usr/bin/env bash
# Build and run the visual regression test.
# Requires RA2_GAME_DIR (or GAME_DIR): path to the game directory.
# Skips cleanly (exit 0) if the directory or original DLL is missing.
set -euo pipefail
cd "$(dirname "$0")/.."

bash tests/build_visual_regression.sh

DLL="$(pwd)/bin/mingw/Release/ddraw.dll"
REF="$(pwd)/tests/reference_menu.bmp"

if [ -z "${RA2_GAME_DIR:-}" ]; then
    echo "[visual-regression] SKIP: RA2_GAME_DIR not set"
    exit 0
fi

./tests/visual_regression_test.exe "$DLL" "$REF"
