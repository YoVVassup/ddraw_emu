# DxEmu Architecture

This document describes how DxEmu (`ddraw.dll`) turns DirectDraw calls from a
32-bit game into OpenGL rendering. It is for contributors who need to change
the rendering code, add a DirectDraw method, or debug a game. The README covers
building, configuration and running the tests.

## Big picture

```
Game .exe (32-bit)
   |  DirectDraw COM calls (ddraw.dll exports)
   v
COM wrappers (ddraw/)
   CDirectDraw7  CDirectDrawSurface7  CDirectDrawPalette  CDirectDrawClipper
      |                    |
      |                    +--> CPU copy: DIB section memory (lpSurface)
      |                    +--> GPU copy: OpenGL texture + framebuffer object
      |
      v
GLRenderContext (WGL OpenGL context on a render overlay window)
   |
   v
Game window (windowed or full-screen) <-- SwapBuffers
```

The main idea: every DirectDraw surface has two copies of its pixels. The CPU
copy is a Windows DIB section, so `Lock`, `GetDC` and GDI drawing work as the
game expects. The GPU copy is an OpenGL texture, and every surface can also be
a render target through its own framebuffer object (FBO). Blits and fills draw
textures into FBOs with OpenGL. Only the present step draws to the window.

## Repository layout

| Path | Contents |
|---|---|
| `ddraw/` | DirectDraw implementation: interface wrappers, surfaces, palette, clipper, shaders, OpenGL context |
| `dxemu/` | Shared code: base COM class, logging, configuration (`dxemu.ini`), helpers, interface macros |
| `dinput/` | DirectInput pass-through/stub (hooks `DirectInput8Create`, `DirectInputCreateA/W/Ex`) |
| `dshow/` | DirectShow stub |
| `3rdparty/` | Git submodules: DirectDraw 7 headers (`directdraw`), DirectX 8 headers (`directx8`), glad (`glad`); generated glad loader (`glad_generated/`), API hooking (`apihijack.cpp`) |
| `tests/` | In-process smoke test and game visual regression test |
| `build.sh`, `CMakeLists.txt`, `ddraw_emu.vcxproj` | MinGW, CMake and Visual Studio builds |
| `.github/workflows/ci.yml` | CI: Debug and Release build + smoke tests on Windows with Mesa software OpenGL |

## Third-party dependencies

Third-party code is kept in Git submodules in `3rdparty/`:

- `3rdparty/directdraw` points to `Olde-Skuul/directdraw` (branch `main`).
  `ddraw/ddraw_common.hpp` and `tests/smoke_test.cpp` include
  `Include/ddraw.h` from it.
- `3rdparty/directx8` points to `edgeforce/directx8` (branch `msdx8`).
  `dinput/dinput_common.hpp` includes `include/dinput.h` from it. Its `lib/`
  directory is on the Visual Studio library path.
- `3rdparty/glad` points to `dav1dde/glad` (branch `glad2`). This submodule is
  the glad 2 generator, not a ready-to-use loader.

After cloning, initialize the submodules before building (`git clone --recursive`
also does this):

```
git submodule update --init --recursive
```

The generated glad loader is checked in at `3rdparty/glad_generated/`
(`include/glad/gl.h`, `include/glad/wgl.h`, `include/KHR/khrplatform.h`,
`src/gl.c`, `src/wgl.c`). The build compiles these files through the normal
source lists; Python is not needed for a normal build. Regenerate them after
changing the API or extension list (requires Python 3.8+ with Jinja2):

```text
PYTHONPATH=3rdparty/glad python -m glad --quiet \
  --api "gl:compatibility=3.3,wgl:compatibility=1.0" \
  --extensions "GL_ARB_shader_objects,GL_ARB_vertex_shader,GL_ARB_fragment_shader,GL_ARB_vertex_buffer_object,GL_ARB_pixel_buffer_object,GL_ARB_multitexture,GL_EXT_framebuffer_object,GL_EXT_framebuffer_blit,GL_EXT_texture_filter_anisotropic,GL_ATI_meminfo,GL_NVX_gpu_memory_info,WGL_ARB_pixel_format,WGL_ARB_multisample,WGL_ARB_create_context,WGL_ARB_extensions_string,WGL_EXT_swap_control,WGL_AMD_gpu_association" \
  --out-path 3rdparty/glad_generated c --loader
```

