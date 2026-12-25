#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."

MINGW_ROOT="${MINGW_ROOT:-/c/msys64/mingw32}"
export PATH="$MINGW_ROOT/bin:$PATH"
CXX="$MINGW_ROOT/bin/g++"

OUT="tests/visual_regression_test.exe"
$CXX -std=gnu++11 -m32 -O1 -g -I. -I3rdparty \
    tests/visual_regression_test.cpp -o "$OUT" \
    -static "$MINGW_ROOT/lib/libwinpthread.a" \
    -luser32 -lgdi32 -lkernel32
echo "Built: $OUT"