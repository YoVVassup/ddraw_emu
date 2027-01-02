cmake_minimum_required(VERSION 3.20)

# ddraw.dll is 32-bit. With the Visual Studio generator, select Win32 unless
# the user already passed a platform with -A.
if(CMAKE_GENERATOR MATCHES "^Visual Studio" AND NOT CMAKE_GENERATOR_PLATFORM)
    set(CMAKE_GENERATOR_PLATFORM Win32 CACHE STRING "Target platform" FORCE)
endif()

project(ddraw_emu LANGUAGES C CXX RC)

# Backend selector. OFF = OpenGL (default), ON = Direct3D 9.
option(DDRAW_DIRECT3D "Build the Direct3D 9 backend instead of OpenGL" OFF)

# Proxy mode wraps the system ddraw.dll instead of emulating it.
option(DDRAW_PROXY "Build the DirectDraw proxy wrapper" OFF)

# Sanitizer build (AddressSanitizer). Supported on MSVC only; MinGW toolchains
# in this project have no sanitizer runtime.
option(DDRAW_SANITIZERS "Enable AddressSanitizer" OFF)

if(MINGW AND DDRAW_SANITIZERS)
    message(WARNING "MinGW toolchain has no sanitizer runtime; disabling DDRAW_SANITIZERS")
    set(DDRAW_SANITIZERS OFF CACHE BOOL "" FORCE)
endif()

if(NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
    message(FATAL_ERROR
        "ddraw.dll must be 32-bit. Use a 32-bit (i686) MinGW toolchain, "
        "or pass -A Win32 for Visual Studio, or select an x86 MSVC toolchain in CLion.")
endif()

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS ON)

# Static MSVC runtime: ddraw.dll is copied into game folders without a runtime installer.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

set(DDRAW_SOURCES
    3rdparty/apihijack.cpp
    dxemu/dxemu_base_class.cpp
    dxemu/dxemu_common.cpp
    ddraw/ddraw_common.cpp
    ddraw/ddraw_main.cpp
    ddraw/ddraw_shader.cpp
    ddraw/ddraw_surface_blit.cpp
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
    ddraw_emu.def
    ddraw_emu.rc
)

if(NOT DDRAW_DIRECT3D)
    list(APPEND DDRAW_SOURCES
        3rdparty/glad_generated/src/gl.c
        3rdparty/glad_generated/src/wgl.c
        ddraw/gl_loader.cpp
        ddraw/gl_program.cpp
        ddraw/gl_render_context.cpp
        ddraw/gl_shader.cpp
    )
endif()

add_library(ddraw_emu SHARED ${DDRAW_SOURCES})

if(MINGW)
    set_target_properties(ddraw_emu PROPERTIES
        OUTPUT_NAME "ddraw"
        PREFIX ""
        # Keep MinGW outputs separate from MSVC outputs so alternating builds
        # cannot run tests against a DLL from the other toolchain.
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/bin/mingw/$<CONFIG>"
    )
else()
    set_target_properties(ddraw_emu PROPERTIES
        OUTPUT_NAME "ddraw"
        PREFIX ""
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/bin/$<CONFIG>"
        RUNTIME_OUTPUT_DIRECTORY_DEBUG "${CMAKE_SOURCE_DIR}/bin/Debug"
        RUNTIME_OUTPUT_DIRECTORY_RELEASE "${CMAKE_SOURCE_DIR}/bin/Release"
        RUNTIME_OUTPUT_DIRECTORY_RELWITHDEBINFO "${CMAKE_SOURCE_DIR}/bin/Release"
        RUNTIME_OUTPUT_DIRECTORY_MINSIZEREL "${CMAKE_SOURCE_DIR}/bin/Release"
    )
endif()

target_include_directories(ddraw_emu PRIVATE
    "${CMAKE_SOURCE_DIR}"
    "${CMAKE_SOURCE_DIR}/3rdparty"
    "${CMAKE_SOURCE_DIR}/3rdparty/glad_generated/include"
)

target_compile_definitions(ddraw_emu PRIVATE
    WIN32
    _WINDOWS
    _USRDLL
    _CRT_SECURE_NO_WARNINGS
    NOMINMAX
    WIN32_WINNT=0x0601
    $<$<CONFIG:Debug>:_DEBUG>
    $<$<CONFIG:Debug>:DXEMU_DEBUG=1>
    $<$<CONFIG:Release>:NDEBUG>
    $<$<BOOL:${DDRAW_DIRECT3D}>:DDRAW_DIRECT3D=1>
    $<$<BOOL:${DDRAW_PROXY}>:DDRAW_PROXY=1>
)