`ddraw/ddraw_common.hpp` includes `glad/gl.h` and `glad/wgl.h` from
`3rdparty/glad_generated/include/`. `ddraw/gl_loader.cpp` creates a temporary
WGL context, calls `gladLoaderLoadWGL` and `gladLoaderLoadGL`, checks the
required OpenGL extensions, and destroys the temporary context.

## Startup and global state

`ddraw_emu.def` exports the DirectDraw entry points (`DirectDrawCreate`,
`DirectDrawCreateEx`, `DirectDrawEnumerate*`, `DirectDrawCreateClipper`, ...).
`DllMain` calls `InitInstance` (`ddraw/ddraw_main.cpp`):

1. Reads `dxemu.ini` from the current working directory into `DxEmu::Config`.
2. Stores `DxEmu::ApplicationInfo`: module path, command line, version info,
   standard handles.
3. Optionally restricts the process to one CPU core (`forceSingleCore`).
4. Installs IAT hooks through `3rdparty/apihijack.cpp`:
   - `kernel32!OutputDebugStringA/W` -> captured and copied to the log with a
     `$DebugOutput` prefix.
   - `ole32!CoCreateInstance` -> logs and intercepts DirectDraw/Direct3D/
     DirectInput/DirectShow class creation; other classes are forwarded.
   - `dinput` exports -> forwards to the real `dinput8.dll` / `dinput.dll`.
5. Creates `./DxEmu/Logs/` and `./DxEmu/Shaders/` on demand.

`DirectDrawCreateEx(..., IID_IDirectDraw7, ...)` creates the core
`CDirectDraw7` object. Other interface versions (1, 2, 4) are thin wrappers
that convert between the older and newer struct layouts and forward calls to
the same core object.

## COM layer and object lifetimes

DirectDraw objects are plain C++ classes whose first base subobject is the COM
interface vtable (`DDrawIntefaceInheritance2(...)`). Small per-interface methods
are generated with the macros in `dxemu/dxemu_interface_wrapper.hpp` and
`ddraw/iddraw_base.hpp`. The shared state lives in `CDDrawBaseClass`
(`ddraw/iddraw_base.cpp`), which keeps the reference count and the list of
interface wrappers created for the object.

- **Wrappers**: `IDirectDrawSurface1/2/3/4` and `IDirectDraw1/2/4` objects wrap
  the single core `CDirectDrawSurface7` / `CDirectDraw7` instance. They exist
  only to match the older method sets and parameter types.
- **Attachments**: `SetPalette`, `SetClipper`, `AddAttachedSurface` and the
  backbuffer chain increase the reference count of the attached object. An
  application can release a palette or clipper before its surface; the object
  is deleted only when the last owner releases it. `GetPalette` and
  `GetClipper` hand out extra references.
- **Destruction**: `CDirectDraw7::~CDirectDraw7` deletes all remaining surfaces
  and render contexts. Surfaces tell the DirectDraw object when they are
  destroyed, so the surface list and `m_primarySurface` stay valid.

Every stub method follows the same shape: log the call
(`DDrawMethodProlog` / `DDrawDebugLog`), validate parameters, return a DirectDraw
error code (`DDERR_INVALIDPARAMS`, `DDERR_INVALIDPIXELFORMAT`, ...), and release
resources on every error path.

## DirectDraw object, window and render device

`CDirectDraw7` (`ddraw/iddraw7.cpp/.hpp`) owns:

- `m_window`: the game window (`hWnd`, subclassed window procedure), a
  separate transparent overlay window (`hRenderWnd`, class
  `DxEmuRenderOverlay`, style `CS_OWNDC`) placed over the game's client area
  with its own `HDC` (`hDC`) used for the OpenGL context, and the backbuffer
  geometry (`m_window.backbuffer`).
