# DxEmu - DirectDraw Emulation Layer

A DirectDraw API compatibility layer that enables legacy games from the 1990s-2000s to run on modern Windows systems by translating DirectDraw 7 calls to modern rendering backends (OpenGL or Direct3D 9).

## Overview

DxEmu (`ddraw.dll`) is a drop-in replacement for the deprecated DirectDraw library that acts as an emulation layer. Instead of delegating to the original DirectDraw, it translates API calls to modern graphics APIs, allowing classic games to render on contemporary hardware.

### Supported Games

Games tested and known to work (partially or fully):
- Arcanum
- Icewind Dale
- Diablo
- Wing Commander series
- State of War
- Theme Hospital
- Submarine Titans
- Command & Conquer series
- Worms series
- Fallout series
- Age of Empires
- Planescape Torment
- Throne of Darkness
- Civilization 2
- Jagged Alliance 2 Gold

See `TODO.txt` for comprehensive game list and known issues per title.

## Architecture

For a detailed walkthrough of how DirectDraw calls are translated to OpenGL
(surface memory and textures, framebuffers, blits, color keys, palettes,
clippers, shaders, presentation and tests), see [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md).

### Key Components

- **DDraw Module** (`ddraw/`): DirectDraw API implementation
  - Interface implementations (IDirectDraw 1-7, IDirectDrawSurface 1-7)
  - Surface management and blitting operations
  - Color space and pixel format conversions

- **Rendering Backends**:
  - **OpenGL** (default): GLRenderContext manages OpenGL 1.1-2.0 contexts
  - **Direct3D 9**: Placeholder implementation (not fully developed)
  - **Software**: CPU-based fallback rendering

- **Core Infrastructure** (`dxemu/`):
  - Base COM class with ref-counting
  - Centralized logging framework
  - Interface wrapper macros

- **Input** (`dinput/`): DirectInput stub for keyboard/mouse input

### Rendering Mode

Build with exactly one rendering backend enabled via defines in `ddraw/ddraw_common.hpp`:
```cpp
#define DDRAW_OPENGL   1   // Default: OpenGL rendering
#define DDRAW_DIRECT3D 0   // Alternative: Direct3D 9
#define DDRAW_SOFTWARE 0   // Fallback: CPU blitting
```

## Building

### Requirements
- **MinGW-w64 i686** (from MSYS2, `C:\msys64\mingw32`) or **Visual Studio 2010+**
- **Git submodules** in `3rdparty/` (DirectDraw 7 SDK, DirectX 8 SDK, glad)
- Windows SDK for Win32 APIs

External libraries `CMFramework` and `GLBind` are no longer needed. Their
replacements are in the repository: `dxemu/` (types, config, logging, COM base)
and `ddraw/gl_loader.cpp` with glad (OpenGL and WGL extension loader).

Third-party headers and tools are Git submodules in `3rdparty/`:

- `3rdparty/directdraw` — DirectDraw 7 SDK (`Olde-Skuul/directdraw`, branch `main`; `Include/ddraw.h` is used)
- `3rdparty/directx8` — DirectX 8 SDK (`edgeforce/directx8`, branch `msdx8`; `include/dinput.h` is used)
- `3rdparty/glad` — glad 2 generator (`dav1dde/glad`, branch `glad2`)

The glad C loader files in `3rdparty/glad_generated/` are checked in, so a normal
build does not need Python. Regenerate them from the glad submodule after changing
the API or extension list (requires Python 3.8+ with Jinja2):

```
PYTHONPATH=3rdparty/glad python -m glad --quiet \
  --api "gl:compatibility=3.3,wgl:compatibility=1.0" \
  --extensions "GL_ARB_shader_objects,GL_ARB_vertex_shader,GL_ARB_fragment_shader,GL_ARB_vertex_buffer_object,GL_ARB_pixel_buffer_object,GL_ARB_multitexture,GL_EXT_framebuffer_object,GL_EXT_framebuffer_blit,GL_EXT_texture_filter_anisotropic,GL_ATI_meminfo,GL_NVX_gpu_memory_info,WGL_ARB_pixel_format,WGL_ARB_multisample,WGL_ARB_create_context,WGL_ARB_extensions_string,WGL_EXT_swap_control,WGL_AMD_gpu_association" \
  --out-path 3rdparty/glad_generated c --loader
```