target_link_libraries(ddraw_emu PRIVATE
    opengl32
    d3d9
    gdi32
    user32
    ole32
    oleaut32
    uuid
    advapi32
    dbghelp
    psapi
    comctl32
    gdiplus
    ddraw
    dxguid
    amstrmid
    delayimp
    kernel32
    version
)

if(MSVC)
    # Avoid LNK1149: the output import library must not share its base name
    # with the input system ddraw.lib that we link against.
    set_target_properties(ddraw_emu PROPERTIES ARCHIVE_OUTPUT_NAME "ddraw_emu")
    target_compile_options(ddraw_emu PRIVATE /arch:SSE2)
    if(DDRAW_SANITIZERS)
        target_compile_options(ddraw_emu PRIVATE /fsanitize=address)
    endif()
    # Delay-loading user32, gdi32, gdiplus and opengl32 matches the original
    # project configuration. Removing it was tried for a reported MSVC
    # LoadLibrary hang, but the hang did not reproduce with delay-loading
    # enabled, so the removal was reverted and is not a confirmed fix.
    target_link_options(ddraw_emu PRIVATE
        /MACHINE:X86
        /DELAYLOAD:user32.dll
        /DELAYLOAD:GDI32.dll
        /DELAYLOAD:Gdiplus.dll
        /DELAYLOAD:opengl32.dll
        /DELAYLOAD:d3d9.dll
    )
    # Resource files are resolved relative to the source directory.
    set_source_files_properties(ddraw_emu.rc PROPERTIES COMPILE_OPTIONS "-I${CMAKE_SOURCE_DIR}")
elseif(MINGW)
    target_compile_options(ddraw_emu PRIVATE
        $<$<COMPILE_LANGUAGE:CXX>:-fpermissive>
        -fno-strict-aliasing -w
        $<$<CONFIG:Debug>:-O0 -g>
        $<$<CONFIG:Release>:-O2 -ffunction-sections>)
    target_link_options(ddraw_emu PRIVATE -static -Wl,--enable-stdcall-fixup -Wl,--kill-at
        $<$<CONFIG:Release>:-Wl,--gc-sections -s>)

    get_filename_component(MINGW_BIN_DIR "${CMAKE_CXX_COMPILER}" DIRECTORY)
    find_file(WINPTHREAD_STATIC NAMES libwinpthread.a
        PATHS "${MINGW_BIN_DIR}/../lib" NO_DEFAULT_PATH)
    if(WINPTHREAD_STATIC)
        target_link_libraries(ddraw_emu PRIVATE "${WINPTHREAD_STATIC}")
    endif()
endif()

# Smoke test: loads ddraw.dll, checks exports, calls DirectDrawCreateEx.
enable_testing()

add_executable(ddraw_smoke_test tests/smoke_test.cpp)
add_dependencies(ddraw_smoke_test ddraw_emu)
target_include_directories(ddraw_smoke_test PRIVATE "${CMAKE_SOURCE_DIR}/3rdparty")
target_compile_definitions(ddraw_smoke_test PRIVATE WIN32 _WINDOWS _CRT_SECURE_NO_WARNINGS WIN32_WINNT=0x0601 $<$<BOOL:${DDRAW_DIRECT3D}>:DDRAW_SMOKE_TEST_D3D9=1> $<$<BOOL:${DDRAW_PROXY}>:DDRAW_PROXY=1>)
target_link_libraries(ddraw_smoke_test PRIVATE dxguid)

if(MINGW)
    target_link_options(ddraw_smoke_test PRIVATE -static)
    if(WINPTHREAD_STATIC)
        target_link_libraries(ddraw_smoke_test PRIVATE "${WINPTHREAD_STATIC}")
    endif()
endif()

add_test(NAME ddraw_smoke COMMAND ddraw_smoke_test "$<TARGET_FILE:ddraw_emu>")

# Minimal host: loads ddraw.dll and logs whether LoadLibrary returns.
add_executable(ddraw_load_host tests/load_host.cpp)
add_dependencies(ddraw_load_host ddraw_emu)
if(MINGW)
    target_link_options(ddraw_load_host PRIVATE -static)
endif()

add_test(NAME ddraw_load COMMAND ddraw_load_host "$<TARGET_FILE:ddraw_emu>")
set_tests_properties(ddraw_load PROPERTIES TIMEOUT 15)