- `m_display`: display pixel formats, display mode list.
- `m_primarySurface` and the surface list (`m_surfaceList`).
- `m_renderDeviceList`: render devices. Each entry holds a `GLRenderContext`
  plus a critical section, an owner thread id and a lock counter. Currently
  there is one device; `RenderDevice::PrimaryDeviceIndex = 1` is a 1-based
  index.

`SetCooperativeLevel` prepares the game window (subclassing, styles, overlay)
and `SetDisplayMode` changes and resizes it, respecting `dxemu.ini` overrides
(`forceWindowed`, `forceFullscreen`, `forceGeometry`, ...). The
windowed/full-screen differences that matter for rendering are:

- In windowed mode the game draws into the full backbuffer, and the primary
  surface coordinates are shifted by `m_window.backbuffer.iAdjX/Y`; the blit
  path removes this offset before clipping.
- Full-screen mode changes the display mode and uses the whole window client
  area.

`initializeWindow()` runs the first time a surface or palette needs it, so
`CreatePalette` and `CreateSurface` can be called in any order. It creates the
render overlay (`initializeRenderOverlay`), positions it over the game's
client area (`updateRenderOverlay`), and creates the OpenGL context
(`initializeRenderingDevice` -> `GLRenderContext::create`). `updateViewport()`
sets the viewport and the projection matrix of every render context to the
backbuffer size.

### OpenGL context

`ddraw/gl_render_context.cpp` creates a WGL context on the render overlay
window with a 24-bit color buffer, 8-bit alpha and a 16-bit depth buffer. It
tries `wglChoosePixelFormatARB` / `wglCreateContextAttribsARB` when available
and falls back to the legacy `ChoosePixelFormat` / `wglCreateContext`. OpenGL
entry points and WGL extensions are loaded at runtime by glad
(`3rdparty/glad_generated/`). `ddraw/gl_loader.cpp` creates a temporary WGL
context, calls `gladLoaderLoadWGL` and `gladLoaderLoadGL`, checks the required
extensions, and destroys the temporary context.

The overlay window is a layered popup
(`WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW | WS_EX_LAYERED | WS_EX_TRANSPARENT`)
owned by the game window. `updateRenderOverlay` keeps it over the game's
client area (`HWND_TOP` in windowed mode, `HWND_TOPMOST` in full-screen). The
game window never draws OpenGL directly. The overlay window has the only GL
context, and presentation draws into its default framebuffer.

### Input and cursor

The overlay is click-through (`WS_EX_TRANSPARENT`) and never activates
(`WS_EX_NOACTIVATE`), so mouse, keyboard and cursor messages go to the game
window. `windowProcedure` forwards input and focus messages (`WM_MOUSEMOVE`,
`WM_*BUTTON*`, `WM_MOUSEWHEEL`, `WM_KEY*`, `WM_CHAR`, `WM_SYS*`, `WM_INPUT`,
`WM_SETFOCUS`, `WM_KILLFOCUS`, `WM_ACTIVATE`, `WM_SETCURSOR`) to the game's
original window procedure. It only mirrors the mouse position from
`WM_MOUSEMOVE` into `m_window.cursor`; `WM_MOVE`, `WM_MOVING`, `WM_ERASEBKGND`
and similar messages are swallowed.

The Windows cursor is drawn by the system above the overlay; `renderFrame` does
not draw a software cursor. The game controls the cursor through
`WM_SETCURSOR` and `SetCursor`. When the game's window class has no cursor, the
emulator gives the class the module arrow cursor (`IDC_CURSOR1`, `arrow.cur`)
at window setup; a class cursor set by the game is left unchanged.

### Render device locking

OpenGL calls are only valid while the context is current on the calling thread.
All code that touches OpenGL must bracket it with:

```cpp
m_directDraw->acquireRenderDevice();   // binds context, recursive per thread
...
m_directDraw->releaseRenderDevice();   // unbinds when the last lock is released
```

`acquireRenderDevice` checks whether the current thread already owns the device
and increments the counter; otherwise it locks the device and makes the context
current. `releaseRenderDevice` unbinds only when the counter drops to zero. This
keeps the `wglMakeCurrent` switches low for multi-threaded games. Code that
already holds the device (for example `renderFrame`) calls `renderToFramebuffer`
directly, which expects the device to be held.

