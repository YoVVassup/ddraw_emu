# Changelog

All notable changes to DxEmu DirectDraw Emulation Layer will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.0.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [Unreleased]

### Added
- Initial GitHub release preparation
- Comprehensive AI development guide (`.github/copilot-instructions.md`)
- Project documentation (README.md, CHANGELOG.md, LICENSE)
- Git configuration (.gitignore)

### Known Issues
- Direct3D 9 backend incomplete; OpenGL is the only mature rendering path
- Overlay and page flipping edge cases not fully implemented
- DirectInput stub limited to basic keyboard/mouse passthrough
- Fullscreen mode restoration issues on some games
- See `TODO.txt` for comprehensive per-game compatibility notes

## Historical Notes

This project represents accumulated work on DirectDraw emulation with the following characteristics:

### Architecture Stability
- **Stable**: COM interface wrapping pattern (iddraw1-7, surface abstractions)
- **Stable**: OpenGL rendering backend core functionality
- **In Progress**: Direct3D 9 alternative backend
- **Mature**: Surface blitting and color space conversion

### Game Compatibility
Tested against 20+ legacy titles including:
- RPGs: Arcanum, Icewind Dale, Diablo, Planescape Torment
- Strategy: Command & Conquer, Age of Empires, State of War
- Action: Wing Commander, Worms series
- Simulation: Theme Hospital, Submarine Titans

Each title has known working features and known issues documented in `TODO.txt`.

### Performance Characteristics
- OpenGL path: Hardware-accelerated, 60+ FPS on modern hardware
- Software path: CPU fallback, 10-30 FPS (not recommended)
- Memory overhead: Minimal; dynamic surface allocation
- CPU optimization: SSE2-enabled pixel operations

## Development History

### Key Milestones
- **Architecture**: Modular rendering backend design allowing OpenGL/D3D9 interchange
- **Compatibility**: Multi-version DirectDraw interface support (v1-7)
- **Debugging**: Comprehensive logging system with surface snapshots for visual inspection
- **Testing Framework**: Per-game compatibility tracking and workaround system

### Known Technical Debt
1. **D3D9 Backend**: Started but incomplete; requires `IDirect3DDevice9` initialization
2. **Overlay Support**: Stub implementations; full implementation needed
3. **Thread Safety**: Limited synchronization in surface operations
4. **Memory Management**: Manual ref-counting (could benefit from smart pointers)

## Future Roadmap

### Short Term
- Reference-driven roadmap (priority order):
  - [x] Validate `Blt`/`BltFast` arguments and propagate render errors, including `DDERR_INVALIDRECT`, `DDERR_INVALIDPARAMS`, and `DDERR_NOCOLORKEY`.
  - [x] Implement non-proxy `DirectDrawEnumerateA/W` and `DirectDrawEnumerateExA/W` with the primary display driver callback.
  - [x] Match real `ddraw.dll` export ordinals and add the missing exports listed in `Agents.md`.
  - [ ] Fix GL same-texture blits: overlapping self-blits and destination color-key blits must use a temporary copy.
  - [ ] Harden `DDRAW_PROXY`: unwrap nested surface pointers in `DDBLTFX`/`DDOVERLAYFX`, avoid changing caller `BltBatch` data, and add a proxy smoke test.
- Verify functionality with additional legacy games
- Complete D3D9 backend implementation
- Improve fullscreen/windowed mode transitions
- Add more comprehensive error handling

### Medium Term
- Performance profiling and optimization
- Extended overlay support
- Better thread synchronization
- Vulkan backend exploration

### Long Term
- Modernize memory management
- C++11/14 language features adoption
- Cross-platform DirectDraw emulation (Wine integration)
- Web assembly / browser-based DirectDraw emulation

## Notes for Developers

### Code Style
- COM interfaces follow Windows conventions (STDCALL, Hungarian notation in legacy code)
- Centralized logging via `DDrawDebugLog()` macros
- Conditional compilation for rendering backends via `DDRAW_OPENGL`, `DDRAW_DIRECT3D`

### Testing
- Test against games in `TODO.txt` list
- Enable debug output for rendering issues: `DXEMU_DEBUG_TO_FILE=1`
- Surface snapshots help diagnose visual artifacts
- Check `./DxEmu/Logs/` for API call traces

### Key Files
- `ddraw/ddraw_main.cpp`: DLL entry point and initialization
- `ddraw/iddraw7.cpp`: Main DirectDraw 7 interface implementation
- `ddraw/gl_render_context.cpp`: OpenGL context management
- `ddraw/ddraw_surface_blit.cpp`: Pixel blitting and format conversion

---

**Project Started**: 2012
**Last Updated**: January 2026
**Maintainer**: Gabriel Max (dev.zetta@gmail.com)
