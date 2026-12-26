#!/usr/bin/env bash
# Capture a D3D9 visual-regression reference bitmap from a game directory.
# Requires RA2_GAME_DIR (or GAME_DIR). Builds the D3D9 backend first.
set -euo pipefail
cd "$(dirname "$0")/.."

MINGW_ROOT="${MINGW_ROOT:-/c/msys64/mingw32}"
export PATH="$MINGW_ROOT/bin:$PATH"

# Build D3D9 DLL.
cmake -S . -B Build/mingw-d3d9 -G Ninja -D DDRAW_DIRECT3D=ON -D CMAKE_BUILD_TYPE=Release >/dev/null
ninja -C Build/mingw-d3d9 ddraw_emu

bash tests/build_visual_regression.sh

DLL="$(pwd)/bin/mingw/Release/ddraw.dll"
# cmake places the DLL under bin/mingw/Release for MinGW; fall back to build dir.
if [ ! -f "$DLL" ]; then DLL="$(pwd)/Build/mingw-d3d9/ddraw.dll"; fi

OUT="$(pwd)/tests/reference_menu_d3d9.bmp"

if [ -z "${RA2_GAME_DIR:-}" ] && [ -z "${GAME_DIR:-}" ]; then
    echo "[capture-d3d9] SKIP: RA2_GAME_DIR not set"
    exit 0
fi
GDIR="${RA2_GAME_DIR:-$GAME_DIR}"

DDRAW_D3D9_REF=1 ./tests/visual_regression_test.exe "$DLL" --capture "$OUT" 2>&1 || true
echo "[capture-d3d9] output: $OUT"