## Surfaces: CPU and GPU copies

Every `CDirectDrawSurface7` (`ddraw/iddraw_surface7.cpp/.hpp`) is created by
`initializeInternal`:

1. **Normalize the description**: fill missing width/height/pitch/pixel format
   from the primary surface or the display format, add matching caps
   (`DDSCAPS_VIDEOMEMORY`, `DDSCAPS_VISIBLE`, `DDSCAPS_FRONTBUFFER` for the
   primary, ...), and compute the pitch with 4-byte scanline alignment
   (`DirectDraw::ScanlineAlignment`).
2. **CPU memory**: `CreateDIBSection` creates a top-down DIB section
   (`biHeight` negative); its pointer becomes `m_ddSurfaceDesc2.lpSurface`.
   `Lock` and `GetDC` expose this memory to the game.
3. **GPU texture**: `glTexImage2D` allocates a texture with the same width and
   height as the surface. The format depends on the surface pixel format:

| Surface bpp | Internal format | Upload / download format | Type |
|---|---|---|---|
| 8 | `GL_ALPHA8` | `GL_ALPHA` | `GL_UNSIGNED_BYTE` |
| 16, masks `F800`/`07E0`/`001F` (565) | `GL_RGB8` | `GL_RGB` | `GL_UNSIGNED_SHORT_5_6_5` |
| 16, other masks | `GL_RGB5_A1` | `GL_BGRA` | `GL_UNSIGNED_SHORT_1_5_5_5_REV` |
| 24 | `GL_RGB8` | `GL_BGR` | `GL_UNSIGNED_BYTE` |
| 32 | `GL_RGBA8` | `GL_BGRA` | `GL_UNSIGNED_BYTE` |

An 8-bit surface stores its palette index in the alpha channel of the texture.
That is why palettized shaders read the index from `srcColor.a`.

Texture filtering and wrap mode come from `dxemu.ini` (`minFilter`, `magFilter`,
`maxAnisotropy`); the default is `GL_NEAREST` with `GL_CLAMP_TO_EDGE`.

4. **Framebuffer object**: created lazily by `validateFramebuffer()` /
   `createFramebuffer()`. The surface texture is attached to
   `GL_COLOR_ATTACHMENT0_EXT`, and a depth renderbuffer of the
   `RenderDevice::DepthSize` (16 bits) is attached as depth. Rendering into a
   surface means binding its FBO and drawing a textured quad; the result lands
   directly in the surface texture.

The `Framebuffer` struct holds the DIB handles, the texture id and format
triple, the FBO and renderbuffer ids, and two flags:

- `bRefreshSystemMemory`: the GPU texture is newer than the DIB, read it back
  before the CPU reads or writes it.
- `bRefreshVideoMemory`: the DIB is newer than the texture, upload it before
  the GPU samples it.

### Primary surface, backbuffers and the flipping chain

A surface created with `DDSD_BACKBUFFERCOUNT` and `dwBackBufferCount > 0` owns
a singly linked chain through `m_backbuffer` (`getBackbufferCount` reads that
flag and count). Each backbuffer is itself a
`CDirectDrawSurface7` with its own DIB, texture and FBO. `m_flippingChain`
points to the surface that currently receives drawing: initially the primary
itself. `getCurrentFramebuffer()` resolves through `m_flippingChain`, so a blit
to the primary surface while a backbuffer is current renders into that
backbuffer's FBO.

`Flip` (when the surface has `DDSCAPS_FLIP`) advances `m_flippingChain` to the
next backbuffer, wraps back to the primary when the chain ends, swaps the
`lpSurface` pointers of the primary and its first backbuffer, and calls
`m_directDraw->renderFrame()` to present. Surfaces without `DDSCAPS_FLIP`
present after every `Unlock`, `Blt` or `BltFast` through `renderFrameIfPrimary()`.

## CPU <-> GPU synchronization

The two copies are kept in sync lazily; neither `Lock`/`Unlock` nor the blit
path copies the whole surface more than needed.

- `validateSystemMemory()`: if `bRefreshSystemMemory` is set, calls
  `glGetTexImage` to copy the texture back into the DIB.