After cloning, initialize the submodules before you build:

```
git submodule update --init --recursive
```

Or clone with `git clone --recursive`.

### Build Steps (MinGW-w64, verified)

1. Install MSYS2 with the `mingw-w64-i686-gcc` package (`C:\msys64\mingw32`).
2. Run `./build.sh release` (or `./build.sh debug`) in the repository root.
3. The DLL is written to `bin/mingw/Release/ddraw.dll` (or `bin/mingw/Debug/ddraw.dll`).
   MinGW outputs are kept separate from MSVC outputs (`bin/Release` and `bin/Debug`).

### Build Steps (Visual Studio 2026, verified)

1. Open `dxEmu.sln` in Visual Studio (platform toolset `v145` is set in the project).
2. Select **Release|Win32** (Debug|Win32 is also configured).
3. Build the solution. The DLL is written to `bin\Release\ddraw.dll`.

Command line: `MSBuild.exe dxEmu.sln /p:Configuration=Release /p:Platform=Win32 /m`

### Build Steps (CLion, verified)

1. Open the repository folder in CLion. CLion reads `CMakeLists.txt`.
2. Select a 32-bit toolchain: MinGW-w64 i686 (`C:\msys64\mingw32`) or Visual Studio x86.
3. Build **Release**. Result: `bin\Release\ddraw.dll` for MSVC, or `bin\mingw\Release\ddraw.dll` for MinGW.
   Debug builds go to `bin\Debug\ddraw.dll` or `bin\mingw\Debug\ddraw.dll`.

With the Visual Studio generator, CMake selects the `Win32` platform automatically.
With Ninja and MSVC, select the x86 toolchain architecture in CLion.
The MSVC CMake build uses the static runtime (`/MT`), like the `.vcxproj` build.

Delay-loading of `user32`, `gdi32`, `gdiplus` and `opengl32` is kept as in the
original project configuration. Removing it was tried while investigating a
reported MSVC `LoadLibrary` hang, but the hang did not reproduce with
delay-loading enabled, so the removal was reverted and is not a confirmed fix.

### Smoke test

The CMake build also creates `ddraw_smoke_test`. It loads `ddraw.dll`, checks the
exports and calls `DirectDrawCreateEx` with `IID_IDirectDraw7` (no game needed).

```
cmake --build Build/cmake-mingw
ctest --test-dir Build/cmake-mingw --output-on-failure

cmake --build Build/cmake-msvc --config Release
ctest --test-dir Build/cmake-msvc -C Release --output-on-failure
```

Manual run from the repository root: `ddraw_smoke_test.exe bin\Release\ddraw.dll`
for MSVC, or `ddraw_smoke_test.exe bin\mingw\Release\ddraw.dll` for MinGW
(the executable is in your CMake build folder).

On Git Bash, running a test executable through `cmd /c` can hang because Git
Bash rewrites `/c`. Run tests directly, or set `MSYS2_ARG_CONV_EXCL='*'` when
using `cmd /c`. Without this, `cmd` opens an interactive shell and waits for
input, which looks like a load hang.

### Visual regression test

The test compares the game's rendered menu against a reference capture. It requires
a real installation of Command & Conquer: Yuri's Revenge (Steam version) and the
original `ddraw.dll`. The test directory contains Yuri's Revenge, not Red Alert 2.
Installations that use DDrawCompat are not supported, because dxemu is
incompatible with DDrawCompat.

Environment variables:

- `RA2_GAME_DIR` (or `GAME_DIR`): path to the game directory (the folder that
  contains `gamemd.exe` or `game.exe`). Required.
- The game directory must contain either `ddraw.dll.original` (preferred) or an
  unmodified `ddraw.dll` that differs from the test build. If neither is present,
  the test skips cleanly (exit code 0) so it is safe to run in CI.

Run:

```
RA2_GAME_DIR="D:/SteamLibrary/steamapps/common/Command & Conquer Red Alert II"   tests/run_visual_regression.sh
```

The script builds the test, installs the test DLL, runs the game windowed at
800x600, captures the client area, and restores the original DLL. If the game
directory or original DLL is missing, the test prints a `SKIP:` line and exits 0.

### Output
- `ddraw.dll` (32-bit): Drop into the game directory (same folder as the game `.exe`)
- `dxemu.ini` (optional): Config file loaded from the current working directory
- Runtime data: `./DxEmu/` is relative to the game's current working directory. DxEmu creates `./DxEmu/Logs/` and `./DxEmu/Shaders/` automatically and writes logs to `./DxEmu/Logs/ddraw.log`.

### Config file (`dxemu.ini`)

DxEmu reads `dxemu.ini` from the current working directory in `DllMain` (usually the game folder). Missing files and missing keys use the defaults below. An example with all supported keys:

```ini
[application]
forceSingleCore=0
debug=0

[window]
forceWindowed=0
forceFullscreen=0
forceGeometry=0
allowProgrammaticResize=1
allowMovement=1
multiMonitor=0
forcedWidth=0
forcedHeight=0
forcedBpp=0
forcedXPos=0
forcedYPos=0

[texture]
minFilter=0
magFilter=0
maxAnisotropy=0

[directDraw]
surfaceSnapshots=0
surfaceBorder=0
```

Format rules:
- Sections use `[name]`, keys use `key=value`; spaces around names and values are trimmed.
- Empty lines and lines starting with `;` or `#` are ignored.
- Section and key names are case-insensitive. Unknown sections and keys are ignored.
- Boolean values accept `1`, `true`, `yes` and `on` (case-insensitive) as enabled. Any other value is disabled.
- Integer keys use decimal `atoi` parsing. `surfaceSnapshots` uses `strtoul(value, NULL, 0)`, so decimal and `0x` hex bitmasks work.
- Invalid numbers become `0`; values are not range-checked.

