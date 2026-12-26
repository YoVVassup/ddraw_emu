# Direct3D 9 Backend: Phased Implementation Plan

This document is a plan for bringing `DDRAW_DIRECT3D` to parity with the
OpenGL backend. It lists the missing pieces and the gaps between the two
paths. It is a planning document, not an implementation.

## Current state

- `DDRAW_DIRECT3D` is selectable in `ddraw/ddraw_common.hpp` (`DDRAW_OPENGL 0`,
  `DDRAW_DIRECT3D 1`), but almost every `#elif DDRAW_DIRECT3D` branch is
  empty.
- The only working D3D9 code is in `CDirectDraw7::initializeRenderingDevice`
  (`ddraw/iddraw7.cpp`, around the `Direct3DCreate9` block): it loads
  `d3d9.dll`, creates the `IDirect3D9` interface, reads the display mode,
  fills `D3DPRESENT_PARAMETERS`, creates an `IDirect3DDevice9`, and sets a
  handful of render states.
- `DDrawGLCheckError()` and all `gl*` calls are OpenGL-only. There is no D3D9
  equivalent of the loader, the context, the framebuffer, or the shader bank.
- Builds: `CMakeLists.txt` and `ddraw_emu.vcxproj` link `opengl32` and delay-load
  it. They do not link `d3d9.lib`. `d3d9.dll` must be delay-loaded the same way.
- CI has no D3D9 device: GitHub runners are headless and Mesa provides only
  OpenGL. A D3D9 build needs WARP or a software rasterizer, or must be excluded
  from CI.

## Guiding principle

Keep the CPU side (DIB sections, `Lock`/`GetDC`, palettes, clippers, COM
wrappers) backend-independent. Replace only the GPU side: context, surfaces'
GPU copies, blit, and presentation. Mirror the OpenGL file layout so the two
backends stay comparable: `d3d_render_context.*`, `d3d_loader.*` (or inline),
`d3d_shader.*`.

## Phase 0 - Build and config wiring

Goal: `DDRAW_DIRECT3D=1` compiles and links.

- Add `d3d9.lib` to `target_link_libraries` in `CMakeLists.txt` (MSVC and
  MinGW) and to `AdditionalDependencies` in `ddraw_emu.vcxproj`.
- Add `/DELAYLOAD:d3d9.dll` to the MSVC link options, matching `opengl32.dll`.
- Add `D3D9.h` include path (Windows SDK already ships it; no submodule
  needed).
- Make `DDRAW_DIRECT3D` imply `DDRAW_OPENGL 0` and vice versa in
  `ddraw/ddraw_common.hpp`; keep `DDRAW_SOFTWARE` as a third, still-unbuilt
  option.
- Gate every `gl*`/`wgl*` call behind `#if DDRAW_OPENGL` so the D3D9 build
  has no undefined symbols. Audit `gl_render_context.cpp`, `gl_shader.cpp`,
  `gl_program.cpp`, `gl_loader.cpp`, `ddraw_shader.cpp`, `iddraw_surface7.cpp`.

Exit criterion: a Debug and Release build with `DDRAW_DIRECT3D 1` links
cleanly (no OpenGL symbols).

## Phase 1 - Render device and context

Goal: one D3D9 device, made current, released on destruction.

- Finish `initializeRenderingDevice` (the partial code around line 1587):
  - create the device with `D3DCREATE_MIXED_VERTEXPROCESSING` (hardware, then
    software fallback), as already attempted;
  - store `IDirect3DDevice9*` in `RenderDevice` instead of (or beside)
    `GLRenderContext*`;
  - create a default render target and a depth-stencil surface.
- Implement `GLRenderContext`'s D3D9 counterpart or generalize `RenderDevice`
  to hold either backend (preferred: a small `RenderContext` interface with
  `bind`/`unbind`/`swapBuffers`/`clear`).
- `acquireRenderDevice`/`releaseRenderDevice`: D3D9 has no "make current"
  concept, but keep the recursive per-thread counter and critical section so
  the rest of the code is unchanged. Device loss (`D3DERR_DEVICELOST`) must be
  handled here: `TestCooperativeLevel`, then `Reset` with the saved present
  params.
- `updateViewport`: set the D3D9 viewport and projection. Replace the GL
  matrix calls with `SetViewport` and a projection matrix passed to shaders
  (or fixed-function `SetTransform`).
- `swapBuffers`: `IDirect3DDevice9::Present`.
- `renderFrame` in `iddraw7.cpp`: replace `glBlitFramebufferEXT` +
  `SwapBuffers` with a textured quad (or `StretchRect`) from the primary
  surface to the back buffer, then `Present`.
