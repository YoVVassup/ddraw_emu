# Direct3D 9 Backend: Implementation Progress

This file tracks the implementation progress of the Direct3D 9 backend
against `docs/DIRECT3D9_PLAN.md`. Update it as phases complete.

## Status legend
- Done: implemented and verified (build + smoke tests pass).
- Partial: implemented but has known gaps.
- Pending: not started.

## Phase status

| Phase | Title | Status | Notes |
|---|---|---|---|
| 0 | Build and config wiring | Done | `DDRAW_DIRECT3D=1` builds and links; `d3d9.dll` delay-loaded. |
| 1 | Render device and context | Done | Device creation, viewport, present, device loss reset. |
| 2 | Surface GPU storage | Done | A8R8G8B8 textures, render targets, staging surfaces. |
| 3 | CPU/GPU synchronization | Done | `renderSurface` eagerly downloads the render-target texture into the DIB (`downloadD3D9Texture`), so the DIB stays current after every GPU write; `validateSystemMemory` is a no-op in D3D9. `updateSurfaceRegion` uploads the DIB to the texture. Lock/Unlock and GetDC/ReleaseDC keep DIB and GPU in sync. |
| 4 | Blit pipeline | Done | Color fill, plain blit, clipping, clipper regions. |
| 5 | Shaders and color keys | Done (CPU) | Color keys handled via alpha + blend states; palettes expanded on CPU at upload. No HLSL shader needed. |
| 6 | Presentation | Done | `presentD3D9` uploads primary DIB and draws quad to back buffer. |
| 7 | Palettes and clippers | Done | Palettes handled via CPU expansion; clippers backend-independent. |
| 8 | Input, cursor, window | Done | Input forwarding smoke test passes. D3D9 present params follow `isWindowedMode()` (`Windowed=FALSE` in fullscreen, back buffer from the current display mode, refresh rate set). The fullscreen cooperative level is applied at device creation; `changeDisplayMode` resets the device with the new params. |
| 9 | Tests and CI | Done | D3D9 smoke tests run in CI via the REF/WARP fallback (`DDRAW_D3D9_REF=1`). `tests/reference_menu_d3d9.bmp` captured and committed; CI compares D3D9 against it (skips cleanly without a game directory). |

## Recent changes

- Alpha preservation in 32-bit destination blits (`preserveDstAlpha`).
- Source alpha handling controlled by `preserveSrcAlpha`.
- D3D9 render device access guarded during `renderSurface` (`D3D9RenderDeviceLock`).
- GL frame path guarded the same way for consistency.
- Simplified D3D9 blit flags: `FlagColorMode` renamed to `FlagRemapPalette`; unused combined constants removed.
- GL palette remapping in embedded fragment shader (DestPalette lookup).
- `updateSurfaceRegion` on D3D9 now uploads the DIB to the texture, so GetDC-drawn content reaches the GPU.
- `renderSurface` on D3D9 eagerly downloads the render-target texture into the DIB; the redundant `bRefreshSystemMemory` flag and stored encoding fields were removed.
- D3D9 fullscreen: `updateD3D9PresentParams` builds `D3DPRESENT_PARAMETERS` from `isWindowedMode()` and the current display mode; the fullscreen cooperative level is applied at device creation, and `changeDisplayMode` resets the device. The deferred `m_bD3D9ResetPending` reset in `initializeWindow` was removed as unreachable (SetCooperativeLevel only succeeds before the device exists).

## Verified commands

- D3D9 build: `cmake --build Build/cmake-mingw-d3d9`
- D3D9 smoke: `Build/cmake-mingw-d3d9/ddraw_smoke_test.exe bin/mingw/Debug/ddraw.dll`
- GL build: `cmake --build Build/cmake-mingw-gl`
- GL smoke: `Build/cmake-mingw-gl/ddraw_smoke_test.exe bin/mingw/Debug/ddraw.dll`

## Next candidates

- Phase 9: D3D9 reference bitmap captured (`tests/reference_menu_d3d9.bmp`); CI compares D3D9 against it.
- (Phase 3 complete.)