| Section / key | Default | Meaning |
|---|---:|---|
| `[application] forceSingleCore` | `0` | Restricts the process to one CPU core with `SetProcessAffinityMask`. |
| `[application] debug` | `0` | Stored debug flag. The menu/status-bar UI branch is disabled when `DDRAW_INGAME_RENDER=1` (the default build). |
| `[window] forceWindowed` | `0` | Forces windowed mode. Disables fullscreen display-mode changes. |
| `[window] forceFullscreen` | `0` | Forces fullscreen mode when the game asks for normal cooperative level. `forceWindowed` has priority. |
| `[window] forceGeometry` | `0` | Uses `forcedXPos`, `forcedYPos`, `forcedWidth` and `forcedHeight` for the client area. |
| `[window] allowProgrammaticResize` | `1` | Gates programmatic resize (SetWindowPos). User resize via the window border is always blocked (WS_SIZEBOX removed), regardless of this flag. Set to `0` for games that crash on resize (e.g. Yuri's Revenge). |
| `[window] allowMovement` | `1` | Allows moving the game window. |
| `[window] multiMonitor` | `0` | Uses virtual-screen dimensions (all monitors) instead of the primary screen for automatic fullscreen size. |
| `[window] forcedWidth`, `forcedHeight` | `0` | Forced width and height in pixels when `forceGeometry=1`. |
| `[window] forcedBpp` | `0` | Forced colour depth when nonzero; `0` keeps the requested or current depth. |
| `[window] forcedXPos`, `forcedYPos` | `0` | Forced client-area position in pixels when `forceGeometry=1`. |
| `[texture] minFilter`, `magFilter` | `0` | `0` selects `GL_NEAREST`; any nonzero value selects `GL_LINEAR`. |
| `[texture] maxAnisotropy` | `0` | `0` disables anisotropic filtering; a nonzero value is clamped to the driver maximum. |
| `[directDraw] surfaceSnapshots` | `0` | Debug-build bitmask: `1` = save on surface update, `2` = before unlock/blit, `4` = after blit. Saves BMP files to `./DxEmu/SurfaceSnapshots/<instance>/`. Ignored in release builds. |
| `[directDraw] surfaceBorder` | `0` | Debug-build shader border inset in pixels for the `SrcBorder` uniform. |

### Shaders (`./DxEmu/Shaders/`)

`DXEMU_PATH_DDRAW_SHADER` points to `./DxEmu/Shaders/`, relative to the game's current working directory. DxEmu loads the shaders from its embedded resources in `ddraw_emu.rc` and writes a readable copy to:

- `./DxEmu/Shaders/surface_blit_shader.vert`
- `./DxEmu/Shaders/surface_blit_shader.frag`

These files are for inspection only; DxEmu overwrites them at each load and does not read them back. To change a shader, edit the RCDATA resource in `ddraw_emu.rc` and rebuild `ddraw.dll`. DxEmu creates `./DxEmu/Shaders/` automatically. If the file cannot be created or written, DxEmu logs an error and still uses the shader from its embedded resource.

## Installation

1. Copy `ddraw.dll` to your game's directory (same folder as the game executable)
2. Run the game normally
3. DxEmu will intercept DirectDraw calls and translate them to OpenGL

### Debugging and `./DxEmu/Logs/`

Build a debug DLL with `./build.sh debug` (or CMake `Debug`) to enable `DDRAW_DEBUG`/`DXEMU_DEBUG` and the verbose `DDrawDebugLog`/`DInputDebugLog` messages. `DDrawErrorLog` and GLBind diagnostics are available in both debug and release builds.

Runtime log behaviour:
- `DxEmu::debugLog` sends every line to `OutputDebugStringA` with a `[DirectDraw]`, `[DxEmu]`, `[OpenGL]`-style prefix.
- The same lines are written automatically to `./DxEmu/Logs/ddraw.log`, relative to the game's current working directory.
- DxEmu creates `./DxEmu/`, `./DxEmu/Logs/` and `./DxEmu/Shaders/` automatically. The log file is recreated at the start of each process run and each line is written immediately.
- The game's own `OutputDebugStringA` output is captured by the IAT hook, forwarded with the `[$DebugOutput ...]` prefix, and also saved to `ddraw.log`.
- No environment variable or config key is needed. If `ddraw.log` cannot be created (for example, the working directory is read-only), logging continues through `OutputDebugStringA` only.

To debug through these logs:
1. Build `Debug` (for verbose API logs) or `Release` (startup, errors, GLBind diagnostics and captured game output) and run the game.
2. Open `./DxEmu/Logs/ddraw.log` in the game's working directory. You can also attach a debugger (Visual Studio **Debug > Attach to Process**, WinDbg) or run Sysinternals **DebugView** to see `OutputDebugStringA` lines live.
3. Filter for `[DirectDraw]`, `[DxEmu]`, `[$DebugOutput ...]` or `$OpenGL` to find API calls, errors and messages from the game.
4. If the log file is missing, check that the game's working directory is writable; logging does not stop the game when the file cannot be opened.
5. For visual issues, enable `surfaceSnapshots` in `dxemu.ini` (debug build) and inspect `./DxEmu/SurfaceSnapshots/`. For shader issues, inspect the files in `./DxEmu/Shaders/` as described above; to change a shader, edit `ddraw_emu.rc` and rebuild.

## Implementation Details

### COM Interface Pattern
All DirectDraw interfaces follow a consistent wrapper pattern:
```cpp
class CDirectDraw7 : DDrawIntefaceInheritance2(DirectDraw7)
{
    // Conditional compilation for proxy vs. native implementation
    #if DDRAW_PROXY
        LPDIRECTDRAW7 m_iddraw7;  // Pass-through to real ddraw
    #else
        GLRenderContext* m_renderContext;  // Native OpenGL rendering
    #endif
};
```

### Surface Pipeline
1. **CreateSurface**: Allocates `CDirectDrawSurface7` with memory layout
2. **Lock**: Maps surface memory to CPU or GPU buffers
3. **Blit**: Transfers/transforms pixels between surfaces
4. **Flip**: Swaps front/back buffers for animation
5. **Unlock**: Commits surface changes to rendering backend

### Rendering Flow
- **Windowed Mode**: Renders to window's OpenGL context via WGL
- **Fullscreen Mode**: Creates full-screen window with exclusive rendering context
- **Double Buffering**: Managed via `SwapBuffers()` for smooth animation

## Known Limitations

- **Overlays**: Not fully implemented
- **Page Flipping**: Edge cases may not work correctly
- **Direct3D Backend**: Incomplete; OpenGL is the only mature path
- **Input**: DirectInput pass-through stub (minimal); window mouse and keyboard input goes straight to the game
- **Fullscreen Transitions**: Some games may not restore properly

See `TODO.txt` for game-specific workarounds and issues.

## Development Guide

For contributing to DxEmu, see [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) for the rendering pipeline and [`.github/copilot-instructions.md`](.github/copilot-instructions.md) for architecture patterns, development workflows, and code conventions.

### Adding a New Method
1. Declare in `ddraw/iddraw*.hpp`
2. Implement in `ddraw/iddraw*.cpp`
3. Add debug logging via `DDrawDebugLog()`
4. Wrap rendering-specific logic in `#if DDRAW_OPENGL` blocks

### Debugging Rendering Issues
1. Build the debug DLL (`./build.sh debug`) and run the game; verbose API logs and errors go to `OutputDebugStringA` and to `./DxEmu/Logs/ddraw.log` automatically.
2. Read `./DxEmu/Logs/ddraw.log` to inspect API traces, errors and captured game `OutputDebugStringA` output. The folder and file are created automatically.
3. Enable `surfaceSnapshots` in `dxemu.ini` (debug build) and inspect `./DxEmu/SurfaceSnapshots/`.
4. Inspect `./DxEmu/Shaders/surface_blit_shader.vert` and `.frag` to see the compiled shader text; DxEmu creates `./DxEmu/Shaders/` automatically. To change the shader, edit the RCDATA resources in `ddraw_emu.rc` and rebuild.
5. Test with a specific game from `TODO.txt` list.

## Performance

- **OpenGL Backend**: Hardware-accelerated; 60+ FPS on modern GPUs
- **Software Backend**: CPU-bound; typically 10-30 FPS (fallback only)
- **Memory**: Minimal overhead; surfaces allocated on first use

SSE2 instructions used for optimized pixel operations (`EnableEnhancedInstructionSet=StreamingSIMDExtensions2`).

## Resize blocking

User resize via the window border is always blocked: `WS_SIZEBOX` is removed from the window style, so no resize cursor appears and the border is not draggable. Programmatic resize (`SetWindowPos` with a new size) is gated by `allowProgrammaticResize` in `dxemu.ini` (default `1`). Set `allowProgrammaticResize=0` for games that crash on resize (e.g. Yuri's Revenge).

When the window style changes (via `SWP_FRAMECHANGED`), `WM_NCCALCSIZE` is handled to preserve the original client area: `DefWindowProc` calculates the new (thinner) frame, then the client size is restored from `rgrc[2]`. This keeps rendering from breaking (`SurfaceBlit`), while applying the thinner border.

## Per-game configuration notes

- **Yuri's Revenge** (Command & Conquer: Yuri's Revenge): requires `allowProgrammaticResize=0` in `dxemu.ini`. The game crashes when the window is resized. Other games can leave the default (`allowProgrammaticResize=1`).

## License

MIT License - See [LICENSE](LICENSE) file for details.

Copyright © 2026 Gabriel Max (dev.zetta@gmail.com)

## References

- DirectDraw 7 Documentation: [MSDN](https://docs.microsoft.com/en-us/windows/win32/directdraw/directdraw)
- Game Compatibility: See `TODO.txt` for per-game notes and workarounds
- Architecture: See [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) for how the DirectDraw to OpenGL emulation works, and `.github/copilot-instructions.md` for implementation patterns

## Contributing

When modifying this codebase:
1. Follow the COM interface pattern established in existing code
2. Use the centralized logging framework (`DDrawDebugLog`)
3. Test with games from the `TODO.txt` compatibility list
4. Document game-specific workarounds in `TODO.txt`
5. Update this README if changing core architecture