- Destruction: release device, D3D9 interface, and the loaded library in
  `~CDirectDraw7`.

Exit criterion: a window opens, clears to black, and presents without
crashing.

## Phase 2 - Surface GPU storage

Goal: every `CDirectDrawSurface7` has a D3D9 texture (and, for render
targets, a render-target texture + depth stencil).

- `Framebuffer` struct: add a D3D9 branch with `IDirect3DTexture9*` (or
  `IDirect3DSurface9*` for render targets), `IDirect3DSurface9* renderTarget`,
  `IDirect3DSurface9* depthStencil`. Keep the DIB section (`hDC`, `hBitmap`)
  unchanged.
- `initializeInternal`: create the texture with the same format table as the
  GL path (8/16/24/32 bpp, 565 vs 5551). Use `D3DUSAGE_RENDERTARGET` when
  the surface can be a render target (primary, backbuffers, offscreen with
  `DDSCAPS_VIDEOMEMORY`), and `D3DPOOL_DEFAULT` for those; `D3DPOOL_MANAGED`
  for plain textures.
- `validateFramebuffer`/`createFramebuffer`: no-op for D3D9 (render target is
  the texture's surface). Keep the call sites working.
- `getCurrentFramebuffer`: return the render-target surface handle.
- Destructor (`~CDirectDrawSurface7`): release texture and surfaces under
  `acquireRenderDevice`.

Exit criterion: surfaces create and destroy without leaking; `GetSurfaceDesc`
unchanged.

## Phase 3 - CPU/GPU synchronization

Goal: `Lock`/`Unlock`/`GetDC`/`ReleaseDC` keep the DIB and the texture in
sync, mirroring `validateSystemMemory`/`validateVideoMemory`.

- `validateSystemMemory`: `IDirect3DSurface9::LockRect` on the render target,
  copy texels into the DIB (or use `GetRenderTargetData` into a system-memory
  surface), then `UnlockRect`. Format conversion must match the GL
  `glGetTexImage` path (BGRA/565/etc.).
- `validateVideoMemory`: upload the DIB into the texture with
  `UpdateTexture` (managed) or `LockRect`+memcpy (default pool), matching
  `glTexSubImage2D`. Set `bRefreshVideoMemory`/`bRefreshSystemMemory` flags
  exactly as in the GL path.
- `lockSurfaceRegion`/`unlockSurfaceRegion`: keep the DIB pointer logic; only
  the upload trigger changes.
- `GetDC`/`ReleaseDC`: as in GL (`validateSystemMemory`, then `GdiFlush`,
  then upload).

Exit criterion: Lock/Unlock round-trips preserve pixels; the existing
`SurfaceLockUnlock` smoke test passes under D3D9.

## Phase 4 - Blit pipeline

Goal: `renderSurface` works for color fills, plain blits, and format
conversion.

- Replace the GL scissor/quad draw with D3D9:
  - bind the destination render target;
  - set viewport to the surface size;
  - for each clip rectangle, set the scissor rect (`SetScissorRect` with
    `D3DRS_SCISSORTESTENABLE`) and draw a textured quad, or use
    `StretchRect`/`UpdateTexture` for the fast path.
- Color fill: `Clear` with the clip rect, or `FillRect`-style quad with a
  solid color (unpack `dwFillColor` like `unpackColor`).
- Plain blit (no keys, no palettes): fixed-function textured quad with
  `SetTexture`, `SetSamplerState` (filtering from `dxemu.ini`), and
  `DrawPrimitiveUP`.
- Format conversion: handled by the texture formats chosen in Phase 2 plus
  the sampler; no shader needed for same-format copies.
- Rectangles and the windowed-primary `iAdjX/iAdjY` offset: reuse the
  existing rectangle math unchanged.

Exit criterion: `SurfaceBlit`, `BlitFormatConversion`, `BlitRectClipping`,
`BlitClipper` smoke tests pass under D3D9.

## Phase 5 - Shaders and color keys

Goal: palette lookup and source/destination color keys work.

- Option A (recommended for parity): implement palette and color-key logic in
  HLSL (SM 2.0) and compile with `D3DXCreateEffect` or `ID3DXEffect`. This
  mirrors the ARB shader object path.
- Option B (simpler, fewer deps): keep fixed-function plus a CPU-side
  fallback for palettized blits. Slower but avoids D3DX.
- Shader inputs must match the GL shader contract: `SrcFlags`, `DestFlags`,
  `SrcColorKey`, `DestColorKey`, samplers for source/destination/palettes,
  and the debug border uniform.
- Palettes: upload `PALETTEENTRY` arrays into 256x1 textures (`D3DFMT_A8R8G8B8`)
  on `SetEntries`, exactly like `CDirectDrawPalette`.
- Destination color key requires binding the destination texture on a second
  sampler; guard against the feedback loop when no destination key is active.

Exit criterion: `BlitPalettizedColors`, `BlitColorKey` smoke tests pass.

## Phase 6 - Presentation

Goal: `renderFrame` presents the primary surface.

- Palettized primary: draw through the palette shader (Phase 5) to the back
  buffer.
- Color primary: `StretchRect` from the primary render target to the back
  buffer (flipping Y), or a textured quad.
- Call `Present` with the window handle.
- Keep the 100 FPS cap and the locked-primary skip.

Exit criterion: a game shows its menu; visual regression test passes under
D3D9 (compare against the OpenGL reference within tolerance, or capture a
new D3D9 reference).

## Phase 7 - Palettes and clippers

- `CDirectDrawPalette`: already backend-independent for the CPU copy; only
  the GL texture upload (`SetEntries`) needs a D3D9 counterpart. Gate it
  behind `#if DDRAW_DIRECT3D`.
- `CDirectDrawClipper`: fully backend-independent; no changes needed.
- `CreatePalette` calls `initializeWindow()` first (as in GL) so the device
  exists.

Exit criterion: `PaletteSurfaceAttachment`, `SharedPaletteSurfaces`,
`PaletteClipperControlLifecycle` smoke tests pass.

## Phase 8 - Input, cursor, window

- Input forwarding and cursor handling are backend-independent already.
- The D3D9 present path must not steal focus or change the cursor; keep the
  overlay click-through behavior.
- Fullscreen mode: `D3DPRESENT_PARAMETERS` with `Windowed = FALSE`,
  matching the GL fullscreen display-mode change. Restore on
  `SetCooperativeLevel`/`SetDisplayMode`.

Exit criterion: `InputForwardingAndCursor` smoke test passes; a game runs
windowed and fullscreen.

## Phase 9 - Tests and CI

- Make the smoke test backend-aware: build two variants (OpenGL and D3D9) or
  add a runtime flag. The existing tests are GPU-agnostic except where they
  assert GL-specific behavior; audit each.
- Visual regression: capture a D3D9 reference menu bitmap and compare.
- CI: GitHub runners have no D3D9 hardware. Options:
  - Use the WARP software rasterizer (`D3DADAPTER_DEFAULT` with
    `D3DDEVTYPE_REF` or `D3DDEVTYPE_NULLREF`) for a headless D3D9 build.
  - Or build the D3D9 backend in CI but skip execution (compile-only).
  - Document that D3D9 runtime tests require a GPU or WARP.

## Gaps and risks

1. **No shader compiler dependency.** D3DX9 is deprecated and not in modern
   SDKs. Prefer SM 2.0 HLSL compiled offline with `fxc`, or fixed-function
   plus CPU palette fallback.
2. **Device loss.** Games alt-tab; `Reset` requires recreating default-pool
   resources. All textures in `D3DPOOL_DEFAULT` must be recreated on reset.
3. **Format fidelity.** DirectDraw 565/5551 and palettized formats must map
   exactly to D3D9 formats (`D3DFMT_R5G6B5`, `D3DFMT_A1R5G5B5`,
   `D3DFMT_A8R8G8B8`, `D3DFMT_P8` + palette). `D3DFMT_P8` support varies by
   driver; fall back to `A8R8G8B8` with CPU palette expansion if needed.
4. **Performance.** `UpdateTexture`/`LockRect` on every blit may be slower
   than GL's `glTexSubImage2D`. Profile with a real game.
5. **Debug tooling.** PIX/RenderDoc for D3D9 is legacy; RenderDoc supports
   D3D9 via the "D3D9 on 12" layer on Windows 10+. Plan for that.
6. **Scope creep.** Keep `DDRAW_SOFTWARE` untouched; do not start it until
   D3D9 reaches parity.

## Suggested order of work

1. Phase 0 (build wiring) - 1 day.
2. Phase 1 (device + present) - 2-3 days.
3. Phase 2 (surface storage) - 2-3 days.
4. Phase 3 (sync) - 2 days.
5. Phase 4 (blit) - 3-4 days.
6. Phase 5 (shaders/keys) - 3-4 days.
7. Phase 6 (presentation) - 1-2 days.
8. Phase 7 (palettes/clippers) - 1 day.
9. Phase 8 (window/fullscreen) - 1-2 days.
10. Phase 9 (tests/CI) - 2-3 days.

Total estimate: 3-4 weeks for one developer, assuming the OpenGL path is the
specification and no new features are added.