- `validateVideoMemory()`: if `bRefreshVideoMemory` is set, calls
  `updateSurfaceRegion(NULL, NULL)`, which uploads the DIB with
  `glTexSubImage2D` (or the whole texture when the pointer changed), bumps the
  uniqueness value and clears the flag.

`Lock` (`lockSurfaceRegion`) works on the DIB memory:

- Without `DDLOCK_WRITEONLY`, `validateSystemMemory()` reads the GPU result back
  first, so the game sees pixels from previous blits.
- The returned pointer is the DIB pointer plus the locked rectangle offset and
  row pitch. `DDLOCK_READONLY` and `DDLOCK_WRITEONLY` skip the unnecessary copy.
- `Unlock` (`unlockSurfaceRegion`): for a read-only lock it does nothing. For a
  writing lock it sets `bRefreshVideoMemory = True`; the upload happens on the
  next GPU use (`DDRAW_FAST_LOCK = 1`). It also bumps the uniqueness value.

`GetDC` calls `validateSystemMemory()` and returns the framebuffer's DIB
`HDC`; GDI then draws into the DIB. `ReleaseDC` calls `GdiFlush()` and uploads
the whole surface with `updateSurfaceRegion(NULL, NULL)`.

`DDRAW_GL_USE_PIXEL_BUFFER` (currently `0`) would move these transfers through
PBOs; the code paths exist but the direct `glTexSubImage2D` / `glGetTexImage`
path is the supported one.

Debug builds can dump surface pixels around these steps (`surfaceSnapshots`
in `dxemu.ini`, see `saveToFile`).

## Blit pipeline (`renderSurface`)

All pixel transfers and fills go through
`CDirectDrawSurface7::renderSurface`:

- `Blt`: uses the given rectangles and flags. It always returns `DD_OK` after
  rendering; the `HRESULT` returned by `renderSurface` is not forwarded.
- `BltFast`: only works when the destination has no clipper (otherwise it
  returns `DDERR_UNSUPPORTED`). It builds the destination rectangle from `x/y`
  and the source size, converts the flags to `DDBLT_*` flags and calls
  `renderSurface`.
- `ColorFill`: called with `DDBLT_COLORFILL` and `DDBLTFX::dwFillColor`.
- Presentation of a palettized primary: called with `DDBLT_FRONTBUFFER`.

Processing order inside `renderSurface`:

### 1. Destination, source and color keys

The destination is `this` (`getCurrentFramebuffer()` through the flipping
chain). `validateFramebuffer()` and `validateVideoMemory()` make sure the FBO
and texture are current. The source surface (if any) is validated the same
way. Source and destination palettes are looked up for palettized surfaces.

Color keys are resolved from `DDBLT_KEYSRC` / `DDBLT_KEYDEST` or the override
keys in `DDBLTFX`. If a requested key is missing, `renderSurface` logs an
error and continues without it.

### 2. Rectangles and clipping

- The source rectangle defaults to the whole source surface. Source texture
  coordinates are computed from it (`s1/t1/s2/t2`).
- The destination rectangle defaults to the whole destination. In windowed
  mode on the primary surface it is shifted by `-iAdjX/-iAdjY`.
- The clip rectangle list comes from the attached clipper's `GetClipList`, or
  is a single rectangle covering the destination bounds. Each rectangle is
  shifted for windowed primary rendering, then intersected with the
  destination rectangle and the surface bounds. Only the remaining rectangles
  are drawn. If the list becomes empty, nothing is rendered.

### 3. Render state

`glPushAttrib` saves color/pixel/enable state. For an offscreen target the
surface FBO is bound, the viewport is set to the surface size and a separate
orthographic projection `glOrtho(0, width, 0, height, -1, 1)` is pushed; the
projection set by `updateViewport()` belongs to the window and is only correct
for front-buffer rendering. `GL_SCISSOR_TEST` is enabled and each clip
rectangle is drawn with its own `glScissor`.

`DDBLT_COLORFILL` converts `dwFillColor` into a clear color (`unpackColor`, or
an alpha value for a palettized destination) and calls `glClear` once per clip
rectangle.

