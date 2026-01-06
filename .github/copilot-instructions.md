# DxEmu DirectDraw Emulation Layer - AI Coding Instructions

## Project Overview
DxEmu is a DirectDraw API compatibility layer that emulates legacy DirectDraw (ddraw.dll) calls for modern systems. It translates old DirectDraw 7 API calls to either OpenGL or Direct3D 9 rendering backends, enabling legacy games from the 1990s-2000s to run on modern hardware.

**Key Constraint**: Builds as a 32-bit DLL (`ddraw.dll`) that replaces the system version via DLL injection/hijacking.

## Architecture

### Core Components

1. **DDraw Module** (`ddraw/`) - DirectDraw API implementation
   - `iddraw*.cpp/hpp` (versions 1-7): COM interface implementations for IDirectDraw
   - `iddraw_surface*.cpp/hpp` (versions 1-7): Surface management and blitting
   - `gl_render_context.cpp/hpp`: OpenGL context creation/management
   - `ddraw_shader.cpp/hpp`, `gl_program.cpp/hpp`: Shader compilation/linking
   - `ddraw_surface_blit.cpp/hpp`: Software and hardware blitting operations
   
2. **DxEmu Core** (`dxemu/`) - Shared infrastructure
   - `dxemu_base_class.cpp/hpp`: Base class for all COM wrappers (ref counting, logging)
   - `dxemu_interface_wrapper.hpp`: Macros for generating COM interface vtables
   - `dxemu_common.hpp`: Shared defines, logging framework, debug flags
   
3. **Input** (`dinput/`) - DirectInput stub (minimal implementation)

4. **DirectX References** (`3rdparty/`)
   - DirectX 7 and 8 headers/libs for API compatibility
   - GLBind for OpenGL function loading

### Rendering Modes (Mutually Exclusive)

The emulator operates in **exactly one** rendering mode per build:
- `DDRAW_PROXY=1`: Pass-through to real ddraw.dll (identity mapping, unused)
- `DDRAW_OPENGL=1`: Translate to OpenGL 1.1-2.0 (`gl_render_context`, `GLRenderContext` class)
- `DDRAW_DIRECT3D=1`: Translate to Direct3D 9 (placeholder, not fully implemented)
- `DDRAW_SOFTWARE=1`: Pure CPU blitting (fallback, slow)

**Build Default** (`ddraw_common.hpp` lines 12-19): `DDRAW_OPENGL=1`

Conditional compilation blocks gate backend-specific code:
```cpp
#if DDRAW_OPENGL
    // OpenGL-specific rendering, context binding, shader operations
#elif DDRAW_DIRECT3D
    // Direct3D 9 rendering setup
#endif
```

## Critical Patterns

### 1. COM Interface Wrapping
All DirectDraw interfaces inherit from `CDDrawBaseClass` → `CDxEmuBaseClass`:
- **Reference Counting**: `AddRef()`, `Release()` track object lifetime
- **Vtable Generation**: Macro `DDrawIntefaceInheritance2(InterfaceName)` creates proper COM vtables
- **Proxy Mode**: Conditional members store original `LPDIRECTDRAW7` pointers when `DDRAW_PROXY=1`

Example (`iddraw7.hpp`):
```cpp
class CDirectDraw7 : DDrawIntefaceInheritance2(DirectDraw7) { 
    #if DDRAW_PROXY
        LPDIRECTDRAW7 m_iddraw7;  // Original interface pointer
    #else
        // Native implementation: render context, surface list, etc.
    #endif
};
```

### 2. Surface/Blitting Pipeline
- **Surface Creation**: `CDirectDraw7::CreateSurface()` → allocates `CDirectDrawSurface7` object
- **Lock/Unlock**: Surface memory access via `Lock()/Unlock()` → mapped to CPU or GPU memory depending on flags (`DDSCAPS_SYSTEMMEMORY` vs `DDSCAPS_VIDEOMEMORY`)
- **Blit Operations**: `Blt()`, `BltFast()` → dispatched to `ddraw_surface_blit.cpp` (handles color conversion, stretching, effects)
- **Flipping**: Double-buffering via `Flip()` → swaps render targets in rendering backend

### 3. Logging & Debug Framework
All modules use centralized logging via `dxemu_common.hpp` macros:
```cpp
#define DDrawDebugLog(Format, ...) DxEmu::debugLog(DxEmuModuleToEnum(DirectDraw), Format, __VA_ARGS__)
DDrawDebugLog("Surface created: %p", surface);  // Only compiles if DDRAW_DEBUG=1
```
- Logs written to `./DxEmu/Logs/` (defined in `dxemu_common.hpp` line 44)
- Surface snapshots dumped to `./DxEmu/SurfaceSnapshots/` for debugging visual artifacts
- Shader source cached in `./DxEmu/Shaders/` for inspection

