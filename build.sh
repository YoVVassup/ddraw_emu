#!/usr/bin/env bash
# Build 32-bit ddraw.dll with MinGW-w64 (i686) from MSYS2.
# Usage: ./build.sh [debug]
set -euo pipefail

cd "$(dirname "$0")"

MINGW_ROOT="${MINGW_ROOT:-/c/msys64/mingw32}"
export PATH="$MINGW_ROOT/bin:$PATH"
CXX="$MINGW_ROOT/bin/g++"
CC="$MINGW_ROOT/bin/gcc"
WINDRES="$MINGW_ROOT/bin/windres"

case "${1:-release}" in
    release)
        DIR="Release"
        OPT="-O2 -ffunction-sections"
        SIZEOPTS="-Wl,--gc-sections -s"
        DEFINES="-DWIN32 -D_WINDOWS -D_USRDLL -D_WIN32_WINNT=0x0601 -D_CRT_SECURE_NO_WARNINGS -DNDEBUG"
        ;;
    debug)
        DIR="Debug"
        OPT="-O0 -g"
        SIZEOPTS=""
        DEFINES="-DWIN32 -D_WINDOWS -D_USRDLL -D_WIN32_WINNT=0x0601 -D_CRT_SECURE_NO_WARNINGS -D_DEBUG -DDXEMU_DEBUG=1"
        ;;
    *)
        echo "Usage: $0 [debug]"
        exit 2
        ;;
esac

OUT_DIR="bin/mingw/$DIR"
OBJ_DIR="Build/mingw-$DIR"
mkdir -p "$OUT_DIR" "$OBJ_DIR"

INCLUDES="-I. -I3rdparty -I3rdparty/glad_generated/include"
CXXFLAGS="-std=gnu++11 -m32 -fno-strict-aliasing -fpermissive -w $OPT $DEFINES $INCLUDES"
CFLAGS="-std=gnu11 -m32 -w $OPT $DEFINES $INCLUDES"
RESFLAGS="-I. -I3rdparty -O coff --target=pe-i386"

SOURCES=(
    3rdparty/apihijack.cpp
    3rdparty/glad_generated/src/gl.c
    3rdparty/glad_generated/src/wgl.c
    ddraw/gl_loader.cpp
    dxemu/dxemu_base_class.cpp
    dxemu/dxemu_common.cpp
    ddraw/ddraw_common.cpp
    ddraw/ddraw_main.cpp
    ddraw/ddraw_shader.cpp
    ddraw/ddraw_surface_blit.cpp
    ddraw/gl_program.cpp
    ddraw/gl_render_context.cpp
    ddraw/gl_shader.cpp
    ddraw/iddraw1.cpp
    ddraw/iddraw2.cpp
    ddraw/iddraw4.cpp
    ddraw/iddraw7.cpp
    ddraw/iddraw_base.cpp
    ddraw/iddraw_clipper.cpp
    ddraw/iddraw_color_control.cpp
    ddraw/iddraw_gamma_control.cpp
    ddraw/iddraw_palette.cpp
    ddraw/iddraw_surface1.cpp
    ddraw/iddraw_surface2.cpp
    ddraw/iddraw_surface3.cpp
    ddraw/iddraw_surface4.cpp
    ddraw/iddraw_surface7.cpp
    dinput/dinput_main.cpp
    dshow/dshow_common.cpp
    dshow/dshow_main.cpp
)

echo "Compiling..."
OBJS=()
for src in "${SOURCES[@]}"; do
    obj="$OBJ_DIR/${src//\//_}"
    obj="${obj%.cpp}.o"
    case "$src" in
        *.c) compiler="$CC"; flags="$CFLAGS" ;;
        *) compiler="$CXX"; flags="$CXXFLAGS" ;;
    esac
    if ! $compiler $flags -c "$src" -o "$obj" 2> "$obj.log"; then
        echo "FAILED: $src"
        cat "$obj.log"
        exit 1
    fi
    OBJS+=("$obj")
done

echo "Compiling resources..."
$WINDRES $RESFLAGS ddraw_emu.rc -o "$OBJ_DIR/ddraw_emu.res.o"
OBJS+=("$OBJ_DIR/ddraw_emu.res.o")

echo "Linking..."
$CXX -m32 -shared -o "$OUT_DIR/ddraw.dll" \
    "${OBJS[@]}" \
    ddraw_emu.def \
    -Wl,--enable-stdcall-fixup \
    -Wl,--kill-at \
    $SIZEOPTS \
    -static \
    "$MINGW_ROOT/lib/libwinpthread.a" \
    -lopengl32 -lgdi32 -luser32 -lole32 -loleaut32 -luuid -ladvapi32 \
    -ldbghelp -lpsapi -lcomctl32 -lgdiplus -lddraw -ldxguid -lamstrmid -ldelayimp \
    -lkernel32 -lversion

echo "Built: $OUT_DIR/ddraw.dll"
ls -la "$OUT_DIR/ddraw.dll"

# Build and run the smoke test against the newly built DLL.
SMOKE_EXE="$OBJ_DIR/ddraw_smoke_test.exe"
echo "Building smoke test..."
$CXX $CXXFLAGS tests/smoke_test.cpp -o "$SMOKE_EXE" \
    -static "$MINGW_ROOT/lib/libwinpthread.a" -ldxguid -luser32

echo "Running smoke test..."
"$SMOKE_EXE" "$OUT_DIR/ddraw.dll"
