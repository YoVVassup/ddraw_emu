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
| 3 | CPU/GPU synchronization | Partial | Lock/Unlock round-trip works (blit reads DIB). GetDC/ReleaseDC now uploads DIB to texture via `updateSurfaceRegion`. `validateSystemMemory`/`validateVideoMemory` still mostly no-ops. |
| 4 | Blit pipeline | Done | Color fill, plain blit, clipping, clipper regions. |
| 5 | Shaders and color keys | Done (CPU) | Color keys handled via alpha + blend states; palettes expanded on CPU at upload. No HLSL shader needed. |
| 6 | Presentation | Done | `presentD3D9` uploads primary DIB and draws quad to back buffer. |
| 7 | Palettes and clippers | Done | Palettes handled via CPU expansion; clippers backend-independent. |
| 8 | Input, cursor, window | Partial | Input forwarding smoke test passes. Fullscreen mode (Windowed=FALSE) not implemented. |
| 9 | Tests and CI | Partial | Smoke tests pass on D3D9. No D3D9 visual-regression reference yet; CI has no D3D9 device. |

## Recent changes

- Alpha preservation in 32-bit destination blits (`preserveDstAlpha`).
- Source alpha handling controlled by `preserveSrcAlpha`.
- D3D9 render device access guarded during `renderSurface` (`D3D9RenderDeviceLock`).
- GL frame path guarded the same way for consistency.
- Simplified D3D9 blit flags: `FlagColorMode` renamed to `FlagRemapPalette`; unused combined constants removed.
- GL palette remapping in embedded fragment shader (DestPalette lookup).
- `updateSurfaceRegion` on D3D9 now uploads the DIB to the texture, so GetDC-drawn content reaches the GPU.

## Verified commands

- D3D9 build: `cmake --build Build/cmake-mingw-d3d9`
- D3D9 smoke: `Build/cmake-mingw-d3d9/ddraw_smoke_test.exe bin/mingw/Debug/ddraw.dll`
- GL build: `cmake --build Build/cmake-mingw-gl`
- GL smoke: `Build/cmake-mingw-gl/ddraw_smoke_test.exe bin/mingw/Debug/ddraw.dll`

## Next candidates

- Phase 8: implement fullscreen present params (Windowed=FALSE) and device reset on mode change.
- Phase 9: add a D3D9 visual-regression reference capture and WARP-based CI.
- Phase 3: make `validateSystemMemory` download texture to DIB for full sync parity.