### 4. Textured blit: fixed pipeline or shader

The textured quad always uses the source surface texture.

- **No special flags**: the hardware fixed-function pipeline draws the
  textured quad. This is the fast path for plain same-format blits.
- **Shader path**: used when `sourceShaderFlags | targetShaderFlags` is
  non-zero, which happens when the source or destination is palettized, or
  when a source/destination color key is active.

Shader flags (defined in `iddraw_surface7.hpp`):

| Flag | Value | Meaning |
|---|---|---|
| `FlagIndexMode` | 1 | Surface is palettized (texture holds palette indices) |
| `FlagColorMode` | 2 | Reserved color mode marker |
| `FlagSrcKey` | 4 | Source color key active |
| `FlagDestKey` | 8 | Destination color key active |

The shader program (`surface_blit_shader.vert/.frag`, described below) gets:

- `SrcFlags`, `DestFlags`.
- Texture samplers and units: source texture on unit 0, destination texture on
  unit 1, source palette on unit 2, destination palette on unit 3. The
  destination texture is bound only when `FlagDestKey` is set; otherwise
  `DestTexture` is left unbound to avoid sampling the texture that is also the
  current render target (a feedback loop).
- `SrcColorKey`, `DestColorKey`: for color surfaces the key value is unpacked
  to normalized RGBA channels (`unpackColor`, exact bit range of the surface
  format). For palettized surfaces the index is passed in the alpha channel as
  `index / 255`.

Vertex layout: position and source texture coordinates (`gl_MultiTexCoord0`)
come from the destination rectangle and source coordinates. Destination
texture coordinates (`gl_MultiTexCoord1`) come from the destination rectangle
divided by the target surface size, so the fragment shader can read the
destination pixels for a destination color key. Both arrays are submitted with
`glTexCoordPointer` on client texture units 0 and 1.

The vertex shader passes `SrcTexCoord0` and `DestTexCoord0` to the fragment
shader. The fragment shader:

1. Samples `SrcTexture` and `DestTexture`.
2. Discards the pixel when the source or destination color matches the
   corresponding key. Palettized keys compare the alpha channel (index), color
   keys compare R, G and B. The comparison uses a tolerance of `0.5 / 255` so
   8-bit quantization does not break exact matches.
3. Optional debug border (`[directDraw] surfaceBorder` in debug builds): draws
   magenta outside the `SrcBorder` rectangle.
4. Outputs the color:
   - Palettized source and non-palettized destination: looks up `SrcPalette`
     at `((srcColor.a * 255 + 0.5) / 256, 0.5)` and outputs its RGB.
   - Palettized source and palettized destination: copies `srcColor` (the
     index stays in alpha) so the destination gets the source index.
   - Color source: copies `srcColor`.

The palette texture is 256x1 (or smaller when the palette has fewer colors),
`GL_NEAREST`, with the palette entries uploaded as `GL_RGBA`. The offset by
half a texel selects the centre of the indexed texel.

### 5. Draw and cleanup

For each clip rectangle the quad is drawn with `glDrawArrays(GL_QUADS, ...)`.
Then textures and the program are unbound, the projection is restored, the FBO
is unbound and the render device is released. For a non-front destination, the
destination framebuffer's texture is now newer than its DIB, so
`bRefreshSystemMemory` is set and the uniqueness value is incremented. If the
surface is a primary surface without a flipping chain, `renderFrameIfPrimary()`
presents the result immediately.

## Presentation (`renderFrame`)

`CDirectDraw7::renderFrame()` (`ddraw/iddraw7.cpp`) is called from `Flip` and
from `renderFrameIfPrimary`. It caps the frame rate at 100 FPS
(`setFrameRateLimit(100)` in the constructor skips frames that arrive too
soon), counts frames per second and skips the frame if the primary surface is
locked. Otherwise it:

1. Acquires the render device once for the whole frame.
2. Calls `primarySurface->renderToFramebuffer(0)`, where framebuffer 0 is the
   window's default framebuffer.
   - **Palettized primary**: `renderSurface(NULL, NULL, NULL, DDBLT_FRONTBUFFER)`
     draws the front-buffer texture to the window through the palette shader.
   - **Color primary**: `glBlitFramebufferEXT` copies the surface FBO to the
     window framebuffer, clearing the window and flipping Y so the image is
     upright. The content stretches to the window backbuffer size.