**To Enable Debug Logging**:
- Set `DXEMU_DEBUG=1` in `dxemu_common.hpp` (currently auto-derived from `CMF_DEBUG`)
- Set `DXEMU_DEBUG_TO_FILE=1` to write to disk

### 4. Module Initialization (`ddraw_main.cpp`)
- **DLL Entry Point**: `DllMain()` (line 65)
  - `DLL_PROCESS_ATTACH`: Call `InitInstance()` to set up global rendering context
  - `DLL_PROCESS_DETACH`: Call `ExitInstance()` for cleanup
- **Export Functions**: `DirectDrawCreate()`, `DirectDrawCreateEx()` etc. exported via `ddraw_emu.def`
- **API Hijacking** (`3rdparty/apihijack.h`): Optional IAT patching to intercept calls from delay-loaded DLLs

## Build Configuration

**Project Type**: Visual Studio 2010 C++ Win32 DLL  
**Platforms**: Win32 only (x86)

### Configurations
- **Debug**: Outputs to `D:\Games\BS\` with debug info (`Build\Debug\` intermediate)
- **Release**: Outputs to `D:\Games\State of War\` optimized (`Build\Release\` intermediate)

### Compiler Settings
- **SSE2 Enabled**: Efficient pixel operations (e.g., `EnableEnhancedInstructionSet=StreamingSIMDExtensions2`)
- **Exception Handling**: Sync (C++ exceptions enabled)
- **Warnings**: Level 4
- **Link**: Delay-load `user32.dll`, `GDI32.dll`, `Gdiplus.dll`, `opengl32.dll` for safe library loading

**Key Dependencies**:
- `ddraw.lib`, `dxguid.lib` (DirectX 7/8)
- `opengl32.lib` (OpenGL)
- `CMFramework` + `GLBind` (custom internal libs)
- `Gdiplus.lib` (GDI+ for image ops)

## Common Workflows

### Adding a New DirectDraw Interface Method
1. Declare in corresponding `iddraw*.hpp` (e.g., `iddraw7.hpp` for IDirectDraw7)
2. Implement in `iddraw*.cpp` (dispatch logic based on rendering mode)
3. Add debug logging: `DDrawDebugLog("Method called with flags 0x%X", flags);`
4. If rendering backend-specific, wrap in `#if DDRAW_OPENGL / #elif DDRAW_DIRECT3D`

### Fixing a Blit Issue
1. Check `ddraw_surface_blit.hpp` for relevant flag handling
2. Verify pixel format conversion in blitting logic (YUV, RGB565, ARGB8888 etc.)
3. If visual artifact, dump surface snapshots: set `DXEMU_DEBUG_TO_FILE=1` and check `./DxEmu/SurfaceSnapshots/`
4. Test with specific game (list in `TODO.txt`): each game has unique blit patterns

### Testing/Debugging
- **Game Testing**: Modify `OutDir` in `.vcxproj` to point to game directory, rebuild
- **Logging**: Enable debug output, search `./DxEmu/Logs/` for errors
- **Performance**: Profiling via `CodeAnalyst/dxEmu.caw` (Intel Code Analyst session file)

## Critical Implementation Details

### Mode Flags & Enums
`ddraw_common.hpp` defines flag conversion helpers:
```cpp
Int32s pixelFormatFlagsToString(DWORD dwFlags, Char* buffer, Int32s size);
Int32s coopLevelFlagsToString(DWORD dwFlags, Char* buffer, Int32s size);
Int32s colorKeyFlagsToString(DWORD dwFlags, Char* buffer, Int32s size);
```
Use these for debugging: parse DDRAW flags into human-readable strings.

### Surface Descriptor Compatibility
DirectDraw 1-4 use `DDSURFACEDESC`, v7 uses `DDSURFACEDESC2` (larger struct).
- `CDDrawBaseClass::hasSurfaceDesc2()` checks version compatibility
- Always copy to/from correct struct size based on IDirectDraw interface version

### Windowed vs Fullscreen
- `CDirectDraw7::SetCooperativeLevel()` controls mode (stored internally)
- `isWindowedMode()` returns current state
- Window message queue integration for resize/move events

## File Organization Rules
- **Headers** (`*.hpp`): Interface declarations, macros, inline utilities
- **Implementations** (`*.cpp`): COM method bodies, rendering logic
- **Backend-Specific Code**: Always check rendering mode defines before implementation
- **Logging Paths**: Relative to application working directory (e.g., game executable folder)

## Known Limitations & TODOs
Refer to `TODO.txt` for incomplete features:
- Many legacy games listed (Arcanum, Icewind Dale, Diablo, Wing Commander, etc.)
- Specific rendering or input issues documented per-game
- Some DirectDraw features (overlays, page flipping edge cases) partially implemented