3. Calls `swapBuffers()`.
4. Releases the render device.

`DDRAW_USE_RENDER_THREAD` (currently `0`) would run `renderFrame()` in a
separate thread; the normal path is driven by game API calls.

## Palettes and clippers

`CDirectDrawPalette` (`ddraw/iddraw_palette.cpp`) keeps a copy of the
`PALETTEENTRY` array and one OpenGL palette texture per palette (256x1,
`GL_NEAREST`, `GL_RGB8` or `GL_RGBA8` with `DDPCAPS_ALPHA`). `SetEntries`
updates the texture with `glTexSubImage2D`. Creating a palette calls
`initializeWindow()` first, because `CreatePalette` may run before any surface
exists and therefore before any OpenGL context exists.

A surface uses its attached palette only by reference: `SetPalette` stores
`m_palette`, and blits bind `m_palette->m_glTextureId` on texture unit 2 or 3.
Without a palette, a palettized source is sampled as an incomplete texture and
the result is black.

`CDirectDrawClipper` (`ddraw/iddraw_clipper.cpp`) stores a Windows region clip
list (`SetClipList` copies the `RGNDATA` block from the game). `GetClipList`
returns the stored rectangles. If no clip list was set and a window was set
with `SetHWnd`, it builds the region from the window's client area (in screen
coordinates) minus visible child windows. `SetHWnd` drops a previously set
clip list. A clipper with neither returns an empty list; the blit then falls
back to its default destination rectangle. Blits read the clip list and turn
it into scissor rectangles.

## Shaders

The blit shader source lives in `ddraw_emu.rc` as RCDATA resources
(`IDR_SURFACE_BLIT_SHADER_VERT`, `IDR_SURFACE_BLIT_SHADER_FRAG`), stored as
16-bit word arrays that decode to plain GLSL 1.20 text. `ShaderInfo::initialize`
loads the resource, writes a human-readable copy to
`./DxEmu/Shaders/surface_blit_shader.vert` and `.frag`, and compiles the
resource text with the ARB shader object API (`glCreateShaderObjectARB`,
`glCompileShaderARB`, `glLinkProgramARB`, ...). The exported files are for
inspection only; the resource is the source of truth, so a shader change needs
a rebuild. The debug border uniform comes from `dxemu.ini`.

The shader is used only for blits that need palette lookup or color keys;
compile or link errors are logged with `DDrawErrorLog` and the program stays
invalid, so the blit logs "Unable to bind surface blit shader!". Plain blits do
not use a shader at all.

`ShaderBank` (`ddraw/ddraw_shader.cpp`) is a process-wide singleton that owns the
compiled programs for `ShaderBank::SurfaceBlitShader`. Compiled program names
belong to one OpenGL context, and every `CDirectDraw7` instance creates its own
context, which is destroyed when the instance is released. `getEntry()` reloads
the shaders in the current context when:

- the current `HGLRC` differs from the cached one, or
- `GLRenderContext::getContextGeneration()` changed.

The second check is required because Windows may reuse an `HGLRC` handle value
after `wglDeleteContext`, so the handle alone cannot tell a new context from an
old one that is gone. `GLRenderContext` increments the generation on every
successful context create and destroy.

## Diagnostics

- **Logging**: `DxEmu::debugLog` writes every line to `OutputDebugStringA` and
  to `./DxEmu/Logs/ddraw.log` (recreated per process). Verbose API traces
  (`DDrawDebugLog`, `DDrawDebugLogObject`, `DDrawDebugLogFlags`) exist only in
  debug builds. `DDrawErrorLog` works in both builds; `DDrawGLCheckError` checks
  `glGetError()` after a GL call only when `DXEMU_DEBUG` is defined (in Release
  it compiles to nothing).
- **Config** (`dxemu.ini`): window forcing, texture filtering, single core,
  debug surface snapshots and the debug shader border. See README for all keys.
- **Surface snapshots** (debug build): `surfaceSnapshots` bitmask saves BMP
  images of surfaces before/after blits and on updates into
  `./DxEmu/SurfaceSnapshots/`.
- **Shader files**: the exported `.vert`/`.frag` files show exactly what was
  compiled.

## Tests and CI

- **Smoke test** (`tests/smoke_test.cpp`, built by `build.sh` and CMake): runs
  as a 32-bit process, loads the built `ddraw.dll` with `LoadLibrary`, checks
  the exports and drives the COM interfaces with real windows and a real
  OpenGL context. It switches to a temporary working directory so logs do not
  land in the source tree. Tests cover interface lifetimes and refcounts,
  concurrency, surface creation validation, Lock/Unlock, blits (palettized,
  format conversion, source and destination color keys, RECT and clipper
  clipping), Flip, repeated DirectDraw create/destroy cycles, overlay
  click-through, input message forwarding and cursor defaults.
- **Visual regression** (`tests/run_visual_regression.sh`): installs the built
  DLL into a Command & Conquer: Yuri's Revenge installation, opens the menu,
  captures the client area and compares it with `tests/reference_menu.bmp`. It
  prints `SKIP:` and exits 0 when the game directory or the original DLL is not
  available, so it is safe in CI. See README for `RA2_GAME_DIR`.
- **CI** (`.github/workflows/ci.yml`): matrix of `debug` and `release` on
  `windows-latest`. It installs MSYS2 MinGW-w64 i686 (`MINGW32`), downloads
  Mesa3D software OpenGL (`llvmpipe`) into `Build/mingw-<Config>` next to the
  smoke test executable, and runs `./build.sh <config>`. GitHub runners have no
  GPU; Mesa provides OpenGL 2.0+ for the shader and FBO paths. If the test
  executable's directory contains `opengl32.dll`, Windows loads that before the
  system OpenGL 1.1 library.

## Conventions and pitfalls

- **`assert` is removed in Release** (`NDEBUG`). Never put a call with side
  effects inside `assert(...)`: `assert(program->bind())` skipped the bind in
  Release builds once. Call the function, then check the result and log a real
  error with `DDrawErrorLog` if it fails.
- **OpenGL objects belong to the context that created them.** Releasing a
  texture, FBO, palette texture or shader program needs the owning DirectDraw
  context to be current. This is why `CDirectDrawSurface7::~CDirectDrawSurface7`
  binds the render device before deleting GL objects and why `ShaderBank`
  watches the context.
- **All GL calls need `acquireRenderDevice()`**. Functions that document that
  the caller holds the device (for example `renderToFramebuffer`) must not
  acquire it again.
- **Two coordinate systems**: blits draw with an explicit orthographic
  projection for the destination surface size; the window projection from
  `updateViewport` is only for front-buffer rendering. Windowed primary
  destination rectangles and clip rectangles need the `iAdjX/iAdjY` offset;
  full-screen does not.
- **Pixel memory is a DIB section**, so pitch is 4-byte aligned, rows are
  top-down, and 8-bit surfaces store palette indices, not colors. GL texture
  formats must match the DirectDraw masks (565 vs 5551, BGRA order for 32-bit,
  BGR for 24-bit).
- **A palette index is carried in the alpha channel** of an 8-bit surface
  texture, and in the alpha component of normalized color-key and fill-color
  uniforms for palettized surfaces. Destination color keys need the
  destination texture coordinates (texture unit 1) and a bound destination
  texture; do not bind the destination texture when no destination key is
  active.
- **Matrix stack and GL state**: `renderSurface` saves state with
  `glPushAttrib` and pushes/pops the projection matrix; keep that balanced on
  every return path.
- **Attachment lifetimes**: increase/decrease references when storing or
  clearing `m_palette`, `m_clipper` and backbuffer pointers; tests check
  release order combinations.
- **Adding a DirectDraw method**: declare it in `iddraw*.hpp`, implement it in
  `iddraw*.cpp` following the existing prolog/log/validation pattern, and cover
  the old interface versions if the method exists there. Add a smoke test for
  new behavior; keep error returns and allocations in the right order (validate
  before allocating).
