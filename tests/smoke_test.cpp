#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <directdraw/Include/ddraw.h>

#include "test_temp_dir.hpp"

typedef HRESULT (WINAPI *DirectDrawCreateProc)(GUID FAR*, LPDIRECTDRAW FAR*, IUnknown FAR*);
typedef HRESULT (WINAPI *DirectDrawCreateExProc)(LPVOID, LPVOID*, REFIID, IUnknown FAR*);
typedef DWORD (WINAPI *DDrawEmuTestGetWindowPixelProc)(HWND);

typedef HRESULT (WINAPI *DirectDrawEnumerateAProc)(LPDDENUMCALLBACKA, LPVOID);
typedef HRESULT (WINAPI *DirectDrawEnumerateWProc)(LPDDENUMCALLBACKW, LPVOID);
typedef HRESULT (WINAPI *DirectDrawEnumerateExAProc)(LPDDENUMCALLBACKEXA, LPVOID, DWORD);
typedef HRESULT (WINAPI *DirectDrawEnumerateExWProc)(LPDDENUMCALLBACKEXW, LPVOID, DWORD);

struct EnumerateTestContext
{
    int count;
    GUID* guid;
    char description[128];
    char driverName[128];
    wchar_t wdescription[128];
    wchar_t wdriverName[128];
    BOOL returnValue;
};

static BOOL CALLBACK smokeEnumerateA(GUID FAR* lpGUID, LPSTR lpDriverDescription,
    LPSTR lpDriverName, LPVOID lpContext)
{
    EnumerateTestContext* context = reinterpret_cast<EnumerateTestContext*>(lpContext);
    context->count++;
    context->guid = lpGUID;
    if (lpDriverDescription != NULL)
        snprintf(context->description, sizeof(context->description), "%s", lpDriverDescription);
    if (lpDriverName != NULL)
        snprintf(context->driverName, sizeof(context->driverName), "%s", lpDriverName);
    return context->returnValue;
}

static BOOL CALLBACK smokeEnumerateW(GUID FAR* lpGUID, LPWSTR lpDriverDescription,
    LPWSTR lpDriverName, LPVOID lpContext)
{
    EnumerateTestContext* context = reinterpret_cast<EnumerateTestContext*>(lpContext);
    context->count++;
    context->guid = lpGUID;
    if (lpDriverDescription != NULL)
        wcsncpy(context->wdescription, lpDriverDescription, 127);
    if (lpDriverName != NULL)
        wcsncpy(context->wdriverName, lpDriverName, 127);
    return context->returnValue;
}

static BOOL CALLBACK smokeEnumerateExA(GUID FAR* lpGUID, LPSTR lpDriverDescription,
    LPSTR lpDriverName, LPVOID lpContext, HMONITOR hMonitor)
{
    (void)hMonitor;
    return smokeEnumerateA(lpGUID, lpDriverDescription, lpDriverName, lpContext);
}

static BOOL CALLBACK smokeEnumerateExW(GUID FAR* lpGUID, LPWSTR lpDriverDescription,
    LPWSTR lpDriverName, LPVOID lpContext, HMONITOR hMonitor)
{
    (void)hMonitor;
    return smokeEnumerateW(lpGUID, lpDriverDescription, lpDriverName, lpContext);
}

static int testExportOrdinals(HMODULE hModule)
{
    static const struct
    {
        WORD ordinal;
        const char* name;
    } exports[] =
    {
        { 1, "AcquireDDThreadLock" },
        { 2, "CompleteCreateSysmemSurface" },
        { 3, "D3DParseUnknownCommand" },
        { 4, "DDGetAttachedSurfaceLcl" },
        { 5, "DDInternalLock" },
        { 6, "DDInternalUnlock" },
        { 7, "DSoundHelp" },
        { 8, "DirectDrawCreate" },
        { 9, "DirectDrawCreateClipper" },
        { 10, "DirectDrawCreateEx" },
        { 11, "DirectDrawEnumerateA" },
        { 12, "DirectDrawEnumerateExA" },
        { 13, "DirectDrawEnumerateExW" },
        { 14, "DirectDrawEnumerateW" },
        { 15, "DllCanUnloadNow" },
        { 16, "DllGetClassObject" },
        { 17, "GetDDSurfaceLocal" },
        { 18, "GetOLEThunkData" },
        { 19, "GetSurfaceFromDC" },
        { 20, "RegisterSpecialCase" },
        { 21, "ReleaseDDThreadLock" },
        { 22, "SetAppCompatData" },
    };

    for (size_t i = 0; i < sizeof(exports) / sizeof(exports[0]); ++i)
    {
        FARPROC byName = GetProcAddress(hModule, exports[i].name);
        FARPROC byOrdinal = GetProcAddress(hModule, reinterpret_cast<LPCSTR>(MAKEINTRESOURCEA(exports[i].ordinal)));
        if (byName == NULL || byOrdinal == NULL || byName != byOrdinal)
        {
            fprintf(stderr, "FAIL export ordinal %u %s\n", exports[i].ordinal, exports[i].name);
            return 1;
        }
    }
    return 0;
}

static int testDirectDrawEnumerate(HMODULE hModule)
{
    DirectDrawEnumerateAProc enumerateA = reinterpret_cast<DirectDrawEnumerateAProc>(
        GetProcAddress(hModule, "DirectDrawEnumerateA"));
    DirectDrawEnumerateWProc enumerateW = reinterpret_cast<DirectDrawEnumerateWProc>(
        GetProcAddress(hModule, "DirectDrawEnumerateW"));
    DirectDrawEnumerateExAProc enumerateExA = reinterpret_cast<DirectDrawEnumerateExAProc>(
        GetProcAddress(hModule, "DirectDrawEnumerateExA"));
    DirectDrawEnumerateExWProc enumerateExW = reinterpret_cast<DirectDrawEnumerateExWProc>(
        GetProcAddress(hModule, "DirectDrawEnumerateExW"));
    if (enumerateA == NULL || enumerateW == NULL || enumerateExA == NULL || enumerateExW == NULL)
        return 1;

    EnumerateTestContext contextA = {};
    contextA.returnValue = DDENUMRET_OK;
    if (enumerateA(smokeEnumerateA, &contextA) != DD_OK) return 1;
    if (contextA.count != 1 || contextA.guid != NULL || contextA.description[0] == '\0' || contextA.driverName[0] == '\0')
        return 1;

    EnumerateTestContext contextW = {};
    contextW.returnValue = DDENUMRET_OK;
    if (enumerateW(smokeEnumerateW, &contextW) != DD_OK) return 1;
    if (contextW.count != 1 || contextW.guid != NULL || contextW.wdescription[0] == L'\0' || contextW.wdriverName[0] == L'\0')
        return 1;

    EnumerateTestContext contextExA = {};
    contextExA.returnValue = DDENUMRET_OK;
    if (enumerateExA(smokeEnumerateExA, &contextExA, 0) != DD_OK) return 1;
    if (contextExA.count != 1 || contextExA.guid != NULL || contextExA.description[0] == '\0' || contextExA.driverName[0] == '\0')
        return 1;

    EnumerateTestContext contextExW = {};
    contextExW.returnValue = DDENUMRET_OK;
    if (enumerateExW(smokeEnumerateExW, &contextExW, 0) != DD_OK) return 1;
    if (contextExW.count != 1 || contextExW.guid != NULL || contextExW.wdescription[0] == L'\0' || contextExW.wdriverName[0] == L'\0')
        return 1;

    if (enumerateA(NULL, NULL) != DDERR_INVALIDPARAMS) return 1;
    if (enumerateExA(NULL, NULL, 0) != DDERR_INVALIDPARAMS) return 1;
    return 0;
}

static int testGetPaletteAddRef(HMODULE hModule)
{
    if (getenv("CI") != NULL)
    {
        fprintf(stderr, "SKIP GetPaletteAddRef (CI)\n");
        fflush(stderr);
        return 0;
    }

    DirectDrawCreateExProc createEx = reinterpret_cast<DirectDrawCreateExProc>(
        GetProcAddress(hModule, "DirectDrawCreateEx"));
    if (createEx == NULL) return 1;

    const char* const windowClassName = "DxEmuSmokeGetPaletteAddRefWindow";
    HINSTANCE hInstance = GetModuleHandleA(NULL);
    WNDCLASSA windowClass = {};
    windowClass.lpfnWndProc = DefWindowProcA;
    windowClass.hInstance = hInstance;
    windowClass.lpszClassName = windowClassName;
    if (RegisterClassA(&windowClass) == 0) return 1;

    HWND hWnd = CreateWindowExA(0, windowClassName, "test", WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 64, 64, NULL, NULL, hInstance, NULL);
    if (hWnd == NULL)
    {
        UnregisterClassA(windowClassName, hInstance);
        return 1;
    }

    IDirectDraw7* dd7 = NULL;
    IDirectDrawSurface7* surface = NULL;
    IDirectDrawPalette* palette = NULL;
    int exitCode = 1;

    do
    {
        HRESULT hResult = createEx(NULL, reinterpret_cast<LPVOID*>(&dd7), IID_IDirectDraw7, NULL);
        if (FAILED(hResult) || dd7 == NULL) break;
        dd7->SetCooperativeLevel(hWnd, DDSCL_NORMAL);

        DDSURFACEDESC2 desc = {};
        desc.dwSize = sizeof(desc);
        desc.dwFlags = DDSD_CAPS | DDSD_WIDTH | DDSD_HEIGHT | DDSD_PIXELFORMAT;
        desc.dwWidth = 16;
        desc.dwHeight = 16;
        desc.ddsCaps.dwCaps = DDSCAPS_OFFSCREENPLAIN;
        desc.ddpfPixelFormat.dwSize = sizeof(desc.ddpfPixelFormat);
        desc.ddpfPixelFormat.dwFlags = DDPF_RGB | DDPF_PALETTEINDEXED8;
        desc.ddpfPixelFormat.dwRGBBitCount = 8;

        if (FAILED(dd7->CreateSurface(&desc, &surface, NULL)) || surface == NULL) break;
        if (FAILED(dd7->CreatePalette(DDPCAPS_8BIT, NULL, &palette, NULL)) || palette == NULL) break;
        if (FAILED(surface->SetPalette(palette))) break;

        IDirectDrawPalette* p1 = NULL;
        IDirectDrawPalette* p2 = NULL;
        if (FAILED(surface->GetPalette(&p1)) || p1 == NULL) break;
        if (FAILED(surface->GetPalette(&p2)) || p2 == NULL) break;

        // Both should point to the same palette.
        if (p1 != p2) break;

        // Teardown: release GetPalette refs, then surface, palette, dd7.
        if (p2->Release() != 3) break;
        if (p1->Release() != 2) break;
        p1 = NULL;
        p2 = NULL;

        if (surface->Release() != 0) break;
        surface = NULL;
        if (palette->Release() != 0) break;
        palette = NULL;
        if (dd7->Release() != 0) break;
        dd7 = NULL;

        exitCode = 0;
    } while (false);

    if (surface != NULL) surface->Release();
    if (palette != NULL) palette->Release();
    if (dd7 != NULL) dd7->Release();

    DestroyWindow(hWnd);
    UnregisterClassA(windowClassName, hInstance);
    return exitCode;
}

static int testPaletteSurfaceAttachment(HMODULE hModule)
{
    if (getenv("CI") != NULL)
    {
        fprintf(stderr, "SKIP PaletteSurfaceAttachment (CI)\n");
        fflush(stderr);
        return 0;
    }

    DirectDrawCreateExProc createEx = reinterpret_cast<DirectDrawCreateExProc>(
        GetProcAddress(hModule, "DirectDrawCreateEx"));
    if (createEx == NULL) return 1;

    const char* const windowClassName = "DxEmuSmokePaletteAttachmentWindow";
    HINSTANCE hInstance = GetModuleHandleA(NULL);
    WNDCLASSA windowClass = {};
    windowClass.lpfnWndProc = DefWindowProcA;
    windowClass.hInstance = hInstance;
    windowClass.lpszClassName = windowClassName;
    if (RegisterClassA(&windowClass) == 0) return 1;

    // Phase 1: release the palette before the surface.
    {
        HWND hWnd = CreateWindowExA(0, windowClassName, "phase1", WS_OVERLAPPEDWINDOW,
            CW_USEDEFAULT, CW_USEDEFAULT, 64, 64, NULL, NULL, hInstance, NULL);
        if (hWnd == NULL)
        {
            UnregisterClassA(windowClassName, hInstance);
            return 1;
        }

        IDirectDraw7* dd7 = NULL;
        IDirectDrawSurface7* surface = NULL;
        IDirectDrawPalette* palette = NULL;

        HRESULT hResult = createEx(NULL, reinterpret_cast<LPVOID*>(&dd7), IID_IDirectDraw7, NULL);
        if (FAILED(hResult) || dd7 == NULL)
        {
            DestroyWindow(hWnd);
            UnregisterClassA(windowClassName, hInstance);
            return 1;
        }
        dd7->SetCooperativeLevel(hWnd, DDSCL_NORMAL);

        DDSURFACEDESC2 desc = {};
        desc.dwSize = sizeof(desc);
        desc.dwFlags = DDSD_CAPS | DDSD_WIDTH | DDSD_HEIGHT | DDSD_PIXELFORMAT;
        desc.dwWidth = 16;
        desc.dwHeight = 16;
        desc.ddsCaps.dwCaps = DDSCAPS_OFFSCREENPLAIN;
        desc.ddpfPixelFormat.dwSize = sizeof(desc.ddpfPixelFormat);
        desc.ddpfPixelFormat.dwFlags = DDPF_RGB | DDPF_PALETTEINDEXED8;
        desc.ddpfPixelFormat.dwRGBBitCount = 8;

        if (FAILED(dd7->CreateSurface(&desc, &surface, NULL)) || surface == NULL)
        {
            dd7->Release();
            DestroyWindow(hWnd);
            UnregisterClassA(windowClassName, hInstance);
            return 1;
        }

        if (FAILED(dd7->CreatePalette(DDPCAPS_8BIT, NULL, &palette, NULL)) || palette == NULL)
        {
            surface->Release();
            dd7->Release();
            DestroyWindow(hWnd);
            UnregisterClassA(windowClassName, hInstance);
            return 1;
        }

        if (FAILED(surface->SetPalette(palette)))
        {
            palette->Release();
            surface->Release();
            dd7->Release();
            DestroyWindow(hWnd);
            UnregisterClassA(windowClassName, hInstance);
            return 1;
        }

        if (palette->Release() != 1)
        {
            fprintf(stderr, "FAIL: attached palette first Release count mismatch\n");
            surface->Release();
            dd7->Release();
            DestroyWindow(hWnd);
            UnregisterClassA(windowClassName, hInstance);
            return 1;
        }
        palette = NULL;

        if (surface->Release() != 0)
        {
            fprintf(stderr, "FAIL: attached palette surface did not destroy\n");
            dd7->Release();
            DestroyWindow(hWnd);
            UnregisterClassA(windowClassName, hInstance);
            return 1;
        }
        surface = NULL;

        if (dd7->Release() != 0)
        {
            fprintf(stderr, "FAIL: attached palette DirectDraw did not destroy\n");
            DestroyWindow(hWnd);
            UnregisterClassA(windowClassName, hInstance);
            return 1;
        }
        dd7 = NULL;

        DestroyWindow(hWnd);
    }

    // Phase 2: release the surface before the palette.
    {
        HWND hWnd = CreateWindowExA(0, windowClassName, "phase2", WS_OVERLAPPEDWINDOW,
            CW_USEDEFAULT, CW_USEDEFAULT, 64, 64, NULL, NULL, hInstance, NULL);
        if (hWnd == NULL)
        {
            UnregisterClassA(windowClassName, hInstance);
            return 1;
        }

        IDirectDraw7* dd7 = NULL;
        IDirectDrawSurface7* surface = NULL;
        IDirectDrawPalette* palette = NULL;

        HRESULT hResult = createEx(NULL, reinterpret_cast<LPVOID*>(&dd7), IID_IDirectDraw7, NULL);
        if (FAILED(hResult) || dd7 == NULL)
        {
            DestroyWindow(hWnd);
            UnregisterClassA(windowClassName, hInstance);
            return 1;
        }
        dd7->SetCooperativeLevel(hWnd, DDSCL_NORMAL);

        DDSURFACEDESC2 desc = {};
        desc.dwSize = sizeof(desc);
        desc.dwFlags = DDSD_CAPS | DDSD_WIDTH | DDSD_HEIGHT | DDSD_PIXELFORMAT;
        desc.dwWidth = 16;
        desc.dwHeight = 16;
        desc.ddsCaps.dwCaps = DDSCAPS_OFFSCREENPLAIN;
        desc.ddpfPixelFormat.dwSize = sizeof(desc.ddpfPixelFormat);
        desc.ddpfPixelFormat.dwFlags = DDPF_RGB | DDPF_PALETTEINDEXED8;
        desc.ddpfPixelFormat.dwRGBBitCount = 8;

        if (FAILED(dd7->CreateSurface(&desc, &surface, NULL)) || surface == NULL)
        {
            dd7->Release();
            DestroyWindow(hWnd);
            UnregisterClassA(windowClassName, hInstance);
            return 1;
        }

        if (FAILED(dd7->CreatePalette(DDPCAPS_8BIT, NULL, &palette, NULL)) || palette == NULL)
        {
            surface->Release();
            dd7->Release();
            DestroyWindow(hWnd);
            UnregisterClassA(windowClassName, hInstance);
            return 1;
        }

        if (FAILED(surface->SetPalette(palette)))
        {
            palette->Release();
            surface->Release();
            dd7->Release();
            DestroyWindow(hWnd);
            UnregisterClassA(windowClassName, hInstance);
            return 1;
        }

        if (surface->Release() != 0)
        {
            fprintf(stderr, "FAIL: attached palette surface first Release count mismatch\n");
            palette->Release();
            dd7->Release();
            DestroyWindow(hWnd);
            UnregisterClassA(windowClassName, hInstance);
            return 1;
        }
        surface = NULL;

        if (palette->Release() != 0)
        {
            fprintf(stderr, "FAIL: attached palette did not destroy\n");
            dd7->Release();
            DestroyWindow(hWnd);
            UnregisterClassA(windowClassName, hInstance);
            return 1;
        }
        palette = NULL;

        if (dd7->Release() != 0)
        {
            fprintf(stderr, "FAIL: attached palette DirectDraw did not destroy\n");
            DestroyWindow(hWnd);
            UnregisterClassA(windowClassName, hInstance);
            return 1;
        }
        dd7 = NULL;

        DestroyWindow(hWnd);
    }

    UnregisterClassA(windowClassName, hInstance);
    return 0;
}

static int testClipperSurfaceAttachment(HMODULE hModule)
{
    if (getenv("CI") != NULL)
    {
        fprintf(stderr, "SKIP ClipperSurfaceAttachment (CI)\n");
        fflush(stderr);
        return 0;
    }

    DirectDrawCreateExProc createEx = reinterpret_cast<DirectDrawCreateExProc>(
        GetProcAddress(hModule, "DirectDrawCreateEx"));
    if (createEx == NULL) return 1;

    const char* const windowClassName = "DxEmuSmokeClipperAttachmentWindow";
    HINSTANCE hInstance = GetModuleHandleA(NULL);
    WNDCLASSA windowClass = {};
    windowClass.lpfnWndProc = DefWindowProcA;
    windowClass.hInstance = hInstance;
    windowClass.lpszClassName = windowClassName;
    if (RegisterClassA(&windowClass) == 0) return 1;

    struct Scenario
    {
        IDirectDraw7* dd7 = NULL;
        IDirectDrawSurface7* surface = NULL;
        IDirectDrawClipper* clipper = NULL;
    };

    auto releaseScenario = [&](Scenario& s)
    {
        if (s.clipper != NULL) { s.clipper->Release(); s.clipper = NULL; }
        if (s.surface != NULL) { s.surface->Release(); s.surface = NULL; }
        if (s.dd7 != NULL) { s.dd7->Release(); s.dd7 = NULL; }
    };

    auto createScenario = [&](HWND hWnd, Scenario& s) -> int
    {
        HRESULT hResult = createEx(NULL, reinterpret_cast<LPVOID*>(&s.dd7), IID_IDirectDraw7, NULL);
        if (FAILED(hResult) || s.dd7 == NULL)
            return 1;
        s.dd7->SetCooperativeLevel(hWnd, DDSCL_NORMAL);

        DDSURFACEDESC2 desc = {};
        desc.dwSize = sizeof(desc);
        desc.dwFlags = DDSD_CAPS | DDSD_WIDTH | DDSD_HEIGHT;
        desc.dwWidth = 16;
        desc.dwHeight = 16;
        desc.ddsCaps.dwCaps = DDSCAPS_OFFSCREENPLAIN;

        if (FAILED(s.dd7->CreateSurface(&desc, &s.surface, NULL)) || s.surface == NULL)
        {
            releaseScenario(s);
            return 1;
        }

        if (FAILED(s.dd7->CreateClipper(0, &s.clipper, NULL)) || s.clipper == NULL)
        {
            releaseScenario(s);
            return 1;
        }

        if (FAILED(s.surface->SetClipper(s.clipper)))
        {
            releaseScenario(s);
            return 1;
        }

        return 0;
    };

    // Phase 1: release the clipper before the surface.
    {
        HWND hWnd = CreateWindowExA(0, windowClassName, "phase1", WS_OVERLAPPEDWINDOW,
            CW_USEDEFAULT, CW_USEDEFAULT, 64, 64, NULL, NULL, hInstance, NULL);
        if (hWnd == NULL)
        {
            UnregisterClassA(windowClassName, hInstance);
            return 1;
        }

        Scenario s;
        if (createScenario(hWnd, s) != 0)
        {
            DestroyWindow(hWnd);
            UnregisterClassA(windowClassName, hInstance);
            return 1;
        }

        if (s.clipper->Release() != 1)
        {
            fprintf(stderr, "FAIL: attached clipper first Release count mismatch\n");
            s.surface->Release();
            s.dd7->Release();
            DestroyWindow(hWnd);
            UnregisterClassA(windowClassName, hInstance);
            return 1;
        }
        s.clipper = NULL;

        if (s.surface->Release() != 0)
        {
            fprintf(stderr, "FAIL: attached clipper surface did not destroy\n");
            s.dd7->Release();
            DestroyWindow(hWnd);
            UnregisterClassA(windowClassName, hInstance);
            return 1;
        }
        s.surface = NULL;

        if (s.dd7->Release() != 0)
        {
            fprintf(stderr, "FAIL: attached clipper DirectDraw did not destroy\n");
            DestroyWindow(hWnd);
            UnregisterClassA(windowClassName, hInstance);
            return 1;
        }
        s.dd7 = NULL;

        DestroyWindow(hWnd);
    }

    // Phase 2: release the surface before the clipper.
    {
        HWND hWnd = CreateWindowExA(0, windowClassName, "phase2", WS_OVERLAPPEDWINDOW,
            CW_USEDEFAULT, CW_USEDEFAULT, 64, 64, NULL, NULL, hInstance, NULL);
        if (hWnd == NULL)
        {
            UnregisterClassA(windowClassName, hInstance);
            return 1;
        }

        Scenario s;
        if (createScenario(hWnd, s) != 0)
        {
            DestroyWindow(hWnd);
            UnregisterClassA(windowClassName, hInstance);
            return 1;
        }

        if (s.surface->Release() != 0)
        {
            fprintf(stderr, "FAIL: attached clipper surface first Release count mismatch\n");
            s.clipper->Release();
            s.dd7->Release();
            DestroyWindow(hWnd);
            UnregisterClassA(windowClassName, hInstance);
            return 1;
        }
        s.surface = NULL;

        if (s.clipper->Release() != 0)
        {
            fprintf(stderr, "FAIL: attached clipper did not destroy\n");
            s.dd7->Release();
            DestroyWindow(hWnd);
            UnregisterClassA(windowClassName, hInstance);
            return 1;
        }
        s.clipper = NULL;

        if (s.dd7->Release() != 0)
        {
            fprintf(stderr, "FAIL: attached clipper DirectDraw did not destroy\n");
            DestroyWindow(hWnd);
            UnregisterClassA(windowClassName, hInstance);
            return 1;
        }
        s.dd7 = NULL;

        DestroyWindow(hWnd);
    }

    // Phase 3: release DirectDraw before the clipper.
    {
        HWND hWnd = CreateWindowExA(0, windowClassName, "phase3", WS_OVERLAPPEDWINDOW,
            CW_USEDEFAULT, CW_USEDEFAULT, 64, 64, NULL, NULL, hInstance, NULL);
        if (hWnd == NULL)
        {
            UnregisterClassA(windowClassName, hInstance);
            return 1;
        }

        Scenario s;
        if (createScenario(hWnd, s) != 0)
        {
            DestroyWindow(hWnd);
            UnregisterClassA(windowClassName, hInstance);
            return 1;
        }

        if (s.dd7->Release() != 1)
        {
            fprintf(stderr, "FAIL: attached clipper DirectDraw did not stay alive for surface\n");
            s.surface->Release();
            s.clipper->Release();
            DestroyWindow(hWnd);
            UnregisterClassA(windowClassName, hInstance);
            return 1;
        }
        s.dd7 = NULL;

        if (s.surface->Release() != 0)
        {
            fprintf(stderr, "FAIL: attached clipper surface did not destroy\n");
            s.clipper->Release();
            DestroyWindow(hWnd);
            UnregisterClassA(windowClassName, hInstance);
            return 1;
        }
        s.surface = NULL;

        if (s.clipper->Release() != 0)
        {
            fprintf(stderr, "FAIL: attached clipper did not destroy after DirectDraw\n");
            DestroyWindow(hWnd);
            UnregisterClassA(windowClassName, hInstance);
            return 1;
        }
        s.clipper = NULL;

        DestroyWindow(hWnd);
    }

    UnregisterClassA(windowClassName, hInstance);
    return 0;
}

static int testSurfacePaletteAndClipperAttachment(HMODULE hModule)
{
    if (getenv("CI") != NULL)
    {
        fprintf(stderr, "SKIP SurfacePaletteAndClipperAttachment (CI)\n");
        fflush(stderr);
        return 0;
    }

    DirectDrawCreateExProc createEx = reinterpret_cast<DirectDrawCreateExProc>(
        GetProcAddress(hModule, "DirectDrawCreateEx"));
    if (createEx == NULL) return 1;

    const char* const windowClassName = "DxEmuSmokeSurfaceAttachmentsWindow";
    HINSTANCE hInstance = GetModuleHandleA(NULL);
    WNDCLASSA windowClass = {};
    windowClass.lpfnWndProc = DefWindowProcA;
    windowClass.hInstance = hInstance;
    windowClass.lpszClassName = windowClassName;
    if (RegisterClassA(&windowClass) == 0) return 1;

    struct Scenario
    {
        IDirectDraw7* dd7 = NULL;
        IDirectDrawSurface7* surface = NULL;
        IDirectDrawPalette* palette = NULL;
        IDirectDrawClipper* clipper = NULL;
    };

    auto releaseScenario = [&](Scenario& s)
    {
        if (s.clipper != NULL) { s.clipper->Release(); s.clipper = NULL; }
        if (s.palette != NULL) { s.palette->Release(); s.palette = NULL; }
        if (s.surface != NULL) { s.surface->Release(); s.surface = NULL; }
        if (s.dd7 != NULL) { s.dd7->Release(); s.dd7 = NULL; }
    };

    auto createScenario = [&](HWND hWnd, Scenario& s) -> int
    {
        HRESULT hResult = createEx(NULL, reinterpret_cast<LPVOID*>(&s.dd7), IID_IDirectDraw7, NULL);
        if (FAILED(hResult) || s.dd7 == NULL)
            return 1;
        s.dd7->SetCooperativeLevel(hWnd, DDSCL_NORMAL);

        DDSURFACEDESC2 desc = {};
        desc.dwSize = sizeof(desc);
        desc.dwFlags = DDSD_CAPS | DDSD_WIDTH | DDSD_HEIGHT | DDSD_PIXELFORMAT;
        desc.dwWidth = 16;
        desc.dwHeight = 16;
        desc.ddsCaps.dwCaps = DDSCAPS_OFFSCREENPLAIN;
        desc.ddpfPixelFormat.dwSize = sizeof(desc.ddpfPixelFormat);
        desc.ddpfPixelFormat.dwFlags = DDPF_RGB | DDPF_PALETTEINDEXED8;
        desc.ddpfPixelFormat.dwRGBBitCount = 8;

        if (FAILED(s.dd7->CreateSurface(&desc, &s.surface, NULL)) || s.surface == NULL)
        {
            releaseScenario(s);
            return 1;
        }

        if (FAILED(s.dd7->CreatePalette(DDPCAPS_8BIT, NULL, &s.palette, NULL)) || s.palette == NULL)
        {
            releaseScenario(s);
            return 1;
        }

        if (FAILED(s.dd7->CreateClipper(0, &s.clipper, NULL)) || s.clipper == NULL)
        {
            releaseScenario(s);
            return 1;
        }

        if (FAILED(s.surface->SetPalette(s.palette)) || FAILED(s.surface->SetClipper(s.clipper)))
        {
            releaseScenario(s);
            return 1;
        }

        return 0;
    };

    // Phase 1: release palette and clipper before the surface.
    {
        HWND hWnd = CreateWindowExA(0, windowClassName, "phase1", WS_OVERLAPPEDWINDOW,
            CW_USEDEFAULT, CW_USEDEFAULT, 64, 64, NULL, NULL, hInstance, NULL);
        if (hWnd == NULL)
        {
            UnregisterClassA(windowClassName, hInstance);
            return 1;
        }

        Scenario s;
        if (createScenario(hWnd, s) != 0)
        {
            DestroyWindow(hWnd);
            UnregisterClassA(windowClassName, hInstance);
            return 1;
        }

        if (s.palette->Release() != 1)
        {
            fprintf(stderr, "FAIL: combined palette first Release count mismatch\n");
            s.clipper->Release();
            s.surface->Release();
            s.dd7->Release();
            DestroyWindow(hWnd);
            UnregisterClassA(windowClassName, hInstance);
            return 1;
        }
        s.palette = NULL;

        if (s.clipper->Release() != 1)
        {
            fprintf(stderr, "FAIL: combined clipper first Release count mismatch\n");
            s.surface->Release();
            s.dd7->Release();
            DestroyWindow(hWnd);
            UnregisterClassA(windowClassName, hInstance);
            return 1;
        }
        s.clipper = NULL;

        if (s.surface->Release() != 0)
        {
            fprintf(stderr, "FAIL: combined surface did not destroy\n");
            s.dd7->Release();
            DestroyWindow(hWnd);
            UnregisterClassA(windowClassName, hInstance);
            return 1;
        }
        s.surface = NULL;

        if (s.dd7->Release() != 0)
        {
            fprintf(stderr, "FAIL: combined DirectDraw did not destroy\n");
            DestroyWindow(hWnd);
            UnregisterClassA(windowClassName, hInstance);
            return 1;
        }
        s.dd7 = NULL;

        DestroyWindow(hWnd);
    }

    // Phase 2: release the surface before palette and clipper.
    {
        HWND hWnd = CreateWindowExA(0, windowClassName, "phase2", WS_OVERLAPPEDWINDOW,
            CW_USEDEFAULT, CW_USEDEFAULT, 64, 64, NULL, NULL, hInstance, NULL);
        if (hWnd == NULL)
        {
            UnregisterClassA(windowClassName, hInstance);
            return 1;
        }

        Scenario s;
        if (createScenario(hWnd, s) != 0)
        {
            DestroyWindow(hWnd);
            UnregisterClassA(windowClassName, hInstance);
            return 1;
        }

        if (s.surface->Release() != 0)
        {
            fprintf(stderr, "FAIL: combined surface first Release count mismatch\n");
            s.palette->Release();
            s.clipper->Release();
            s.dd7->Release();
            DestroyWindow(hWnd);
            UnregisterClassA(windowClassName, hInstance);
            return 1;
        }
        s.surface = NULL;

        if (s.palette->Release() != 0)
        {
            fprintf(stderr, "FAIL: combined palette did not destroy\n");
            s.clipper->Release();
            s.dd7->Release();
            DestroyWindow(hWnd);
            UnregisterClassA(windowClassName, hInstance);
            return 1;
        }
        s.palette = NULL;

        if (s.clipper->Release() != 0)
        {
            fprintf(stderr, "FAIL: combined clipper did not destroy\n");
            s.dd7->Release();
            DestroyWindow(hWnd);
            UnregisterClassA(windowClassName, hInstance);
            return 1;
        }
        s.clipper = NULL;

        if (s.dd7->Release() != 0)
        {
            fprintf(stderr, "FAIL: combined DirectDraw did not destroy\n");
            DestroyWindow(hWnd);
            UnregisterClassA(windowClassName, hInstance);
            return 1;
        }
        s.dd7 = NULL;

        DestroyWindow(hWnd);
    }

    UnregisterClassA(windowClassName, hInstance);
    return 0;
}

static int testSharedPaletteSurfaces(HMODULE hModule)
{
    if (getenv("CI") != NULL)
    {
        fprintf(stderr, "SKIP SharedPaletteSurfaces (CI)\n");
        fflush(stderr);
        return 0;
    }

    DirectDrawCreateExProc createEx = reinterpret_cast<DirectDrawCreateExProc>(
        GetProcAddress(hModule, "DirectDrawCreateEx"));
    if (createEx == NULL) return 1;

    const char* const windowClassName = "DxEmuSmokeSharedPaletteWindow";
    HINSTANCE hInstance = GetModuleHandleA(NULL);
    WNDCLASSA windowClass = {};
    windowClass.lpfnWndProc = DefWindowProcA;
    windowClass.hInstance = hInstance;
    windowClass.lpszClassName = windowClassName;
    if (RegisterClassA(&windowClass) == 0) return 1;

    struct Scenario
    {
        IDirectDraw7* dd7 = NULL;
        IDirectDrawSurface7* s1 = NULL;
        IDirectDrawSurface7* s2 = NULL;
        IDirectDrawPalette* palette = NULL;
    };

    auto makeSurface = [&](IDirectDraw7* dd7, IDirectDrawSurface7** out) -> HRESULT
    {
        DDSURFACEDESC2 desc = {};
        desc.dwSize = sizeof(desc);
        desc.dwFlags = DDSD_CAPS | DDSD_WIDTH | DDSD_HEIGHT | DDSD_PIXELFORMAT;
        desc.dwWidth = 16;
        desc.dwHeight = 16;
        desc.ddsCaps.dwCaps = DDSCAPS_OFFSCREENPLAIN;
        desc.ddpfPixelFormat.dwSize = sizeof(desc.ddpfPixelFormat);
        desc.ddpfPixelFormat.dwFlags = DDPF_RGB | DDPF_PALETTEINDEXED8;
        desc.ddpfPixelFormat.dwRGBBitCount = 8;
        return dd7->CreateSurface(&desc, out, NULL);
    };

    auto createScenario = [&](HWND hWnd, Scenario& s) -> int
    {
        HRESULT hResult = createEx(NULL, reinterpret_cast<LPVOID*>(&s.dd7), IID_IDirectDraw7, NULL);
        if (FAILED(hResult) || s.dd7 == NULL) return 1;
        s.dd7->SetCooperativeLevel(hWnd, DDSCL_NORMAL);

        if (FAILED(makeSurface(s.dd7, &s.s1)) || s.s1 == NULL)
        {
            s.dd7->Release();
            return 1;
        }
        if (FAILED(makeSurface(s.dd7, &s.s2)) || s.s2 == NULL)
        {
            s.s1->Release();
            s.dd7->Release();
            return 1;
        }
        if (FAILED(s.dd7->CreatePalette(DDPCAPS_8BIT, NULL, &s.palette, NULL)) || s.palette == NULL)
        {
            s.s2->Release();
            s.s1->Release();
            s.dd7->Release();
            return 1;
        }
        if (FAILED(s.s1->SetPalette(s.palette)) || FAILED(s.s2->SetPalette(s.palette)))
        {
            s.s2->Release();
            s.s1->Release();
            s.palette->Release();
            s.dd7->Release();
            return 1;
        }
        return 0;
    };

    int exitCode = 0;

    // Phase 1: s1, s2, palette
    {
        HWND hWnd = CreateWindowExA(0, windowClassName, "p1", WS_OVERLAPPEDWINDOW,
            CW_USEDEFAULT, CW_USEDEFAULT, 64, 64, NULL, NULL, hInstance, NULL);
        Scenario s = {};
        if (hWnd == NULL || createScenario(hWnd, s) != 0) { if (hWnd) DestroyWindow(hWnd); UnregisterClassA(windowClassName, hInstance); return 1; }
        if (s.s1->Release() != 0) { fprintf(stderr, "FAIL: shared p1 s1\n"); exitCode = 1; }
        s.s1 = NULL;
        if (s.s2->Release() != 0) { fprintf(stderr, "FAIL: shared p1 s2\n"); exitCode = 1; }
        s.s2 = NULL;
        if (s.palette->Release() != 0) { fprintf(stderr, "FAIL: shared p1 palette\n"); exitCode = 1; }
        s.palette = NULL;
        if (s.dd7->Release() != 0) { fprintf(stderr, "FAIL: shared p1 dd7\n"); exitCode = 1; }
        s.dd7 = NULL;
        DestroyWindow(hWnd);
        if (exitCode) { UnregisterClassA(windowClassName, hInstance); return 1; }
    }

    // Phase 2: s2, s1, palette
    {
        HWND hWnd = CreateWindowExA(0, windowClassName, "p2", WS_OVERLAPPEDWINDOW,
            CW_USEDEFAULT, CW_USEDEFAULT, 64, 64, NULL, NULL, hInstance, NULL);
        Scenario s = {};
        if (hWnd == NULL || createScenario(hWnd, s) != 0) { if (hWnd) DestroyWindow(hWnd); UnregisterClassA(windowClassName, hInstance); return 1; }
        if (s.s2->Release() != 0) { fprintf(stderr, "FAIL: shared p2 s2\n"); exitCode = 1; }
        s.s2 = NULL;
        if (s.s1->Release() != 0) { fprintf(stderr, "FAIL: shared p2 s1\n"); exitCode = 1; }
        s.s1 = NULL;
        if (s.palette->Release() != 0) { fprintf(stderr, "FAIL: shared p2 palette\n"); exitCode = 1; }
        s.palette = NULL;
        if (s.dd7->Release() != 0) { fprintf(stderr, "FAIL: shared p2 dd7\n"); exitCode = 1; }
        s.dd7 = NULL;
        DestroyWindow(hWnd);
        if (exitCode) { UnregisterClassA(windowClassName, hInstance); return 1; }
    }

    // Phase 3: palette, s1, s2
    {
        HWND hWnd = CreateWindowExA(0, windowClassName, "p3", WS_OVERLAPPEDWINDOW,
            CW_USEDEFAULT, CW_USEDEFAULT, 64, 64, NULL, NULL, hInstance, NULL);
        Scenario s = {};
        if (hWnd == NULL || createScenario(hWnd, s) != 0) { if (hWnd) DestroyWindow(hWnd); UnregisterClassA(windowClassName, hInstance); return 1; }
        if (s.palette->Release() != 2) { fprintf(stderr, "FAIL: shared p3 palette first\n"); exitCode = 1; }
        if (s.s1->Release() != 0) { fprintf(stderr, "FAIL: shared p3 s1\n"); exitCode = 1; }
        s.s1 = NULL;
        if (s.s2->Release() != 0) { fprintf(stderr, "FAIL: shared p3 s2\n"); exitCode = 1; }
        s.s2 = NULL;
        s.palette = NULL;
        if (s.dd7->Release() != 0) { fprintf(stderr, "FAIL: shared p3 dd7\n"); exitCode = 1; }
        s.dd7 = NULL;
        DestroyWindow(hWnd);
        if (exitCode) { UnregisterClassA(windowClassName, hInstance); return 1; }
    }

    // Phase 4: s1, palette, s2
    {
        HWND hWnd = CreateWindowExA(0, windowClassName, "p4", WS_OVERLAPPEDWINDOW,
            CW_USEDEFAULT, CW_USEDEFAULT, 64, 64, NULL, NULL, hInstance, NULL);
        Scenario s = {};
        if (hWnd == NULL || createScenario(hWnd, s) != 0) { if (hWnd) DestroyWindow(hWnd); UnregisterClassA(windowClassName, hInstance); return 1; }
        if (s.s1->Release() != 0) { fprintf(stderr, "FAIL: shared p4 s1\n"); exitCode = 1; }
        s.s1 = NULL;
        if (s.palette->Release() != 1) { fprintf(stderr, "FAIL: shared p4 palette\n"); exitCode = 1; }
        if (s.s2->Release() != 0) { fprintf(stderr, "FAIL: shared p4 s2\n"); exitCode = 1; }
        s.s2 = NULL;
        s.palette = NULL;
        if (s.dd7->Release() != 0) { fprintf(stderr, "FAIL: shared p4 dd7\n"); exitCode = 1; }
        s.dd7 = NULL;
        DestroyWindow(hWnd);
        if (exitCode) { UnregisterClassA(windowClassName, hInstance); return 1; }
    }

    // Phase 5: s2, palette, s1
    {
        HWND hWnd = CreateWindowExA(0, windowClassName, "p5", WS_OVERLAPPEDWINDOW,
            CW_USEDEFAULT, CW_USEDEFAULT, 64, 64, NULL, NULL, hInstance, NULL);
        Scenario s = {};
        if (hWnd == NULL || createScenario(hWnd, s) != 0) { if (hWnd) DestroyWindow(hWnd); UnregisterClassA(windowClassName, hInstance); return 1; }
        if (s.s2->Release() != 0) { fprintf(stderr, "FAIL: shared p5 s2\n"); exitCode = 1; }
        s.s2 = NULL;
        if (s.palette->Release() != 1) { fprintf(stderr, "FAIL: shared p5 palette\n"); exitCode = 1; }
        if (s.s1->Release() != 0) { fprintf(stderr, "FAIL: shared p5 s1\n"); exitCode = 1; }
        s.s1 = NULL;
        s.palette = NULL;
        if (s.dd7->Release() != 0) { fprintf(stderr, "FAIL: shared p5 dd7\n"); exitCode = 1; }
        s.dd7 = NULL;
        DestroyWindow(hWnd);
        if (exitCode) { UnregisterClassA(windowClassName, hInstance); return 1; }
    }

    // Phase 6: palette, s2, s1
    {
        HWND hWnd = CreateWindowExA(0, windowClassName, "p6", WS_OVERLAPPEDWINDOW,
            CW_USEDEFAULT, CW_USEDEFAULT, 64, 64, NULL, NULL, hInstance, NULL);
        Scenario s = {};
        if (hWnd == NULL || createScenario(hWnd, s) != 0) { if (hWnd) DestroyWindow(hWnd); UnregisterClassA(windowClassName, hInstance); return 1; }
        if (s.palette->Release() != 2) { fprintf(stderr, "FAIL: shared p6 palette first\n"); exitCode = 1; }
        if (s.s2->Release() != 0) { fprintf(stderr, "FAIL: shared p6 s2\n"); exitCode = 1; }
        s.s2 = NULL;
        if (s.s1->Release() != 0) { fprintf(stderr, "FAIL: shared p6 s1\n"); exitCode = 1; }
        s.s1 = NULL;
        s.palette = NULL;
        if (s.dd7->Release() != 0) { fprintf(stderr, "FAIL: shared p6 dd7\n"); exitCode = 1; }
        s.dd7 = NULL;
        DestroyWindow(hWnd);
        if (exitCode) { UnregisterClassA(windowClassName, hInstance); return 1; }
    }

    UnregisterClassA(windowClassName, hInstance);
    return exitCode;
}

static int testSharedPaletteAndClipperSurfaces(HMODULE hModule)
{
    if (getenv("CI") != NULL)
    {
        fprintf(stderr, "SKIP SharedPaletteAndClipperSurfaces (CI)\n");
        fflush(stderr);
        return 0;
    }

    DirectDrawCreateExProc createEx = reinterpret_cast<DirectDrawCreateExProc>(
        GetProcAddress(hModule, "DirectDrawCreateEx"));
    if (createEx == NULL) return 1;

    const char* const windowClassName = "DxEmuSmokeSharedPaletteClipperWindow";
    HINSTANCE hInstance = GetModuleHandleA(NULL);
    WNDCLASSA windowClass = {};
    windowClass.lpfnWndProc = DefWindowProcA;
    windowClass.hInstance = hInstance;
    windowClass.lpszClassName = windowClassName;
    if (RegisterClassA(&windowClass) == 0) return 1;

    struct Scenario
    {
        IDirectDraw7* dd7 = NULL;
        IDirectDrawSurface7* s1 = NULL;
        IDirectDrawSurface7* s2 = NULL;
        IDirectDrawPalette* palette = NULL;
        IDirectDrawClipper* clipper = NULL;
    };

    auto makeSurface = [&](IDirectDraw7* dd7, IDirectDrawSurface7** out) -> HRESULT
    {
        DDSURFACEDESC2 desc = {};
        desc.dwSize = sizeof(desc);
        desc.dwFlags = DDSD_CAPS | DDSD_WIDTH | DDSD_HEIGHT | DDSD_PIXELFORMAT;
        desc.dwWidth = 16;
        desc.dwHeight = 16;
        desc.ddsCaps.dwCaps = DDSCAPS_OFFSCREENPLAIN;
        desc.ddpfPixelFormat.dwSize = sizeof(desc.ddpfPixelFormat);
        desc.ddpfPixelFormat.dwFlags = DDPF_RGB | DDPF_PALETTEINDEXED8;
        desc.ddpfPixelFormat.dwRGBBitCount = 8;
        return dd7->CreateSurface(&desc, out, NULL);
    };

    auto createScenario = [&](HWND hWnd, Scenario& s) -> int
    {
        HRESULT hResult = createEx(NULL, reinterpret_cast<LPVOID*>(&s.dd7), IID_IDirectDraw7, NULL);
        if (FAILED(hResult) || s.dd7 == NULL) return 1;
        s.dd7->SetCooperativeLevel(hWnd, DDSCL_NORMAL);

        if (FAILED(makeSurface(s.dd7, &s.s1)) || s.s1 == NULL) { s.dd7->Release(); return 1; }
        if (FAILED(makeSurface(s.dd7, &s.s2)) || s.s2 == NULL) { s.s1->Release(); s.dd7->Release(); return 1; }

        if (FAILED(s.dd7->CreatePalette(DDPCAPS_8BIT, NULL, &s.palette, NULL)) || s.palette == NULL)
        { s.s2->Release(); s.s1->Release(); s.dd7->Release(); return 1; }
        if (FAILED(s.dd7->CreateClipper(0, &s.clipper, NULL)) || s.clipper == NULL)
        { s.palette->Release(); s.s2->Release(); s.s1->Release(); s.dd7->Release(); return 1; }

        if (FAILED(s.s1->SetPalette(s.palette)) || FAILED(s.s2->SetPalette(s.palette)) ||
            FAILED(s.s1->SetClipper(s.clipper)) || FAILED(s.s2->SetClipper(s.clipper)))
        {
            s.clipper->Release();
            s.palette->Release();
            s.s2->Release();
            s.s1->Release();
            s.dd7->Release();
            return 1;
        }
        return 0;
    };

    int exitCode = 0;

    // Phase 1: surfaces first, then palette and clipper.
    {
        HWND hWnd = CreateWindowExA(0, windowClassName, "p1", WS_OVERLAPPEDWINDOW,
            CW_USEDEFAULT, CW_USEDEFAULT, 64, 64, NULL, NULL, hInstance, NULL);
        Scenario s = {};
        if (hWnd == NULL || createScenario(hWnd, s) != 0) { if (hWnd) DestroyWindow(hWnd); UnregisterClassA(windowClassName, hInstance); return 1; }

        if (s.s1->Release() != 0) { fprintf(stderr, "FAIL: spc p1 s1\n"); exitCode = 1; }
        s.s1 = NULL;
        if (s.s2->Release() != 0) { fprintf(stderr, "FAIL: spc p1 s2\n"); exitCode = 1; }
        s.s2 = NULL;
        if (s.palette->Release() != 0) { fprintf(stderr, "FAIL: spc p1 palette\n"); exitCode = 1; }
        s.palette = NULL;
        if (s.clipper->Release() != 0) { fprintf(stderr, "FAIL: spc p1 clipper\n"); exitCode = 1; }
        s.clipper = NULL;
        if (s.dd7->Release() != 0) { fprintf(stderr, "FAIL: spc p1 dd7\n"); exitCode = 1; }
        s.dd7 = NULL;

        DestroyWindow(hWnd);
        if (exitCode) { UnregisterClassA(windowClassName, hInstance); return 1; }
    }

    // Phase 2: palette and clipper first, then surfaces.
    {
        HWND hWnd = CreateWindowExA(0, windowClassName, "p2", WS_OVERLAPPEDWINDOW,
            CW_USEDEFAULT, CW_USEDEFAULT, 64, 64, NULL, NULL, hInstance, NULL);
        Scenario s = {};
        if (hWnd == NULL || createScenario(hWnd, s) != 0) { if (hWnd) DestroyWindow(hWnd); UnregisterClassA(windowClassName, hInstance); return 1; }

        if (s.palette->Release() != 2) { fprintf(stderr, "FAIL: spc p2 palette first\n"); exitCode = 1; }
        if (s.clipper->Release() != 2) { fprintf(stderr, "FAIL: spc p2 clipper first\n"); exitCode = 1; }
        if (s.s1->Release() != 0) { fprintf(stderr, "FAIL: spc p2 s1\n"); exitCode = 1; }
        s.s1 = NULL;
        if (s.s2->Release() != 0) { fprintf(stderr, "FAIL: spc p2 s2\n"); exitCode = 1; }
        s.s2 = NULL;
        s.palette = NULL;
        s.clipper = NULL;
        if (s.dd7->Release() != 0) { fprintf(stderr, "FAIL: spc p2 dd7\n"); exitCode = 1; }
        s.dd7 = NULL;

        DestroyWindow(hWnd);
        if (exitCode) { UnregisterClassA(windowClassName, hInstance); return 1; }
    }

    UnregisterClassA(windowClassName, hInstance);
    return exitCode;
}

static int testSharedClipperSurfaces(HMODULE hModule)
{
    if (getenv("CI") != NULL)
    {
        fprintf(stderr, "SKIP SharedClipperSurfaces (CI)\n");
        fflush(stderr);
        return 0;
    }

    DirectDrawCreateExProc createEx = reinterpret_cast<DirectDrawCreateExProc>(
        GetProcAddress(hModule, "DirectDrawCreateEx"));
    if (createEx == NULL) return 1;

    const char* const windowClassName = "DxEmuSmokeSharedClipperWindow";
    HINSTANCE hInstance = GetModuleHandleA(NULL);
    WNDCLASSA windowClass = {};
    windowClass.lpfnWndProc = DefWindowProcA;
    windowClass.hInstance = hInstance;
    windowClass.lpszClassName = windowClassName;
    if (RegisterClassA(&windowClass) == 0) return 1;

    struct Scenario
    {
        IDirectDraw7* dd7 = NULL;
        IDirectDrawSurface7* s1 = NULL;
        IDirectDrawSurface7* s2 = NULL;
        IDirectDrawClipper* clipper = NULL;
    };

    auto makeSurface = [&](IDirectDraw7* dd7, IDirectDrawSurface7** out) -> HRESULT
    {
        DDSURFACEDESC2 desc = {};
        desc.dwSize = sizeof(desc);
        desc.dwFlags = DDSD_CAPS | DDSD_WIDTH | DDSD_HEIGHT | DDSD_PIXELFORMAT;
        desc.dwWidth = 16;
        desc.dwHeight = 16;
        desc.ddsCaps.dwCaps = DDSCAPS_OFFSCREENPLAIN;
        desc.ddpfPixelFormat.dwSize = sizeof(desc.ddpfPixelFormat);
        desc.ddpfPixelFormat.dwFlags = DDPF_RGB;
        desc.ddpfPixelFormat.dwRGBBitCount = 32;
        return dd7->CreateSurface(&desc, out, NULL);
    };

    auto createScenario = [&](HWND hWnd, Scenario& s) -> int
    {
        HRESULT hResult = createEx(NULL, reinterpret_cast<LPVOID*>(&s.dd7), IID_IDirectDraw7, NULL);
        if (FAILED(hResult) || s.dd7 == NULL) return 1;
        s.dd7->SetCooperativeLevel(hWnd, DDSCL_NORMAL);

        if (FAILED(makeSurface(s.dd7, &s.s1)) || s.s1 == NULL)
        {
            s.dd7->Release();
            return 1;
        }
        if (FAILED(makeSurface(s.dd7, &s.s2)) || s.s2 == NULL)
        {
            s.s1->Release();
            s.dd7->Release();
            return 1;
        }
        if (FAILED(s.dd7->CreateClipper(0, &s.clipper, NULL)) || s.clipper == NULL)
        {
            s.s2->Release();
            s.s1->Release();
            s.dd7->Release();
            return 1;
        }
        if (FAILED(s.s1->SetClipper(s.clipper)) || FAILED(s.s2->SetClipper(s.clipper)))
        {
            s.clipper->Release();
            s.s2->Release();
            s.s1->Release();
            s.dd7->Release();
            return 1;
        }
        return 0;
    };

    int exitCode = 0;

    // Phase 1: s1, s2, clipper
    {
        HWND hWnd = CreateWindowExA(0, windowClassName, "p1", WS_OVERLAPPEDWINDOW,
            CW_USEDEFAULT, CW_USEDEFAULT, 64, 64, NULL, NULL, hInstance, NULL);
        Scenario s = {};
        if (hWnd == NULL || createScenario(hWnd, s) != 0) { if (hWnd) DestroyWindow(hWnd); UnregisterClassA(windowClassName, hInstance); return 1; }
        if (s.s1->Release() != 0) { fprintf(stderr, "FAIL: shared clipper p1 s1\n"); exitCode = 1; }
        s.s1 = NULL;
        if (s.s2->Release() != 0) { fprintf(stderr, "FAIL: shared clipper p1 s2\n"); exitCode = 1; }
        s.s2 = NULL;
        if (s.clipper->Release() != 0) { fprintf(stderr, "FAIL: shared clipper p1 clipper\n"); exitCode = 1; }
        s.clipper = NULL;
        if (s.dd7->Release() != 0) { fprintf(stderr, "FAIL: shared clipper p1 dd7\n"); exitCode = 1; }
        s.dd7 = NULL;
        DestroyWindow(hWnd);
        if (exitCode) { UnregisterClassA(windowClassName, hInstance); return 1; }
    }

    // Phase 2: s2, s1, clipper
    {
        HWND hWnd = CreateWindowExA(0, windowClassName, "p2", WS_OVERLAPPEDWINDOW,
            CW_USEDEFAULT, CW_USEDEFAULT, 64, 64, NULL, NULL, hInstance, NULL);
        Scenario s = {};
        if (hWnd == NULL || createScenario(hWnd, s) != 0) { if (hWnd) DestroyWindow(hWnd); UnregisterClassA(windowClassName, hInstance); return 1; }
        if (s.s2->Release() != 0) { fprintf(stderr, "FAIL: shared clipper p2 s2\n"); exitCode = 1; }
        s.s2 = NULL;
        if (s.s1->Release() != 0) { fprintf(stderr, "FAIL: shared clipper p2 s1\n"); exitCode = 1; }
        s.s1 = NULL;
        if (s.clipper->Release() != 0) { fprintf(stderr, "FAIL: shared clipper p2 clipper\n"); exitCode = 1; }
        s.clipper = NULL;
        if (s.dd7->Release() != 0) { fprintf(stderr, "FAIL: shared clipper p2 dd7\n"); exitCode = 1; }
        s.dd7 = NULL;
        DestroyWindow(hWnd);
        if (exitCode) { UnregisterClassA(windowClassName, hInstance); return 1; }
    }

    // Phase 3: clipper, s1, s2
    {
        HWND hWnd = CreateWindowExA(0, windowClassName, "p3", WS_OVERLAPPEDWINDOW,
            CW_USEDEFAULT, CW_USEDEFAULT, 64, 64, NULL, NULL, hInstance, NULL);
        Scenario s = {};
        if (hWnd == NULL || createScenario(hWnd, s) != 0) { if (hWnd) DestroyWindow(hWnd); UnregisterClassA(windowClassName, hInstance); return 1; }
        if (s.clipper->Release() != 2) { fprintf(stderr, "FAIL: shared clipper p3 clipper first\n"); exitCode = 1; }
        if (s.s1->Release() != 0) { fprintf(stderr, "FAIL: shared clipper p3 s1\n"); exitCode = 1; }
        s.s1 = NULL;
        if (s.s2->Release() != 0) { fprintf(stderr, "FAIL: shared clipper p3 s2\n"); exitCode = 1; }
        s.s2 = NULL;
        s.clipper = NULL;
        if (s.dd7->Release() != 0) { fprintf(stderr, "FAIL: shared clipper p3 dd7\n"); exitCode = 1; }
        s.dd7 = NULL;
        DestroyWindow(hWnd);
        if (exitCode) { UnregisterClassA(windowClassName, hInstance); return 1; }
    }

    // Phase 4: s1, clipper, s2
    {
        HWND hWnd = CreateWindowExA(0, windowClassName, "p4", WS_OVERLAPPEDWINDOW,
            CW_USEDEFAULT, CW_USEDEFAULT, 64, 64, NULL, NULL, hInstance, NULL);
        Scenario s = {};
        if (hWnd == NULL || createScenario(hWnd, s) != 0) { if (hWnd) DestroyWindow(hWnd); UnregisterClassA(windowClassName, hInstance); return 1; }
        if (s.s1->Release() != 0) { fprintf(stderr, "FAIL: shared clipper p4 s1\n"); exitCode = 1; }
        s.s1 = NULL;
        if (s.clipper->Release() != 1) { fprintf(stderr, "FAIL: shared clipper p4 clipper\n"); exitCode = 1; }
        if (s.s2->Release() != 0) { fprintf(stderr, "FAIL: shared clipper p4 s2\n"); exitCode = 1; }
        s.s2 = NULL;
        s.clipper = NULL;
        if (s.dd7->Release() != 0) { fprintf(stderr, "FAIL: shared clipper p4 dd7\n"); exitCode = 1; }
        s.dd7 = NULL;
        DestroyWindow(hWnd);
        if (exitCode) { UnregisterClassA(windowClassName, hInstance); return 1; }
    }

    // Phase 5: s2, clipper, s1
    {
        HWND hWnd = CreateWindowExA(0, windowClassName, "p5", WS_OVERLAPPEDWINDOW,
            CW_USEDEFAULT, CW_USEDEFAULT, 64, 64, NULL, NULL, hInstance, NULL);
        Scenario s = {};
        if (hWnd == NULL || createScenario(hWnd, s) != 0) { if (hWnd) DestroyWindow(hWnd); UnregisterClassA(windowClassName, hInstance); return 1; }
        if (s.s2->Release() != 0) { fprintf(stderr, "FAIL: shared clipper p5 s2\n"); exitCode = 1; }
        s.s2 = NULL;
        if (s.clipper->Release() != 1) { fprintf(stderr, "FAIL: shared clipper p5 clipper\n"); exitCode = 1; }
        if (s.s1->Release() != 0) { fprintf(stderr, "FAIL: shared clipper p5 s1\n"); exitCode = 1; }
        s.s1 = NULL;
        s.clipper = NULL;
        if (s.dd7->Release() != 0) { fprintf(stderr, "FAIL: shared clipper p5 dd7\n"); exitCode = 1; }
        s.dd7 = NULL;
        DestroyWindow(hWnd);
        if (exitCode) { UnregisterClassA(windowClassName, hInstance); return 1; }
    }

    // Phase 6: clipper, s2, s1
    {
        HWND hWnd = CreateWindowExA(0, windowClassName, "p6", WS_OVERLAPPEDWINDOW,
            CW_USEDEFAULT, CW_USEDEFAULT, 64, 64, NULL, NULL, hInstance, NULL);
        Scenario s = {};
        if (hWnd == NULL || createScenario(hWnd, s) != 0) { if (hWnd) DestroyWindow(hWnd); UnregisterClassA(windowClassName, hInstance); return 1; }
        if (s.clipper->Release() != 2) { fprintf(stderr, "FAIL: shared clipper p6 clipper first\n"); exitCode = 1; }
        if (s.s2->Release() != 0) { fprintf(stderr, "FAIL: shared clipper p6 s2\n"); exitCode = 1; }
        s.s2 = NULL;
        if (s.s1->Release() != 0) { fprintf(stderr, "FAIL: shared clipper p6 s1\n"); exitCode = 1; }
        s.s1 = NULL;
        s.clipper = NULL;
        if (s.dd7->Release() != 0) { fprintf(stderr, "FAIL: shared clipper p6 dd7\n"); exitCode = 1; }
        s.dd7 = NULL;
        DestroyWindow(hWnd);
        if (exitCode) { UnregisterClassA(windowClassName, hInstance); return 1; }
    }

    UnregisterClassA(windowClassName, hInstance);
    return exitCode;
}

static DWORD WINAPI concurrentSetPaletteThread(LPVOID param)
{
    struct Data
    {
        IDirectDrawSurface7* s1;
        IDirectDrawSurface7* s2;
        IDirectDrawPalette* palette;
        int iterations;
    } *data = reinterpret_cast<Data*>(param);

    for (int i = 0; i < data->iterations; i++)
    {
        if (i & 1)
        {
            data->s1->SetPalette(data->palette);
            data->s2->SetPalette(data->palette);
        }
        else
        {
            data->s1->SetPalette(NULL);
            data->s2->SetPalette(NULL);
        }
    }
    return 0;
}

static int testConcurrentSetPalette(HMODULE hModule)
{
    if (getenv("CI") != NULL)
    {
        fprintf(stderr, "SKIP ConcurrentSetPalette (CI)\n");
        fflush(stderr);
        return 0;
    }

    DirectDrawCreateExProc createEx = reinterpret_cast<DirectDrawCreateExProc>(
        GetProcAddress(hModule, "DirectDrawCreateEx"));
    if (createEx == NULL) return 1;

    const char* const windowClassName = "DxEmuSmokeConcurrentSetPaletteWindow";
    HINSTANCE hInstance = GetModuleHandleA(NULL);
    WNDCLASSA windowClass = {};
    windowClass.lpfnWndProc = DefWindowProcA;
    windowClass.hInstance = hInstance;
    windowClass.lpszClassName = windowClassName;
    if (RegisterClassA(&windowClass) == 0) return 1;

    HWND hWnd = CreateWindowExA(0, windowClassName, "test", WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 64, 64, NULL, NULL, hInstance, NULL);
    if (hWnd == NULL)
    {
        UnregisterClassA(windowClassName, hInstance);
        return 1;
    }

    IDirectDraw7* dd7 = NULL;
    IDirectDrawSurface7* s1 = NULL;
    IDirectDrawSurface7* s2 = NULL;
    IDirectDrawPalette* palette = NULL;
    int exitCode = 1;

    do
    {
        HRESULT hResult = createEx(NULL, reinterpret_cast<LPVOID*>(&dd7), IID_IDirectDraw7, NULL);
        if (FAILED(hResult) || dd7 == NULL) break;
        dd7->SetCooperativeLevel(hWnd, DDSCL_NORMAL);

        DDSURFACEDESC2 desc = {};
        desc.dwSize = sizeof(desc);
        desc.dwFlags = DDSD_CAPS | DDSD_WIDTH | DDSD_HEIGHT | DDSD_PIXELFORMAT;
        desc.dwWidth = 16;
        desc.dwHeight = 16;
        desc.ddsCaps.dwCaps = DDSCAPS_OFFSCREENPLAIN;
        desc.ddpfPixelFormat.dwSize = sizeof(desc.ddpfPixelFormat);
        desc.ddpfPixelFormat.dwFlags = DDPF_RGB | DDPF_PALETTEINDEXED8;
        desc.ddpfPixelFormat.dwRGBBitCount = 8;

        if (FAILED(dd7->CreateSurface(&desc, &s1, NULL)) || s1 == NULL) break;
        if (FAILED(dd7->CreateSurface(&desc, &s2, NULL)) || s2 == NULL) break;
        if (FAILED(dd7->CreatePalette(DDPCAPS_8BIT, NULL, &palette, NULL)) || palette == NULL) break;

        struct Data
        {
            IDirectDrawSurface7* s1;
            IDirectDrawSurface7* s2;
            IDirectDrawPalette* palette;
            int iterations;
        } data = { s1, s2, palette, 1000 };

        HANDLE threads[4] = { NULL, NULL, NULL, NULL };
        for (int i = 0; i < 4; i++)
        {
            threads[i] = CreateThread(NULL, 0, concurrentSetPaletteThread, &data, 0, NULL);
            if (threads[i] == NULL) break;
        }

        for (int i = 0; i < 4; i++)
        {
            if (threads[i] != NULL)
            {
                WaitForSingleObject(threads[i], INFINITE);
                CloseHandle(threads[i]);
            }
        }

        // Clean up any remaining attachment.
        s1->SetPalette(NULL);
        s2->SetPalette(NULL);

        if (s2->Release() != 0) { fprintf(stderr, "FAIL: concurrent s2\n"); break; }
        s2 = NULL;
        if (s1->Release() != 0) { fprintf(stderr, "FAIL: concurrent s1\n"); break; }
        s1 = NULL;
        if (palette->Release() != 0) { fprintf(stderr, "FAIL: concurrent palette\n"); break; }
        palette = NULL;
        if (dd7->Release() != 0) { fprintf(stderr, "FAIL: concurrent dd7\n"); break; }
        dd7 = NULL;

        exitCode = 0;
    } while (false);

    if (s2 != NULL) s2->Release();
    if (s1 != NULL) s1->Release();
    if (palette != NULL) palette->Release();
    if (dd7 != NULL) dd7->Release();

    DestroyWindow(hWnd);
    UnregisterClassA(windowClassName, hInstance);
    return exitCode;
}

static DWORD WINAPI concurrentSetClipperThread(LPVOID param)
{
    struct Data
    {
        IDirectDrawSurface7* s1;
        IDirectDrawSurface7* s2;
        IDirectDrawClipper* clipper;
        int iterations;
    } *data = reinterpret_cast<Data*>(param);

    for (int i = 0; i < data->iterations; i++)
    {
        if (i & 1)
        {
            data->s1->SetClipper(data->clipper);
            data->s2->SetClipper(data->clipper);
        }
        else
        {
            data->s1->SetClipper(NULL);
            data->s2->SetClipper(NULL);
        }
    }
    return 0;
}

static int testConcurrentSetClipper(HMODULE hModule)
{
    if (getenv("CI") != NULL)
    {
        fprintf(stderr, "SKIP ConcurrentSetClipper (CI)\n");
        fflush(stderr);
        return 0;
    }

    DirectDrawCreateExProc createEx = reinterpret_cast<DirectDrawCreateExProc>(
        GetProcAddress(hModule, "DirectDrawCreateEx"));
    if (createEx == NULL) return 1;

    const char* const windowClassName = "DxEmuSmokeConcurrentSetClipperWindow";
    HINSTANCE hInstance = GetModuleHandleA(NULL);
    WNDCLASSA windowClass = {};
    windowClass.lpfnWndProc = DefWindowProcA;
    windowClass.hInstance = hInstance;
    windowClass.lpszClassName = windowClassName;
    if (RegisterClassA(&windowClass) == 0) return 1;

    HWND hWnd = CreateWindowExA(0, windowClassName, "test", WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 64, 64, NULL, NULL, hInstance, NULL);
    if (hWnd == NULL)
    {
        UnregisterClassA(windowClassName, hInstance);
        return 1;
    }

    IDirectDraw7* dd7 = NULL;
    IDirectDrawSurface7* s1 = NULL;
    IDirectDrawSurface7* s2 = NULL;
    IDirectDrawClipper* clipper = NULL;
    int exitCode = 1;

    do
    {
        HRESULT hResult = createEx(NULL, reinterpret_cast<LPVOID*>(&dd7), IID_IDirectDraw7, NULL);
        if (FAILED(hResult) || dd7 == NULL) break;
        dd7->SetCooperativeLevel(hWnd, DDSCL_NORMAL);

        DDSURFACEDESC2 desc = {};
        desc.dwSize = sizeof(desc);
        desc.dwFlags = DDSD_CAPS | DDSD_WIDTH | DDSD_HEIGHT | DDSD_PIXELFORMAT;
        desc.dwWidth = 16;
        desc.dwHeight = 16;
        desc.ddsCaps.dwCaps = DDSCAPS_OFFSCREENPLAIN;
        desc.ddpfPixelFormat.dwSize = sizeof(desc.ddpfPixelFormat);
        desc.ddpfPixelFormat.dwFlags = DDPF_RGB;
        desc.ddpfPixelFormat.dwRGBBitCount = 32;

        if (FAILED(dd7->CreateSurface(&desc, &s1, NULL)) || s1 == NULL) break;
        if (FAILED(dd7->CreateSurface(&desc, &s2, NULL)) || s2 == NULL) break;
        if (FAILED(dd7->CreateClipper(0, &clipper, NULL)) || clipper == NULL) break;

        struct Data
        {
            IDirectDrawSurface7* s1;
            IDirectDrawSurface7* s2;
            IDirectDrawClipper* clipper;
            int iterations;
        } data = { s1, s2, clipper, 1000 };

        HANDLE threads[4] = { NULL, NULL, NULL, NULL };
        for (int i = 0; i < 4; i++)
        {
            threads[i] = CreateThread(NULL, 0, concurrentSetClipperThread, &data, 0, NULL);
            if (threads[i] == NULL) break;
        }

        for (int i = 0; i < 4; i++)
        {
            if (threads[i] != NULL)
            {
                WaitForSingleObject(threads[i], INFINITE);
                CloseHandle(threads[i]);
            }
        }

        // Clean up any remaining attachment.
        s1->SetClipper(NULL);
        s2->SetClipper(NULL);

        if (s2->Release() != 0) { fprintf(stderr, "FAIL: concurrent clipper s2\n"); break; }
        s2 = NULL;
        if (s1->Release() != 0) { fprintf(stderr, "FAIL: concurrent clipper s1\n"); break; }
        s1 = NULL;
        if (clipper->Release() != 0) { fprintf(stderr, "FAIL: concurrent clipper\n"); break; }
        clipper = NULL;
        if (dd7->Release() != 0) { fprintf(stderr, "FAIL: concurrent clipper dd7\n"); break; }
        dd7 = NULL;

        exitCode = 0;
    } while (false);

    if (s2 != NULL) s2->Release();
    if (s1 != NULL) s1->Release();
    if (clipper != NULL) clipper->Release();
    if (dd7 != NULL) dd7->Release();

    DestroyWindow(hWnd);
    UnregisterClassA(windowClassName, hInstance);
    return exitCode;
}

static DWORD WINAPI concurrentPaletteWorker(LPVOID param)
{
    struct Data
    {
        IDirectDrawSurface7* surface;
        IDirectDrawPalette* palette;
        int iterations;
    } *data = reinterpret_cast<Data*>(param);

    for (int i = 0; i < data->iterations; i++)
    {
        if (i & 1)
            data->surface->SetPalette(data->palette);
        else
            data->surface->SetPalette(NULL);
    }
    return 0;
}

static DWORD WINAPI concurrentClipperWorker(LPVOID param)
{
    struct Data
    {
        IDirectDrawSurface7* surface;
        IDirectDrawClipper* clipper;
        int iterations;
    } *data = reinterpret_cast<Data*>(param);

    for (int i = 0; i < data->iterations; i++)
    {
        if (i & 1)
            data->surface->SetClipper(data->clipper);
        else
            data->surface->SetClipper(NULL);
    }
    return 0;
}

static DWORD WINAPI concurrentSurfaceReleaseWorker(LPVOID param)
{
    IDirectDrawSurface7* surface = reinterpret_cast<IDirectDrawSurface7*>(param);
    surface->Release();
    return 0;
}

static int testConcurrentSetPaletteAndRelease(HMODULE hModule)
{
    if (getenv("CI") != NULL)
    {
        fprintf(stderr, "SKIP ConcurrentSetPaletteAndRelease (CI)\n");
        fflush(stderr);
        return 0;
    }

    DirectDrawCreateExProc createEx = reinterpret_cast<DirectDrawCreateExProc>(
        GetProcAddress(hModule, "DirectDrawCreateEx"));
    if (createEx == NULL) return 1;

    const char* const windowClassName = "DxEmuSmokeConcurrentPaletteReleaseWindow";
    HINSTANCE hInstance = GetModuleHandleA(NULL);
    WNDCLASSA windowClass = {};
    windowClass.lpfnWndProc = DefWindowProcA;
    windowClass.hInstance = hInstance;
    windowClass.lpszClassName = windowClassName;
    if (RegisterClassA(&windowClass) == 0) return 1;

    HWND hWnd = CreateWindowExA(0, windowClassName, "test", WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 64, 64, NULL, NULL, hInstance, NULL);
    if (hWnd == NULL)
    {
        UnregisterClassA(windowClassName, hInstance);
        return 1;
    }

    IDirectDraw7* dd7 = NULL;
    IDirectDrawSurface7* surfaces[4] = { NULL, NULL, NULL, NULL };
    IDirectDrawPalette* palette = NULL;
    int exitCode = 1;

    do
    {
        HRESULT hResult = createEx(NULL, reinterpret_cast<LPVOID*>(&dd7), IID_IDirectDraw7, NULL);
        if (FAILED(hResult) || dd7 == NULL) break;
        dd7->SetCooperativeLevel(hWnd, DDSCL_NORMAL);

        DDSURFACEDESC2 desc = {};
        desc.dwSize = sizeof(desc);
        desc.dwFlags = DDSD_CAPS | DDSD_WIDTH | DDSD_HEIGHT | DDSD_PIXELFORMAT;
        desc.dwWidth = 16;
        desc.dwHeight = 16;
        desc.ddsCaps.dwCaps = DDSCAPS_OFFSCREENPLAIN;
        desc.ddpfPixelFormat.dwSize = sizeof(desc.ddpfPixelFormat);
        desc.ddpfPixelFormat.dwFlags = DDPF_RGB | DDPF_PALETTEINDEXED8;
        desc.ddpfPixelFormat.dwRGBBitCount = 8;

        bool created = true;
        for (int i = 0; i < 4; ++i)
        {
            if (FAILED(dd7->CreateSurface(&desc, &surfaces[i], NULL)) || surfaces[i] == NULL)
            {
                created = false;
                break;
            }
        }
        if (!created) break;
        if (FAILED(dd7->CreatePalette(DDPCAPS_8BIT, NULL, &palette, NULL)) || palette == NULL) break;

        bool attached = true;
        for (int i = 0; i < 4; ++i)
        {
            if (FAILED(surfaces[i]->SetPalette(palette)))
            {
                attached = false;
                break;
            }
        }
        if (!attached) break;

        struct WorkerData
        {
            IDirectDrawSurface7* surface;
            IDirectDrawPalette* palette;
            int iterations;
        } data[4];

        HANDLE workers[4] = { NULL, NULL, NULL, NULL };
        for (int i = 0; i < 4; ++i)
        {
            data[i].surface = surfaces[i];
            data[i].palette = palette;
            data[i].iterations = 200;
            workers[i] = CreateThread(NULL, 0, concurrentPaletteWorker, &data[i], 0, NULL);
            if (workers[i] == NULL) break;
        }
        for (int i = 0; i < 4; ++i)
        {
            if (workers[i] != NULL)
            {
                WaitForSingleObject(workers[i], INFINITE);
                CloseHandle(workers[i]);
            }
        }

        // Release all surfaces concurrently; each removes one palette attachment.
        HANDLE releasers[4] = { NULL, NULL, NULL, NULL };
        for (int i = 0; i < 4; ++i)
        {
            releasers[i] = CreateThread(NULL, 0, concurrentSurfaceReleaseWorker, surfaces[i], 0, NULL);
            if (releasers[i] != NULL)
                surfaces[i] = NULL;
        }
        for (int i = 0; i < 4; ++i)
        {
            if (releasers[i] != NULL)
            {
                WaitForSingleObject(releasers[i], INFINITE);
                CloseHandle(releasers[i]);
            }
        }

        if (palette == NULL || palette->Release() != 0)
            break;
        palette = NULL;
        if (dd7->Release() != 0) break;
        dd7 = NULL;

        exitCode = 0;
    } while (false);

    for (int i = 0; i < 4; ++i)
    {
        if (surfaces[i] != NULL) surfaces[i]->Release();
    }
    if (palette != NULL) palette->Release();
    if (dd7 != NULL) dd7->Release();

    DestroyWindow(hWnd);
    UnregisterClassA(windowClassName, hInstance);
    return exitCode;
}

static int testConcurrentSetClipperAndRelease(HMODULE hModule)
{
    if (getenv("CI") != NULL)
    {
        fprintf(stderr, "SKIP ConcurrentSetClipperAndRelease (CI)\n");
        fflush(stderr);
        return 0;
    }

    DirectDrawCreateExProc createEx = reinterpret_cast<DirectDrawCreateExProc>(
        GetProcAddress(hModule, "DirectDrawCreateEx"));
    if (createEx == NULL) return 1;

    const char* const windowClassName = "DxEmuSmokeConcurrentClipperReleaseWindow";
    HINSTANCE hInstance = GetModuleHandleA(NULL);
    WNDCLASSA windowClass = {};
    windowClass.lpfnWndProc = DefWindowProcA;
    windowClass.hInstance = hInstance;
    windowClass.lpszClassName = windowClassName;
    if (RegisterClassA(&windowClass) == 0) return 1;

    HWND hWnd = CreateWindowExA(0, windowClassName, "test", WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 64, 64, NULL, NULL, hInstance, NULL);
    if (hWnd == NULL)
    {
        UnregisterClassA(windowClassName, hInstance);
        return 1;
    }

    IDirectDraw7* dd7 = NULL;
    IDirectDrawSurface7* surfaces[4] = { NULL, NULL, NULL, NULL };
    IDirectDrawClipper* clipper = NULL;
    int exitCode = 1;

    do
    {
        HRESULT hResult = createEx(NULL, reinterpret_cast<LPVOID*>(&dd7), IID_IDirectDraw7, NULL);
        if (FAILED(hResult) || dd7 == NULL) break;
        dd7->SetCooperativeLevel(hWnd, DDSCL_NORMAL);

        DDSURFACEDESC2 desc = {};
        desc.dwSize = sizeof(desc);
        desc.dwFlags = DDSD_CAPS | DDSD_WIDTH | DDSD_HEIGHT | DDSD_PIXELFORMAT;
        desc.dwWidth = 16;
        desc.dwHeight = 16;
        desc.ddsCaps.dwCaps = DDSCAPS_OFFSCREENPLAIN;
        desc.ddpfPixelFormat.dwSize = sizeof(desc.ddpfPixelFormat);
        desc.ddpfPixelFormat.dwFlags = DDPF_RGB;
        desc.ddpfPixelFormat.dwRGBBitCount = 32;

        bool created = true;
        for (int i = 0; i < 4; ++i)
        {
            if (FAILED(dd7->CreateSurface(&desc, &surfaces[i], NULL)) || surfaces[i] == NULL)
            {
                created = false;
                break;
            }
        }
        if (!created) break;
        if (FAILED(dd7->CreateClipper(0, &clipper, NULL)) || clipper == NULL) break;

        bool attached = true;
        for (int i = 0; i < 4; ++i)
        {
            if (FAILED(surfaces[i]->SetClipper(clipper)))
            {
                attached = false;
                break;
            }
        }
        if (!attached) break;

        struct WorkerData
        {
            IDirectDrawSurface7* surface;
            IDirectDrawClipper* clipper;
            int iterations;
        } data[4];

        HANDLE workers[4] = { NULL, NULL, NULL, NULL };
        for (int i = 0; i < 4; ++i)
        {
            data[i].surface = surfaces[i];
            data[i].clipper = clipper;
            data[i].iterations = 200;
            workers[i] = CreateThread(NULL, 0, concurrentClipperWorker, &data[i], 0, NULL);
            if (workers[i] == NULL) break;
        }
        for (int i = 0; i < 4; ++i)
        {
            if (workers[i] != NULL)
            {
                WaitForSingleObject(workers[i], INFINITE);
                CloseHandle(workers[i]);
            }
        }

        // Release all surfaces concurrently; each removes one clipper attachment.
        HANDLE releasers[4] = { NULL, NULL, NULL, NULL };
        for (int i = 0; i < 4; ++i)
        {
            releasers[i] = CreateThread(NULL, 0, concurrentSurfaceReleaseWorker, surfaces[i], 0, NULL);
            if (releasers[i] != NULL)
                surfaces[i] = NULL;
        }
        for (int i = 0; i < 4; ++i)
        {
            if (releasers[i] != NULL)
            {
                WaitForSingleObject(releasers[i], INFINITE);
                CloseHandle(releasers[i]);
            }
        }

        if (clipper == NULL || clipper->Release() != 0)
            break;
        clipper = NULL;
        if (dd7->Release() != 0) break;
        dd7 = NULL;

        exitCode = 0;
    } while (false);

    for (int i = 0; i < 4; ++i)
    {
        if (surfaces[i] != NULL) surfaces[i]->Release();
    }
    if (clipper != NULL) clipper->Release();
    if (dd7 != NULL) dd7->Release();

    DestroyWindow(hWnd);
    UnregisterClassA(windowClassName, hInstance);
    return exitCode;
}

static int testStressSharedPaletteClipper(HMODULE hModule)
{
    if (getenv("CI") != NULL)
    {
        fprintf(stderr, "SKIP StressSharedPaletteClipper (CI)\n");
        fflush(stderr);
        return 0;
    }

    DirectDrawCreateExProc createEx = reinterpret_cast<DirectDrawCreateExProc>(
        GetProcAddress(hModule, "DirectDrawCreateEx"));
    if (createEx == NULL) return 1;

    HINSTANCE hInstance = GetModuleHandleA(NULL);

    srand(12345);
    for (int iteration = 0; iteration < 200; ++iteration)
    {
        const char* const windowClassName = "DxEmuSmokeStressSharedWindow";
        WNDCLASSA windowClass = {};
        windowClass.lpfnWndProc = DefWindowProcA;
        windowClass.hInstance = hInstance;
        windowClass.lpszClassName = windowClassName;
        if (RegisterClassA(&windowClass) == 0) return 1;

        HWND hWnd = CreateWindowExA(0, windowClassName, "stress", WS_OVERLAPPEDWINDOW,
            CW_USEDEFAULT, CW_USEDEFAULT, 64, 64, NULL, NULL, hInstance, NULL);
        if (hWnd == NULL)
        {
            UnregisterClassA(windowClassName, hInstance);
            return 1;
        }

#define CLEANUP_RETURN() do { if (s1 != NULL) s1->Release(); if (s2 != NULL) s2->Release(); if (palette != NULL) palette->Release(); if (clipper != NULL) clipper->Release(); if (dd7 != NULL) dd7->Release(); DestroyWindow(hWnd); UnregisterClassA(windowClassName, hInstance); return 1; } while (0)

        IDirectDraw7* dd7 = NULL;
        IDirectDrawSurface7* s1 = NULL;
        IDirectDrawSurface7* s2 = NULL;
        int s1Released = 0;
        int s2Released = 0;
        IDirectDrawPalette* palette = NULL;
        IDirectDrawClipper* clipper = NULL;

        HRESULT hResult = createEx(NULL, reinterpret_cast<LPVOID*>(&dd7), IID_IDirectDraw7, NULL);
        if (FAILED(hResult) || dd7 == NULL)
        {
            CLEANUP_RETURN();
        }
        dd7->SetCooperativeLevel(hWnd, DDSCL_NORMAL);

        DDSURFACEDESC2 desc = {};
        desc.dwSize = sizeof(desc);
        desc.dwFlags = DDSD_CAPS | DDSD_WIDTH | DDSD_HEIGHT | DDSD_PIXELFORMAT;
        desc.dwWidth = 16;
        desc.dwHeight = 16;
        desc.ddsCaps.dwCaps = DDSCAPS_OFFSCREENPLAIN;
        desc.ddpfPixelFormat.dwSize = sizeof(desc.ddpfPixelFormat);
        desc.ddpfPixelFormat.dwFlags = DDPF_RGB | DDPF_PALETTEINDEXED8;
        desc.ddpfPixelFormat.dwRGBBitCount = 8;

        if (FAILED(dd7->CreateSurface(&desc, &s1, NULL)) || s1 == NULL)
        {
            CLEANUP_RETURN();
        }
        if (FAILED(dd7->CreateSurface(&desc, &s2, NULL)) || s2 == NULL)
        {
            CLEANUP_RETURN();
        }
        if (FAILED(dd7->CreatePalette(DDPCAPS_8BIT, NULL, &palette, NULL)) || palette == NULL)
        {
            CLEANUP_RETURN();
        }
        if (FAILED(dd7->CreateClipper(0, &clipper, NULL)) || clipper == NULL)
        {
            CLEANUP_RETURN();
        }

        if (FAILED(s1->SetPalette(palette)) || FAILED(s2->SetPalette(palette)) ||
            FAILED(s1->SetClipper(clipper)) || FAILED(s2->SetClipper(clipper)))
        {
            CLEANUP_RETURN();
        }

        int order[4] = { 0, 1, 2, 3 };
        for (int i = 0; i < 4; ++i)
        {
            int j = i + (rand() % (4 - i));
            int tmp = order[i];
            order[i] = order[j];
            order[j] = tmp;
        }

        for (int i = 0; i < 4; ++i)
        {
            switch (order[i])
            {
            case 0:
                if (s1 != NULL)
                {
                    if (s1->Release() != 0)
                    {
                        CLEANUP_RETURN();
                    }
                    s1 = NULL;
                    s1Released = 1;
                }
                break;
            case 1:
                if (s2 != NULL)
                {
                    if (s2->Release() != 0)
                    {
                        CLEANUP_RETURN();
                    }
                    s2 = NULL;
                    s2Released = 1;
                }
                break;
            case 2:
                if (palette != NULL)
                {
                    int remaining = (1 - s1Released) + (1 - s2Released);
                    if (palette->Release() != (ULONG)remaining)
                    {
                        fprintf(stderr, "FAIL: stress palette refcount\n");
                        CLEANUP_RETURN();
                    }
                    palette = NULL;
                }
                break;
            case 3:
                if (clipper != NULL)
                {
                    int remaining = (1 - s1Released) + (1 - s2Released);
                    if (clipper->Release() != (ULONG)remaining)
                    {
                        fprintf(stderr, "FAIL: stress clipper refcount\n");
                        CLEANUP_RETURN();
                    }
                    clipper = NULL;
                }
                break;
            }
        }

        if (dd7 != NULL)
        {
            if (dd7->Release() != 0)
            {
                CLEANUP_RETURN();
            }
            dd7 = NULL;
        }

        DestroyWindow(hWnd);
        UnregisterClassA(windowClassName, hInstance);

        continue;
    }

    return 0;
}

static int g_windowReuseMessageCount = 0;

static LRESULT CALLBACK windowReuseWndProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
    if (uMsg == WM_APP + 1)
    {
        g_windowReuseMessageCount++;
        return 0;
    }
    return DefWindowProcA(hWnd, uMsg, wParam, lParam);
}

static int testWindowReuseAcrossDirectDrawInstances(HMODULE hModule)
{
    if (getenv("CI") != NULL)
    {
        fprintf(stderr, "SKIP WindowReuseAcrossDirectDrawInstances (CI)\n");
        fflush(stderr);
        return 0;
    }

    DirectDrawCreateExProc createEx = reinterpret_cast<DirectDrawCreateExProc>(
        GetProcAddress(hModule, "DirectDrawCreateEx"));
    if (createEx == NULL) return 1;

    const char* const windowClassName = "DxEmuSmokeWindowReuseWindow";
    HINSTANCE hInstance = GetModuleHandleA(NULL);
    WNDCLASSA windowClass = {};
    windowClass.lpfnWndProc = windowReuseWndProc;
    windowClass.hInstance = hInstance;
    windowClass.lpszClassName = windowClassName;
    if (RegisterClassA(&windowClass) == 0) return 1;

    HWND hWnd = CreateWindowExA(0, windowClassName, "reuse", WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 64, 64, NULL, NULL, hInstance, NULL);
    if (hWnd == NULL) { UnregisterClassA(windowClassName, hInstance); return 1; }

    int exitCode = 0;
    for (int attempt = 0; attempt < 20 && exitCode == 0; attempt++)
    {
        const int scenario = attempt % 5;
        IDirectDraw7* dd7 = NULL;
        IDirectDrawSurface7* surface = NULL;
        IDirectDrawPalette* palette = NULL;

        if (FAILED(createEx(NULL, reinterpret_cast<LPVOID*>(&dd7), IID_IDirectDraw7, NULL)) || dd7 == NULL)
        {
            fprintf(stderr, "FAIL reuse attempt %d createEx\n", attempt);
            exitCode = 1;
            break;
        }
        dd7->SetCooperativeLevel(hWnd, DDSCL_NORMAL);

        auto checkHostMessage = [&](const char* label)
        {
            int before = g_windowReuseMessageCount;
            SendMessageA(hWnd, WM_APP + 1, 0, 0);
            if (g_windowReuseMessageCount != before + 1)
            {
                fprintf(stderr, "FAIL reuse attempt %d scenario %d %s message\n", attempt, scenario, label);
                exitCode = 1;
            }
        };

        auto checkProperty = [&](bool expectedPresent, const char* label)
        {
            if ((GetPropA(hWnd, "DxEmuOriginalWndProc") != NULL) != expectedPresent)
            {
                fprintf(stderr, "FAIL reuse attempt %d scenario %d %s property\n", attempt, scenario, label);
                exitCode = 1;
            }
        };

        DDSURFACEDESC2 desc = {};
        desc.dwSize = sizeof(desc);
        desc.dwFlags = DDSD_CAPS | DDSD_WIDTH | DDSD_HEIGHT | DDSD_PIXELFORMAT;
        desc.dwWidth = 16;
        desc.dwHeight = 16;
        desc.ddsCaps.dwCaps = DDSCAPS_OFFSCREENPLAIN;
        desc.ddpfPixelFormat.dwSize = sizeof(desc.ddpfPixelFormat);
        desc.ddpfPixelFormat.dwFlags = DDPF_RGB | DDPF_PALETTEINDEXED8;
        desc.ddpfPixelFormat.dwRGBBitCount = 8;

        switch (scenario)
        {
        case 0:
            // Full lifecycle: surface, palette, attached palette, normal release.
            if (FAILED(dd7->CreateSurface(&desc, &surface, NULL)) || surface == NULL)
            {
                fprintf(stderr, "FAIL reuse attempt %d CreateSurface\n", attempt);
                exitCode = 1;
            }
            if (exitCode == 0 && (FAILED(dd7->CreatePalette(DDPCAPS_8BIT, NULL, &palette, NULL)) || palette == NULL))
            {
                fprintf(stderr, "FAIL reuse attempt %d CreatePalette\n", attempt);
                exitCode = 1;
            }
            if (exitCode == 0 && FAILED(surface->SetPalette(palette)))
            {
                fprintf(stderr, "FAIL reuse attempt %d SetPalette\n", attempt);
                exitCode = 1;
            }
            if (exitCode == 0)
            {
                checkProperty(true, "active");
                checkHostMessage("active");
            }
            if (palette != NULL)
            {
                if (palette->Release() != 1)
                {
                    fprintf(stderr, "FAIL reuse attempt %d palette release\n", attempt);
                    exitCode = 1;
                }
                palette = NULL;
            }
            if (surface != NULL)
            {
                if (surface->Release() != 0)
                {
                    fprintf(stderr, "FAIL reuse attempt %d surface release\n", attempt);
                    exitCode = 1;
                }
                surface = NULL;
            }
            if (dd7 != NULL)
            {
                if (dd7->Release() != 0)
                {
                    fprintf(stderr, "FAIL reuse attempt %d dd7 release\n", attempt);
                    exitCode = 1;
                }
                dd7 = NULL;
            }
            if (exitCode == 0)
            {
                checkProperty(false, "restored");
                checkHostMessage("restored");
            }
            break;

        case 1:
            // Failure before subclassing: invalid calls must not install the subclass.
            if (SUCCEEDED(dd7->CreateSurface(&desc, NULL, NULL)) ||
                SUCCEEDED(dd7->CreateClipper(0, NULL, NULL)))
            {
                fprintf(stderr, "FAIL reuse attempt %d expected failure\n", attempt);
                exitCode = 1;
            }
            if (exitCode == 0)
            {
                checkProperty(false, "failed");
                checkHostMessage("failed");
            }
            if (dd7->Release() != 0)
            {
                fprintf(stderr, "FAIL reuse attempt %d failed dd7 release\n", attempt);
                exitCode = 1;
            }
            dd7 = NULL;
            if (exitCode == 0)
            {
                checkProperty(false, "after failed release");
                checkHostMessage("after failed release");
            }
            break;

        case 2:
            // Failure after subclassing, then early surface release before DirectDraw release.
            if (FAILED(dd7->CreateSurface(&desc, &surface, NULL)) || surface == NULL)
            {
                fprintf(stderr, "FAIL reuse attempt %d CreateSurface\n", attempt);
                exitCode = 1;
                break;
            }
            if (SUCCEEDED(dd7->CreateSurface(&desc, NULL, NULL)))
            {
                fprintf(stderr, "FAIL reuse attempt %d expected active failure\n", attempt);
                exitCode = 1;
            }
            if (exitCode == 0)
            {
                checkProperty(true, "active failure");
                checkHostMessage("active failure");
            }
            if (surface->Release() != 0)
            {
                fprintf(stderr, "FAIL reuse attempt %d early surface release\n", attempt);
                exitCode = 1;
            }
            surface = NULL;
            if (exitCode == 0)
            {
                checkProperty(true, "surface released");
                checkHostMessage("surface released");
            }
            if (dd7->Release() != 0)
            {
                fprintf(stderr, "FAIL reuse attempt %d dd7 release\n", attempt);
                exitCode = 1;
            }
            dd7 = NULL;
            if (exitCode == 0)
            {
                checkProperty(false, "restored");
                checkHostMessage("restored");
            }
            break;

        case 3:
            // Early DirectDraw user-reference release; the surface keeps DirectDraw alive.
            if (FAILED(dd7->CreateSurface(&desc, &surface, NULL)) || surface == NULL)
            {
                fprintf(stderr, "FAIL reuse attempt %d CreateSurface\n", attempt);
                exitCode = 1;
                break;
            }
            if (exitCode == 0)
            {
                checkProperty(true, "active");
                checkHostMessage("active");
            }
            if (dd7->Release() != 1)
            {
                fprintf(stderr, "FAIL reuse attempt %d early dd7 release\n", attempt);
                exitCode = 1;
            }
            dd7 = NULL;
            if (exitCode == 0)
            {
                checkProperty(true, "dd7 released");
                checkHostMessage("dd7 released");
            }
            if (surface != NULL)
            {
                if (surface->Release() != 0)
                {
                    fprintf(stderr, "FAIL reuse attempt %d surface release\n", attempt);
                    exitCode = 1;
                }
                surface = NULL;
            }
            if (exitCode == 0)
            {
                checkProperty(false, "restored");
                checkHostMessage("restored");
            }
            break;

        case 4:
            // Early palette release before surface and DirectDraw release.
            if (FAILED(dd7->CreateSurface(&desc, &surface, NULL)) || surface == NULL)
            {
                fprintf(stderr, "FAIL reuse attempt %d CreateSurface\n", attempt);
                exitCode = 1;
                break;
            }
            if (FAILED(dd7->CreatePalette(DDPCAPS_8BIT, NULL, &palette, NULL)) || palette == NULL)
            {
                fprintf(stderr, "FAIL reuse attempt %d CreatePalette\n", attempt);
                exitCode = 1;
                break;
            }
            if (palette->Release() != 0)
            {
                fprintf(stderr, "FAIL reuse attempt %d early palette release\n", attempt);
                exitCode = 1;
            }
            palette = NULL;
            if (exitCode == 0)
            {
                checkProperty(true, "palette released");
                checkHostMessage("palette released");
            }
            if (surface != NULL)
            {
                if (surface->Release() != 0)
                {
                    fprintf(stderr, "FAIL reuse attempt %d early surface release\n", attempt);
                    exitCode = 1;
                }
                surface = NULL;
            }
            if (exitCode == 0)
            {
                checkProperty(true, "surface released");
                checkHostMessage("surface released");
            }
            if (dd7 != NULL)
            {
                if (dd7->Release() != 0)
                {
                    fprintf(stderr, "FAIL reuse attempt %d dd7 release\n", attempt);
                    exitCode = 1;
                }
                dd7 = NULL;
            }
            if (exitCode == 0)
            {
                checkProperty(false, "restored");
                checkHostMessage("restored");
            }
            break;
        }

        if (palette != NULL) palette->Release();
        if (surface != NULL) surface->Release();
        if (dd7 != NULL) dd7->Release();
    }

    DestroyWindow(hWnd);
    UnregisterClassA(windowClassName, hInstance);
    return exitCode;
}

static int testWindowDestroyedBeforeDirectDrawRelease(HMODULE hModule)
{
    if (getenv("CI") != NULL)
    {
        fprintf(stderr, "SKIP WindowDestroyedBeforeDirectDrawRelease (CI)\n");
        fflush(stderr);
        return 0;
    }

    DirectDrawCreateExProc createEx = reinterpret_cast<DirectDrawCreateExProc>(
        GetProcAddress(hModule, "DirectDrawCreateEx"));
    if (createEx == NULL) return 1;

    const char* const windowClassName = "DxEmuSmokeWindowDestroyBeforeReleaseWindow";
    HINSTANCE hInstance = GetModuleHandleA(NULL);
    WNDCLASSA windowClass = {};
    windowClass.lpfnWndProc = windowReuseWndProc;
    windowClass.hInstance = hInstance;
    windowClass.lpszClassName = windowClassName;
    if (RegisterClassA(&windowClass) == 0) return 1;

    HWND hWnd = CreateWindowExA(0, windowClassName, "destroy", WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 64, 64, NULL, NULL, hInstance, NULL);
    if (hWnd == NULL) { UnregisterClassA(windowClassName, hInstance); return 1; }

    int exitCode = 0;
    IDirectDraw7* dd7 = NULL;
    IDirectDrawSurface7* surface = NULL;

    if (FAILED(createEx(NULL, reinterpret_cast<LPVOID*>(&dd7), IID_IDirectDraw7, NULL)) || dd7 == NULL)
    {
        fprintf(stderr, "FAIL destroy-order createEx\n");
        exitCode = 1;
    }
    else
    {
        dd7->SetCooperativeLevel(hWnd, DDSCL_NORMAL);

        DDSURFACEDESC2 desc = {};
        desc.dwSize = sizeof(desc);
        desc.dwFlags = DDSD_CAPS | DDSD_WIDTH | DDSD_HEIGHT | DDSD_PIXELFORMAT;
        desc.dwWidth = 16;
        desc.dwHeight = 16;
        desc.ddsCaps.dwCaps = DDSCAPS_OFFSCREENPLAIN;
        desc.ddpfPixelFormat.dwSize = sizeof(desc.ddpfPixelFormat);
        desc.ddpfPixelFormat.dwFlags = DDPF_RGB;
        desc.ddpfPixelFormat.dwRGBBitCount = 32;

        if (FAILED(dd7->CreateSurface(&desc, &surface, NULL)) || surface == NULL)
        {
            fprintf(stderr, "FAIL destroy-order CreateSurface\n");
            exitCode = 1;
        }
        else if (GetPropA(hWnd, "DxEmuOriginalWndProc") == NULL)
        {
            fprintf(stderr, "FAIL destroy-order window property missing\n");
            exitCode = 1;
        }
    }

    if (surface != NULL)
    {
        if (surface->Release() != 0)
        {
            fprintf(stderr, "FAIL destroy-order surface release\n");
            exitCode = 1;
        }
        surface = NULL;
    }

    if (DestroyWindow(hWnd) == 0)
    {
        fprintf(stderr, "FAIL destroy-order DestroyWindow\n");
        exitCode = 1;
    }

    if (GetPropA(hWnd, "DxEmuOriginalWndProc") != NULL)
    {
        fprintf(stderr, "FAIL destroy-order window property still present\n");
        exitCode = 1;
    }

    if (dd7 != NULL && dd7->Release() != 0)
    {
        fprintf(stderr, "FAIL destroy-order dd7 release\n");
        exitCode = 1;
    }

    UnregisterClassA(windowClassName, hInstance);
    return exitCode;
}

static int testDirectDrawReleaseBeforeSurface(HMODULE hModule)
{
    if (getenv("CI") != NULL)
    {
        fprintf(stderr, "SKIP DirectDrawReleaseBeforeSurface (CI)\n");
        fflush(stderr);
        return 0;
    }

    DirectDrawCreateExProc createEx = reinterpret_cast<DirectDrawCreateExProc>(
        GetProcAddress(hModule, "DirectDrawCreateEx"));
    if (createEx == NULL) return 1;

    const char* const windowClassName = "DxEmuSmokeDirectDrawReleaseBeforeSurfaceWindow";
    HINSTANCE hInstance = GetModuleHandleA(NULL);
    WNDCLASSA windowClass = {};
    windowClass.lpfnWndProc = DefWindowProcA;
    windowClass.hInstance = hInstance;
    windowClass.lpszClassName = windowClassName;
    if (RegisterClassA(&windowClass) == 0) return 1;

    HWND hWnd = CreateWindowExA(0, windowClassName, "test", WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 64, 64, NULL, NULL, hInstance, NULL);
    if (hWnd == NULL) { UnregisterClassA(windowClassName, hInstance); return 1; }

    IDirectDraw7* dd7 = NULL;
    IDirectDrawSurface7* surface = NULL;
    int exitCode = 1;

    do
    {
        if (FAILED(createEx(NULL, reinterpret_cast<LPVOID*>(&dd7), IID_IDirectDraw7, NULL)) || dd7 == NULL)
            break;
        dd7->SetCooperativeLevel(hWnd, DDSCL_NORMAL);

        DDSURFACEDESC2 desc = {};
        desc.dwSize = sizeof(desc);
        desc.dwFlags = DDSD_CAPS | DDSD_WIDTH | DDSD_HEIGHT | DDSD_PIXELFORMAT;
        desc.dwWidth = 16;
        desc.dwHeight = 16;
        desc.ddsCaps.dwCaps = DDSCAPS_OFFSCREENPLAIN;
        desc.ddpfPixelFormat.dwSize = sizeof(desc.ddpfPixelFormat);
        desc.ddpfPixelFormat.dwFlags = DDPF_RGB;
        desc.ddpfPixelFormat.dwRGBBitCount = 32;

        if (FAILED(dd7->CreateSurface(&desc, &surface, NULL)) || surface == NULL)
            break;

        // Release the caller's DirectDraw reference first. The surface must keep DirectDraw alive.
        if (dd7->Release() != 1)
            break;
        dd7 = NULL;

        if (GetPropA(hWnd, "DxEmuOriginalWndProc") == NULL)
            break;

        LPVOID ddInterface = NULL;
        if (FAILED(surface->GetDDInterface(&ddInterface)) || ddInterface == NULL)
            break;
        IDirectDraw7* surfaceDD7 = reinterpret_cast<IDirectDraw7*>(ddInterface);
        if (surfaceDD7->Release() != 1)
            break;

        if (surface->Release() != 0)
            break;
        surface = NULL;

        if (GetPropA(hWnd, "DxEmuOriginalWndProc") != NULL)
            break;

        exitCode = 0;
    } while (false);

    if (surface != NULL) surface->Release();
    if (dd7 != NULL) dd7->Release();

    DestroyWindow(hWnd);
    UnregisterClassA(windowClassName, hInstance);
    return exitCode;
}

static int testSurfaceInitializeExisting(HMODULE hModule)
{
    if (getenv("CI") != NULL)
    {
        fprintf(stderr, "SKIP SurfaceInitializeExisting (CI)\n");
        fflush(stderr);
        return 0;
    }

    DirectDrawCreateExProc createEx = reinterpret_cast<DirectDrawCreateExProc>(
        GetProcAddress(hModule, "DirectDrawCreateEx"));
    if (createEx == NULL) return 1;

    const char* const windowClassName = "DxEmuSmokeSurfaceInitializeExistingWindow";
    HINSTANCE hInstance = GetModuleHandleA(NULL);
    WNDCLASSA windowClass = {};
    windowClass.lpfnWndProc = DefWindowProcA;
    windowClass.hInstance = hInstance;
    windowClass.lpszClassName = windowClassName;
    if (RegisterClassA(&windowClass) == 0) return 1;

    HWND hWnd = CreateWindowExA(0, windowClassName, "test", WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 64, 64, NULL, NULL, hInstance, NULL);
    if (hWnd == NULL) { UnregisterClassA(windowClassName, hInstance); return 1; }

    IDirectDraw7* dd7 = NULL;
    IDirectDrawSurface7* surface = NULL;
    int exitCode = 1;

    do
    {
        if (FAILED(createEx(NULL, reinterpret_cast<LPVOID*>(&dd7), IID_IDirectDraw7, NULL)) || dd7 == NULL)
            break;
        dd7->SetCooperativeLevel(hWnd, DDSCL_NORMAL);

        DDSURFACEDESC2 desc = {};
        desc.dwSize = sizeof(desc);
        desc.dwFlags = DDSD_CAPS | DDSD_WIDTH | DDSD_HEIGHT | DDSD_PIXELFORMAT;
        desc.dwWidth = 16;
        desc.dwHeight = 16;
        desc.ddsCaps.dwCaps = DDSCAPS_OFFSCREENPLAIN;
        desc.ddpfPixelFormat.dwSize = sizeof(desc.ddpfPixelFormat);
        desc.ddpfPixelFormat.dwFlags = DDPF_RGB;
        desc.ddpfPixelFormat.dwRGBBitCount = 32;

        if (FAILED(dd7->CreateSurface(&desc, &surface, NULL)) || surface == NULL)
            break;

        // An initialized surface cannot be initialized again.
        if (surface->Initialize(reinterpret_cast<LPDIRECTDRAW>(dd7), &desc) != DDERR_ALREADYINITIALIZED)
            break;

        // Releasing the caller's reference leaves DirectDraw alive for the surface.
        // A failed reinitialization must not add or remove a DirectDraw reference.
        ULONG remaining = dd7->Release();
        dd7 = NULL;
        if (remaining != 1)
            break;
        if (GetPropA(hWnd, "DxEmuOriginalWndProc") == NULL)
            break;

        // Releasing the surface destroys DirectDraw and removes the window hook.
        if (surface->Release() != 0)
            break;
        surface = NULL;
        if (GetPropA(hWnd, "DxEmuOriginalWndProc") != NULL)
            break;

        exitCode = 0;
    } while (false);

    if (surface != NULL) surface->Release();
    if (dd7 != NULL) dd7->Release();

    DestroyWindow(hWnd);
    UnregisterClassA(windowClassName, hInstance);
    return exitCode;
}

static const char* const s_requiredExports[] = {
    "AcquireDDThreadLock",
    "D3DParseUnknownCommand",
    "DirectDrawCreate",
    "DirectDrawCreateClipper",
    "DirectDrawCreateEx",
    "DirectDrawEnumerateA",
    "DirectDrawEnumerateExA",
    "DirectDrawEnumerateExW",
    "DirectDrawEnumerateW",
    "DllCanUnloadNow",
    "DllGetClassObject",
    "ReleaseDDThreadLock",
};

static int testSurfaceWrapperLifecycle(HMODULE hModule)
{
    if (getenv("CI") != NULL)
    {
        fprintf(stderr, "SKIP SurfaceWrapperLifecycle (CI)\n");
        fflush(stderr);
        return 0;
    }

    DirectDrawCreateExProc createEx = reinterpret_cast<DirectDrawCreateExProc>(
        GetProcAddress(hModule, "DirectDrawCreateEx"));
    if (createEx == NULL) return 1;

    const char* const windowClassName = "DxEmuSmokeSurfaceWrapperWindow";
    HINSTANCE hInstance = GetModuleHandleA(NULL);
    WNDCLASSA windowClass = {};
    windowClass.lpfnWndProc = DefWindowProcA;
    windowClass.hInstance = hInstance;
    windowClass.lpszClassName = windowClassName;
    if (RegisterClassA(&windowClass) == 0) return 1;

    HWND hWnd = CreateWindowExA(0, windowClassName, "test", WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 64, 64, NULL, NULL, hInstance, NULL);
    if (hWnd == NULL) { UnregisterClassA(windowClassName, hInstance); return 1; }

    int exitCode = 1;
    do
    {
        IDirectDraw7* dd7 = NULL;
        IDirectDrawSurface7* surface = NULL;
        if (FAILED(createEx(NULL, reinterpret_cast<LPVOID*>(&dd7), IID_IDirectDraw7, NULL)) || dd7 == NULL)
        {
            fprintf(stderr, "FAIL SurfaceWrapperLifecycle createEx\n");
            break;
        }
        dd7->SetCooperativeLevel(hWnd, DDSCL_NORMAL);

        DDSURFACEDESC2 desc = {};
        desc.dwSize = sizeof(desc);
        desc.dwFlags = DDSD_CAPS | DDSD_WIDTH | DDSD_HEIGHT | DDSD_PIXELFORMAT;
        desc.dwWidth = 16;
        desc.dwHeight = 16;
        desc.ddsCaps.dwCaps = DDSCAPS_OFFSCREENPLAIN;
        desc.ddpfPixelFormat.dwSize = sizeof(desc.ddpfPixelFormat);
        desc.ddpfPixelFormat.dwFlags = DDPF_RGB;
        desc.ddpfPixelFormat.dwRGBBitCount = 32;
        if (FAILED(dd7->CreateSurface(&desc, &surface, NULL)) || surface == NULL)
        {
            fprintf(stderr, "FAIL SurfaceWrapperLifecycle CreateSurface\n");
            dd7->Release();
            break;
        }

        int wrapperOk = 1;

        IDirectDrawSurface* surface1 = NULL;
        IDirectDrawSurface* surface1Again = NULL;
        if (FAILED(surface->QueryInterface(IID_IDirectDrawSurface, reinterpret_cast<LPVOID*>(&surface1))) || surface1 == NULL)
            wrapperOk = 0;
        else if (FAILED(surface->QueryInterface(IID_IDirectDrawSurface, reinterpret_cast<LPVOID*>(&surface1Again))) || surface1Again == NULL || surface1Again != surface1)
            wrapperOk = 0;
        else
        {
            if (surface1Again->Release() != 2) wrapperOk = 0;
            if (surface1->Release() != 1) wrapperOk = 0;
        }

        IDirectDrawSurface2* surface2 = NULL;
        if (wrapperOk && (FAILED(surface->QueryInterface(IID_IDirectDrawSurface2, reinterpret_cast<LPVOID*>(&surface2))) || surface2 == NULL || surface2->Release() != 1))
            wrapperOk = 0;

        IDirectDrawSurface3* surface3 = NULL;
        if (wrapperOk && (FAILED(surface->QueryInterface(IID_IDirectDrawSurface3, reinterpret_cast<LPVOID*>(&surface3))) || surface3 == NULL || surface3->Release() != 1))
            wrapperOk = 0;

        IDirectDrawSurface4* surface4 = NULL;
        if (wrapperOk && (FAILED(surface->QueryInterface(IID_IDirectDrawSurface4, reinterpret_cast<LPVOID*>(&surface4))) || surface4 == NULL || surface4->Release() != 1))
            wrapperOk = 0;

        IDirectDrawSurface7* surface7 = NULL;
        if (wrapperOk && (FAILED(surface->QueryInterface(IID_IDirectDrawSurface7, reinterpret_cast<LPVOID*>(&surface7))) || surface7 == NULL || surface7->Release() != 1))
            wrapperOk = 0;

        LPVOID unsupported = NULL;
        if (wrapperOk && (SUCCEEDED(surface->QueryInterface(IID_IDirectDraw7, &unsupported)) || unsupported != NULL))
            wrapperOk = 0;

        if (!wrapperOk)
        {
            fprintf(stderr, "FAIL SurfaceWrapperLifecycle wrapper refs\n");
            surface->Release();
            dd7->Release();
            break;
        }

        if (surface->Release() != 0)
        {
            fprintf(stderr, "FAIL SurfaceWrapperLifecycle surface release\n");
            dd7->Release();
            break;
        }
        if (dd7->Release() != 0)
        {
            fprintf(stderr, "FAIL SurfaceWrapperLifecycle dd7 release\n");
            break;
        }

        exitCode = 0;
    } while (0);

    DestroyWindow(hWnd);
    UnregisterClassA(windowClassName, hInstance);
    return exitCode;
}

static int testPrimarySurfaceBackbuffers(HMODULE hModule)
{
    if (getenv("CI") != NULL)
    {
        fprintf(stderr, "SKIP PrimarySurfaceBackbuffers (CI)\n");
        fflush(stderr);
        return 0;
    }

    DirectDrawCreateExProc createEx = reinterpret_cast<DirectDrawCreateExProc>(
        GetProcAddress(hModule, "DirectDrawCreateEx"));
    if (createEx == NULL) return 1;

    const char* const windowClassName = "DxEmuSmokePrimaryBackbuffersWindow";
    HINSTANCE hInstance = GetModuleHandleA(NULL);
    WNDCLASSA windowClass = {};
    windowClass.lpfnWndProc = DefWindowProcA;
    windowClass.hInstance = hInstance;
    windowClass.lpszClassName = windowClassName;
    if (RegisterClassA(&windowClass) == 0) return 1;

    int exitCode = 0;

    auto createPrimary = [&](HWND hWnd, DWORD backBufferCount, IDirectDraw7** outDd7, IDirectDrawSurface7** outPrimary) -> int
    {
        *outDd7 = NULL;
        *outPrimary = NULL;
        if (FAILED(createEx(NULL, reinterpret_cast<LPVOID*>(outDd7), IID_IDirectDraw7, NULL)) || *outDd7 == NULL)
            return 1;
        (*outDd7)->SetCooperativeLevel(hWnd, DDSCL_NORMAL);

        DDSURFACEDESC2 desc = {};
        desc.dwSize = sizeof(desc);
        desc.dwFlags = DDSD_CAPS | DDSD_WIDTH | DDSD_HEIGHT | DDSD_PIXELFORMAT | DDSD_BACKBUFFERCOUNT;
        desc.dwWidth = 16;
        desc.dwHeight = 16;
        desc.dwBackBufferCount = backBufferCount;
        desc.ddsCaps.dwCaps = DDSCAPS_PRIMARYSURFACE | DDSCAPS_FLIP | DDSCAPS_COMPLEX;
        desc.ddpfPixelFormat.dwSize = sizeof(desc.ddpfPixelFormat);
        desc.ddpfPixelFormat.dwFlags = DDPF_RGB | DDPF_PALETTEINDEXED8;
        desc.ddpfPixelFormat.dwRGBBitCount = 8;
        if (FAILED((*outDd7)->CreateSurface(&desc, outPrimary, NULL)) || *outPrimary == NULL)
        {
            (*outDd7)->Release();
            *outDd7 = NULL;
            return 1;
        }
        return 0;
    };

    // Phase 1: two backbuffers, release extra refs, then release primary first.
    {
        HWND hWnd = CreateWindowExA(0, windowClassName, "p1", WS_OVERLAPPEDWINDOW,
            CW_USEDEFAULT, CW_USEDEFAULT, 64, 64, NULL, NULL, hInstance, NULL);
        if (hWnd == NULL) { UnregisterClassA(windowClassName, hInstance); return 1; }

        IDirectDraw7* dd7 = NULL;
        IDirectDrawSurface7* primary = NULL;
        if (createPrimary(hWnd, 2, &dd7, &primary) != 0)
        {
            fprintf(stderr, "FAIL PrimarySurfaceBackbuffers p1 create\n");
            exitCode = 1;
        }
        else
        {
            DDSCAPS2 backCaps = {};
            backCaps.dwCaps = DDSCAPS_BACKBUFFER;
            IDirectDrawSurface7* bb1 = NULL;
            IDirectDrawSurface7* bb2 = NULL;
            if (FAILED(primary->GetAttachedSurface(&backCaps, &bb1)) || bb1 == NULL)
            {
                fprintf(stderr, "FAIL PrimarySurfaceBackbuffers p1 bb1\n");
                exitCode = 1;
            }
            else if (FAILED(bb1->GetAttachedSurface(&backCaps, &bb2)) || bb2 == NULL)
            {
                fprintf(stderr, "FAIL PrimarySurfaceBackbuffers p1 bb2\n");
                exitCode = 1;
            }
            if (bb1 != NULL && bb1->Release() != 1) { fprintf(stderr, "FAIL PrimarySurfaceBackbuffers p1 bb1 release\n"); exitCode = 1; }
            if (bb2 != NULL && bb2->Release() != 1) { fprintf(stderr, "FAIL PrimarySurfaceBackbuffers p1 bb2 release\n"); exitCode = 1; }
            if (primary->Release() != 0) { fprintf(stderr, "FAIL PrimarySurfaceBackbuffers p1 primary release\n"); exitCode = 1; }
            if (dd7->Release() != 0) { fprintf(stderr, "FAIL PrimarySurfaceBackbuffers p1 dd7 release\n"); exitCode = 1; }
        }
        DestroyWindow(hWnd);
        if (exitCode != 0) { UnregisterClassA(windowClassName, hInstance); return 1; }
    }

    // Phase 2: primary released while the caller still holds a backbuffer ref.
    {
        HWND hWnd = CreateWindowExA(0, windowClassName, "p2", WS_OVERLAPPEDWINDOW,
            CW_USEDEFAULT, CW_USEDEFAULT, 64, 64, NULL, NULL, hInstance, NULL);
        if (hWnd == NULL) { UnregisterClassA(windowClassName, hInstance); return 1; }

        IDirectDraw7* dd7 = NULL;
        IDirectDrawSurface7* primary = NULL;
        if (createPrimary(hWnd, 1, &dd7, &primary) != 0)
        {
            fprintf(stderr, "FAIL PrimarySurfaceBackbuffers p2 create\n");
            exitCode = 1;
        }
        else
        {
            DDSCAPS2 backCaps = {};
            backCaps.dwCaps = DDSCAPS_BACKBUFFER;
            IDirectDrawSurface7* bb = NULL;
            if (FAILED(primary->GetAttachedSurface(&backCaps, &bb)) || bb == NULL)
            {
                fprintf(stderr, "FAIL PrimarySurfaceBackbuffers p2 bb\n");
                exitCode = 1;
            }
            if (primary->Release() != 0) { fprintf(stderr, "FAIL PrimarySurfaceBackbuffers p2 primary release\n"); exitCode = 1; }
            if (bb != NULL && bb->Release() != 0) { fprintf(stderr, "FAIL PrimarySurfaceBackbuffers p2 bb release\n"); exitCode = 1; }
            if (dd7->Release() != 0) { fprintf(stderr, "FAIL PrimarySurfaceBackbuffers p2 dd7 release\n"); exitCode = 1; }
        }
        DestroyWindow(hWnd);
        if (exitCode != 0) { UnregisterClassA(windowClassName, hInstance); return 1; }
    }

    // Phase 3: release both backbuffers before the primary surface.
    {
        HWND hWnd = CreateWindowExA(0, windowClassName, "p3", WS_OVERLAPPEDWINDOW,
            CW_USEDEFAULT, CW_USEDEFAULT, 64, 64, NULL, NULL, hInstance, NULL);
        if (hWnd == NULL) { UnregisterClassA(windowClassName, hInstance); return 1; }

        IDirectDraw7* dd7 = NULL;
        IDirectDrawSurface7* primary = NULL;
        if (createPrimary(hWnd, 2, &dd7, &primary) != 0)
        {
            fprintf(stderr, "FAIL PrimarySurfaceBackbuffers p3 create\n");
            exitCode = 1;
        }
        else
        {
            DDSCAPS2 backCaps = {};
            backCaps.dwCaps = DDSCAPS_BACKBUFFER;
            IDirectDrawSurface7* bb1 = NULL;
            IDirectDrawSurface7* bb2 = NULL;
            if (FAILED(primary->GetAttachedSurface(&backCaps, &bb1)) || bb1 == NULL)
            {
                fprintf(stderr, "FAIL PrimarySurfaceBackbuffers p3 bb1\n");
                exitCode = 1;
            }
            else if (FAILED(bb1->GetAttachedSurface(&backCaps, &bb2)) || bb2 == NULL)
            {
                fprintf(stderr, "FAIL PrimarySurfaceBackbuffers p3 bb2\n");
                exitCode = 1;
            }
            if (bb1 != NULL)
            {
                if (bb1->Release() != 1) { fprintf(stderr, "FAIL PrimarySurfaceBackbuffers p3 bb1 release1\n"); exitCode = 1; }
                if (bb1->Release() != 0) { fprintf(stderr, "FAIL PrimarySurfaceBackbuffers p3 bb1 release2\n"); exitCode = 1; }
                bb1 = NULL;
            }
            if (bb2 != NULL)
            {
                if (bb2->Release() != 1) { fprintf(stderr, "FAIL PrimarySurfaceBackbuffers p3 bb2 release1\n"); exitCode = 1; }
                if (bb2->Release() != 0) { fprintf(stderr, "FAIL PrimarySurfaceBackbuffers p3 bb2 release2\n"); exitCode = 1; }
                bb2 = NULL;
            }
            if (primary->Release() != 0) { fprintf(stderr, "FAIL PrimarySurfaceBackbuffers p3 primary release\n"); exitCode = 1; }
            if (dd7->Release() != 0) { fprintf(stderr, "FAIL PrimarySurfaceBackbuffers p3 dd7 release\n"); exitCode = 1; }
        }
        DestroyWindow(hWnd);
        if (exitCode != 0) { UnregisterClassA(windowClassName, hInstance); return 1; }
    }

    UnregisterClassA(windowClassName, hInstance);
    return exitCode;
}

static int testOldDirectDrawLifecycle(HMODULE hModule)
{
    if (getenv("CI") != NULL)
    {
        fprintf(stderr, "SKIP OldDirectDrawLifecycle (CI)\n");
        fflush(stderr);
        return 0;
    }

    DirectDrawCreateProc create = reinterpret_cast<DirectDrawCreateProc>(
        GetProcAddress(hModule, "DirectDrawCreate"));
    DirectDrawCreateExProc createEx = reinterpret_cast<DirectDrawCreateExProc>(
        GetProcAddress(hModule, "DirectDrawCreateEx"));
    if (create == NULL || createEx == NULL) return 1;

    const char* const windowClassName = "DxEmuSmokeOldDirectDrawWindow";
    HINSTANCE hInstance = GetModuleHandleA(NULL);
    WNDCLASSA windowClass = {};
    windowClass.lpfnWndProc = DefWindowProcA;
    windowClass.hInstance = hInstance;
    windowClass.lpszClassName = windowClassName;
    if (RegisterClassA(&windowClass) == 0) return 1;

    HWND hWnd = CreateWindowExA(0, windowClassName, "test", WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 64, 64, NULL, NULL, hInstance, NULL);
    if (hWnd == NULL) { UnregisterClassA(windowClassName, hInstance); return 1; }

    int exitCode = 0;

    // Phase 1: IDirectDraw via DirectDrawCreate.
    {
        LPDIRECTDRAW dd = NULL;
        if (FAILED(create(NULL, &dd, NULL)) || dd == NULL)
        {
            fprintf(stderr, "FAIL OldDirectDraw p1 DirectDrawCreate\n");
            exitCode = 1;
        }
        else
        {
            dd->SetCooperativeLevel(hWnd, DDSCL_NORMAL);

            IDirectDraw7* dd7 = NULL;
            if (FAILED(dd->QueryInterface(IID_IDirectDraw7, reinterpret_cast<LPVOID*>(&dd7))) || dd7 == NULL || dd7->Release() != 1)
            { fprintf(stderr, "FAIL OldDirectDraw p1 QI7\n"); exitCode = 1; }

            IDirectDraw2* dd2 = NULL;
            if (exitCode == 0 && (FAILED(dd->QueryInterface(IID_IDirectDraw2, reinterpret_cast<LPVOID*>(&dd2))) || dd2 == NULL || dd2->Release() != 1))
            { fprintf(stderr, "FAIL OldDirectDraw p1 QI2\n"); exitCode = 1; }

            IDirectDraw4* dd4 = NULL;
            if (exitCode == 0 && (FAILED(dd->QueryInterface(IID_IDirectDraw4, reinterpret_cast<LPVOID*>(&dd4))) || dd4 == NULL || dd4->Release() != 1))
            { fprintf(stderr, "FAIL OldDirectDraw p1 QI4\n"); exitCode = 1; }

            LPDIRECTDRAWSURFACE surface = NULL;
            DDSURFACEDESC desc = {};
            desc.dwSize = sizeof(desc);
            desc.dwFlags = DDSD_CAPS | DDSD_WIDTH | DDSD_HEIGHT | DDSD_PIXELFORMAT;
            desc.dwWidth = 16;
            desc.dwHeight = 16;
            desc.ddsCaps.dwCaps = DDSCAPS_OFFSCREENPLAIN;
            desc.ddpfPixelFormat.dwSize = sizeof(desc.ddpfPixelFormat);
            desc.ddpfPixelFormat.dwFlags = DDPF_RGB;
            desc.ddpfPixelFormat.dwRGBBitCount = 32;
            if (exitCode == 0 && (FAILED(dd->CreateSurface(&desc, &surface, NULL)) || surface == NULL))
            { fprintf(stderr, "FAIL OldDirectDraw p1 CreateSurface\n"); exitCode = 1; }

            if (exitCode == 0)
            {
                IDirectDrawSurface7* surface7 = NULL;
                if (FAILED(surface->QueryInterface(IID_IDirectDrawSurface7, reinterpret_cast<LPVOID*>(&surface7))) || surface7 == NULL || surface7->Release() != 1)
                { fprintf(stderr, "FAIL OldDirectDraw p1 surface QI7\n"); exitCode = 1; }
            }
            if (surface != NULL && surface->Release() != 0)
            { fprintf(stderr, "FAIL OldDirectDraw p1 surface release\n"); exitCode = 1; }

            if (exitCode == 0 && dd->Release() != 0)
            { fprintf(stderr, "FAIL OldDirectDraw p1 dd release\n"); exitCode = 1; }
            else if (exitCode != 0)
                dd->Release();
        }
        if (exitCode != 0) { DestroyWindow(hWnd); UnregisterClassA(windowClassName, hInstance); return 1; }
    }

    // Phase 2: IDirectDraw2 via DirectDrawCreateEx.
    {
        IDirectDraw2* dd2 = NULL;
        if (FAILED(createEx(NULL, reinterpret_cast<LPVOID*>(&dd2), IID_IDirectDraw2, NULL)) || dd2 == NULL)
        {
            fprintf(stderr, "FAIL OldDirectDraw p2 createEx\n");
            exitCode = 1;
        }
        else
        {
            dd2->SetCooperativeLevel(hWnd, DDSCL_NORMAL);
            IDirectDraw7* dd7 = NULL;
            if (FAILED(dd2->QueryInterface(IID_IDirectDraw7, reinterpret_cast<LPVOID*>(&dd7))) || dd7 == NULL || dd7->Release() != 1)
            { fprintf(stderr, "FAIL OldDirectDraw p2 QI7\n"); exitCode = 1; }

            LPDIRECTDRAWSURFACE surface = NULL;
            DDSURFACEDESC desc = {};
            desc.dwSize = sizeof(desc);
            desc.dwFlags = DDSD_CAPS | DDSD_WIDTH | DDSD_HEIGHT | DDSD_PIXELFORMAT;
            desc.dwWidth = 16;
            desc.dwHeight = 16;
            desc.ddsCaps.dwCaps = DDSCAPS_OFFSCREENPLAIN;
            desc.ddpfPixelFormat.dwSize = sizeof(desc.ddpfPixelFormat);
            desc.ddpfPixelFormat.dwFlags = DDPF_RGB;
            desc.ddpfPixelFormat.dwRGBBitCount = 32;
            if (exitCode == 0 && (FAILED(dd2->CreateSurface(&desc, &surface, NULL)) || surface == NULL))
            { fprintf(stderr, "FAIL OldDirectDraw p2 CreateSurface\n"); exitCode = 1; }
            if (surface != NULL && surface->Release() != 0)
            { fprintf(stderr, "FAIL OldDirectDraw p2 surface release\n"); exitCode = 1; }
            if (exitCode == 0 && dd2->Release() != 0)
            { fprintf(stderr, "FAIL OldDirectDraw p2 dd2 release\n"); exitCode = 1; }
            else if (exitCode != 0)
                dd2->Release();
        }
        if (exitCode != 0) { DestroyWindow(hWnd); UnregisterClassA(windowClassName, hInstance); return 1; }
    }

    // Phase 3: IDirectDraw4 via DirectDrawCreateEx.
    {
        IDirectDraw4* dd4 = NULL;
        if (FAILED(createEx(NULL, reinterpret_cast<LPVOID*>(&dd4), IID_IDirectDraw4, NULL)) || dd4 == NULL)
        {
            fprintf(stderr, "FAIL OldDirectDraw p3 createEx\n");
            exitCode = 1;
        }
        else
        {
            dd4->SetCooperativeLevel(hWnd, DDSCL_NORMAL);
            IDirectDraw7* dd7 = NULL;
            if (FAILED(dd4->QueryInterface(IID_IDirectDraw7, reinterpret_cast<LPVOID*>(&dd7))) || dd7 == NULL || dd7->Release() != 1)
            { fprintf(stderr, "FAIL OldDirectDraw p3 QI7\n"); exitCode = 1; }

            LPDIRECTDRAWSURFACE4 surface4 = NULL;
            DDSURFACEDESC2 desc = {};
            desc.dwSize = sizeof(desc);
            desc.dwFlags = DDSD_CAPS | DDSD_WIDTH | DDSD_HEIGHT | DDSD_PIXELFORMAT;
            desc.dwWidth = 16;
            desc.dwHeight = 16;
            desc.ddsCaps.dwCaps = DDSCAPS_OFFSCREENPLAIN;
            desc.ddpfPixelFormat.dwSize = sizeof(desc.ddpfPixelFormat);
            desc.ddpfPixelFormat.dwFlags = DDPF_RGB;
            desc.ddpfPixelFormat.dwRGBBitCount = 32;
            if (exitCode == 0 && (FAILED(dd4->CreateSurface(&desc, &surface4, NULL)) || surface4 == NULL))
            { fprintf(stderr, "FAIL OldDirectDraw p3 CreateSurface\n"); exitCode = 1; }
            if (surface4 != NULL && surface4->Release() != 0)
            { fprintf(stderr, "FAIL OldDirectDraw p3 surface release\n"); exitCode = 1; }
            if (exitCode == 0 && dd4->Release() != 0)
            { fprintf(stderr, "FAIL OldDirectDraw p3 dd4 release\n"); exitCode = 1; }
            else if (exitCode != 0)
                dd4->Release();
        }
    }

    DestroyWindow(hWnd);
    UnregisterClassA(windowClassName, hInstance);
    return exitCode;
}

static int testPaletteClipperControlLifecycle(HMODULE hModule)
{
    if (getenv("CI") != NULL)
    {
        fprintf(stderr, "SKIP PaletteClipperControlLifecycle (CI)\n");
        fflush(stderr);
        return 0;
    }

    DirectDrawCreateExProc createEx = reinterpret_cast<DirectDrawCreateExProc>(
        GetProcAddress(hModule, "DirectDrawCreateEx"));
    if (createEx == NULL) return 1;

    const char* const windowClassName = "DxEmuSmokePaletteClipperControlWindow";
    HINSTANCE hInstance = GetModuleHandleA(NULL);
    WNDCLASSA windowClass = {};
    windowClass.lpfnWndProc = DefWindowProcA;
    windowClass.hInstance = hInstance;
    windowClass.lpszClassName = windowClassName;
    if (RegisterClassA(&windowClass) == 0) return 1;

    int exitCode = 0;

    // Phase 1: offscreen surface, palette and clipper controls and ref counts.
    {
        HWND hWnd = CreateWindowExA(0, windowClassName, "p1", WS_OVERLAPPEDWINDOW,
            CW_USEDEFAULT, CW_USEDEFAULT, 64, 64, NULL, NULL, hInstance, NULL);
        if (hWnd == NULL) { UnregisterClassA(windowClassName, hInstance); return 1; }

        IDirectDraw7* dd7 = NULL;
        IDirectDrawSurface7* surface = NULL;
        IDirectDrawPalette* palette = NULL;
        IDirectDrawClipper* clipper = NULL;
        do
        {
            if (FAILED(createEx(NULL, reinterpret_cast<LPVOID*>(&dd7), IID_IDirectDraw7, NULL)) || dd7 == NULL)
            { fprintf(stderr, "FAIL PaletteClipper p1 createEx\n"); exitCode = 1; break; }
            dd7->SetCooperativeLevel(hWnd, DDSCL_NORMAL);

            DDSURFACEDESC2 desc = {};
            desc.dwSize = sizeof(desc);
            desc.dwFlags = DDSD_CAPS | DDSD_WIDTH | DDSD_HEIGHT | DDSD_PIXELFORMAT;
            desc.dwWidth = 16;
            desc.dwHeight = 16;
            desc.ddsCaps.dwCaps = DDSCAPS_OFFSCREENPLAIN;
            desc.ddpfPixelFormat.dwSize = sizeof(desc.ddpfPixelFormat);
            desc.ddpfPixelFormat.dwFlags = DDPF_RGB | DDPF_PALETTEINDEXED8;
            desc.ddpfPixelFormat.dwRGBBitCount = 8;
            if (FAILED(dd7->CreateSurface(&desc, &surface, NULL)) || surface == NULL)
            { fprintf(stderr, "FAIL PaletteClipper p1 CreateSurface\n"); exitCode = 1; break; }

            if (FAILED(dd7->CreatePalette(DDPCAPS_8BIT, NULL, &palette, NULL)) || palette == NULL)
            { fprintf(stderr, "FAIL PaletteClipper p1 CreatePalette\n"); exitCode = 1; break; }

            PALETTEENTRY entries[4] = {};
            for (int i = 0; i < 4; i++)
            {
                entries[i].peRed = static_cast<BYTE>(10 + i);
                entries[i].peGreen = static_cast<BYTE>(20 + i);
                entries[i].peBlue = static_cast<BYTE>(30 + i);
            }
            if (FAILED(palette->SetEntries(0, 10, 4, entries)))
            { fprintf(stderr, "FAIL PaletteClipper p1 SetEntries\n"); exitCode = 1; break; }
            PALETTEENTRY readEntries[4] = {};
            if (FAILED(palette->GetEntries(0, 10, 4, readEntries)) || memcmp(entries, readEntries, sizeof(entries)) != 0)
            { fprintf(stderr, "FAIL PaletteClipper p1 GetEntries\n"); exitCode = 1; break; }

            DWORD caps = 0;
            if (FAILED(palette->GetCaps(&caps)) || ((caps & DDPCAPS_8BIT) == 0) || ((caps & DDPCAPS_PRIMARYSURFACE) != 0))
            { fprintf(stderr, "FAIL PaletteClipper p1 palette caps\n"); exitCode = 1; break; }

            if (FAILED(surface->SetPalette(palette)))
            { fprintf(stderr, "FAIL PaletteClipper p1 SetPalette\n"); exitCode = 1; break; }
            IDirectDrawPalette* gotPalette = NULL;
            if (FAILED(surface->GetPalette(&gotPalette)) || gotPalette != palette)
            { fprintf(stderr, "FAIL PaletteClipper p1 GetPalette\n"); exitCode = 1; break; }
            if (gotPalette->Release() != 2)
            { fprintf(stderr, "FAIL PaletteClipper p1 GetPalette release\n"); exitCode = 1; break; }
            if (FAILED(surface->SetPalette(NULL)) || palette->Release() != 0)
            { fprintf(stderr, "FAIL PaletteClipper p1 palette release\n"); exitCode = 1; break; }
            palette = NULL;

            if (FAILED(dd7->CreateClipper(0, &clipper, NULL)) || clipper == NULL)
            { fprintf(stderr, "FAIL PaletteClipper p1 CreateClipper\n"); exitCode = 1; break; }
            if (FAILED(clipper->SetHWnd(0, hWnd)))
            { fprintf(stderr, "FAIL PaletteClipper p1 SetHWnd\n"); exitCode = 1; break; }
            HWND gotHwnd = NULL;
            if (FAILED(clipper->GetHWnd(&gotHwnd)) || gotHwnd != hWnd)
            { fprintf(stderr, "FAIL PaletteClipper p1 GetHWnd\n"); exitCode = 1; break; }

            if (FAILED(surface->SetClipper(clipper)))
            { fprintf(stderr, "FAIL PaletteClipper p1 SetClipper\n"); exitCode = 1; break; }
            IDirectDrawClipper* gotClipper = NULL;
            if (FAILED(surface->GetClipper(&gotClipper)) || gotClipper != clipper)
            { fprintf(stderr, "FAIL PaletteClipper p1 GetClipper\n"); exitCode = 1; break; }
            if (gotClipper->Release() != 2)
            { fprintf(stderr, "FAIL PaletteClipper p1 GetClipper release\n"); exitCode = 1; break; }
            if (FAILED(surface->SetClipper(NULL)) || clipper->Release() != 0)
            { fprintf(stderr, "FAIL PaletteClipper p1 clipper release\n"); exitCode = 1; break; }
            clipper = NULL;

            if (surface->Release() != 0)
            { fprintf(stderr, "FAIL PaletteClipper p1 surface release\n"); exitCode = 1; break; }
            surface = NULL;
            if (dd7->Release() != 0)
            { fprintf(stderr, "FAIL PaletteClipper p1 dd7 release\n"); exitCode = 1; break; }
            dd7 = NULL;
        } while (0);

        if (clipper != NULL) clipper->Release();
        if (palette != NULL) palette->Release();
        if (surface != NULL) surface->Release();
        if (dd7 != NULL) dd7->Release();
        DestroyWindow(hWnd);
        if (exitCode != 0) { UnregisterClassA(windowClassName, hInstance); return 1; }
    }

    // Phase 2: palette attached to a primary surface sets DDPCAPS_PRIMARYSURFACE.
    {
        HWND hWnd = CreateWindowExA(0, windowClassName, "p2", WS_OVERLAPPEDWINDOW,
            CW_USEDEFAULT, CW_USEDEFAULT, 64, 64, NULL, NULL, hInstance, NULL);
        if (hWnd == NULL) { UnregisterClassA(windowClassName, hInstance); return 1; }

        IDirectDraw7* dd7 = NULL;
        IDirectDrawSurface7* primary = NULL;
        IDirectDrawPalette* palette = NULL;
        do
        {
            if (FAILED(createEx(NULL, reinterpret_cast<LPVOID*>(&dd7), IID_IDirectDraw7, NULL)) || dd7 == NULL)
            { fprintf(stderr, "FAIL PaletteClipper p2 createEx\n"); exitCode = 1; break; }
            dd7->SetCooperativeLevel(hWnd, DDSCL_NORMAL);

            DDSURFACEDESC2 desc = {};
            desc.dwSize = sizeof(desc);
            desc.dwFlags = DDSD_CAPS | DDSD_WIDTH | DDSD_HEIGHT | DDSD_PIXELFORMAT;
            desc.dwWidth = 16;
            desc.dwHeight = 16;
            desc.ddsCaps.dwCaps = DDSCAPS_PRIMARYSURFACE;
            desc.ddpfPixelFormat.dwSize = sizeof(desc.ddpfPixelFormat);
            desc.ddpfPixelFormat.dwFlags = DDPF_RGB | DDPF_PALETTEINDEXED8;
            desc.ddpfPixelFormat.dwRGBBitCount = 8;
            if (FAILED(dd7->CreateSurface(&desc, &primary, NULL)) || primary == NULL)
            { fprintf(stderr, "FAIL PaletteClipper p2 CreateSurface\n"); exitCode = 1; break; }

            if (FAILED(dd7->CreatePalette(DDPCAPS_8BIT, NULL, &palette, NULL)) || palette == NULL)
            { fprintf(stderr, "FAIL PaletteClipper p2 CreatePalette\n"); exitCode = 1; break; }

            if (FAILED(primary->SetPalette(palette)))
            { fprintf(stderr, "FAIL PaletteClipper p2 SetPalette\n"); exitCode = 1; break; }
            DWORD caps = 0;
            if (FAILED(palette->GetCaps(&caps)) || ((caps & DDPCAPS_PRIMARYSURFACE) != DDPCAPS_PRIMARYSURFACE))
            { fprintf(stderr, "FAIL PaletteClipper p2 primary caps set\n"); exitCode = 1; break; }

            if (FAILED(primary->SetPalette(NULL)))
            { fprintf(stderr, "FAIL PaletteClipper p2 SetPalette NULL\n"); exitCode = 1; break; }
            caps = 0;
            if (FAILED(palette->GetCaps(&caps)) || ((caps & DDPCAPS_PRIMARYSURFACE) != 0))
            { fprintf(stderr, "FAIL PaletteClipper p2 primary caps clear\n"); exitCode = 1; break; }

            if (palette->Release() != 0)
            { fprintf(stderr, "FAIL PaletteClipper p2 palette release\n"); exitCode = 1; break; }
            palette = NULL;
            if (primary->Release() != 0)
            { fprintf(stderr, "FAIL PaletteClipper p2 primary release\n"); exitCode = 1; break; }
            primary = NULL;
            if (dd7->Release() != 0)
            { fprintf(stderr, "FAIL PaletteClipper p2 dd7 release\n"); exitCode = 1; break; }
            dd7 = NULL;
        } while (0);

        if (palette != NULL) palette->Release();
        if (primary != NULL) primary->Release();
        if (dd7 != NULL) dd7->Release();
        DestroyWindow(hWnd);
    }

    UnregisterClassA(windowClassName, hInstance);
    return exitCode;
}

static int testSurfaceLockUnlock(HMODULE hModule)
{
    if (getenv("CI") != NULL)
    {
        fprintf(stderr, "SKIP SurfaceLockUnlock (CI)\n");
        fflush(stderr);
        return 0;
    }

    DirectDrawCreateExProc createEx = reinterpret_cast<DirectDrawCreateExProc>(
        GetProcAddress(hModule, "DirectDrawCreateEx"));
    if (createEx == NULL) return 1;

    const char* const windowClassName = "DxEmuSmokeSurfaceLockUnlockWindow";
    HINSTANCE hInstance = GetModuleHandleA(NULL);
    WNDCLASSA windowClass = {};
    windowClass.lpfnWndProc = DefWindowProcA;
    windowClass.hInstance = hInstance;
    windowClass.lpszClassName = windowClassName;
    if (RegisterClassA(&windowClass) == 0) return 1;

    HWND hWnd = CreateWindowExA(0, windowClassName, "test", WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 64, 64, NULL, NULL, hInstance, NULL);
    if (hWnd == NULL) { UnregisterClassA(windowClassName, hInstance); return 1; }

    IDirectDraw7* dd7 = NULL;
    IDirectDrawSurface7* surface = NULL;
    int exitCode = 1;

    do
    {
        HRESULT hResult = createEx(NULL, reinterpret_cast<LPVOID*>(&dd7), IID_IDirectDraw7, NULL);
        if (FAILED(hResult) || dd7 == NULL) break;
        dd7->SetCooperativeLevel(hWnd, DDSCL_NORMAL);

        DDSURFACEDESC2 desc = {};
        desc.dwSize = sizeof(desc);
        desc.dwFlags = DDSD_CAPS | DDSD_WIDTH | DDSD_HEIGHT | DDSD_PIXELFORMAT;
        desc.dwWidth = 8;
        desc.dwHeight = 8;
        desc.ddsCaps.dwCaps = DDSCAPS_OFFSCREENPLAIN;
        desc.ddpfPixelFormat.dwSize = sizeof(desc.ddpfPixelFormat);
        desc.ddpfPixelFormat.dwFlags = DDPF_RGB;
        desc.ddpfPixelFormat.dwRGBBitCount = 32;

        if (FAILED(dd7->CreateSurface(&desc, &surface, NULL)) || surface == NULL) break;

        DDSURFACEDESC2 locked = {};
        locked.dwSize = sizeof(locked);
        if (surface->Lock(NULL, &locked, DDLOCK_WAIT, NULL) != DD_OK) break;
        if (locked.lpSurface == NULL) { surface->Unlock(NULL); break; }
        if (locked.dwWidth != 8 || locked.dwHeight != 8) { surface->Unlock(NULL); break; }
        *reinterpret_cast<DWORD*>(locked.lpSurface) = 0x12345678;
        if (surface->Unlock(NULL) != DD_OK) break;
        if (surface->Unlock(NULL) != DDERR_NOTLOCKED) break;

        if (surface->Lock(NULL, NULL, DDLOCK_WAIT, NULL) != DDERR_INVALIDPARAMS) break;

        if (surface->Lock(NULL, &locked, DDLOCK_WAIT, NULL) != DD_OK) break;
        if (*reinterpret_cast<DWORD*>(locked.lpSurface) != 0x12345678) { surface->Unlock(NULL); break; }
        if (surface->Unlock(NULL) != DD_OK) break;

        if (surface->Release() != 0) break;
        surface = NULL;
        if (dd7->Release() != 0) break;
        dd7 = NULL;

        exitCode = 0;
    } while (false);

    if (surface != NULL) surface->Release();
    if (dd7 != NULL) dd7->Release();
    DestroyWindow(hWnd);
    UnregisterClassA(windowClassName, hInstance);
    return exitCode;
}

static int testSurfaceBlit(HMODULE hModule)
{
    if (getenv("CI") != NULL)
    {
        fprintf(stderr, "SKIP SurfaceBlit (CI)\n");
        fflush(stderr);
        return 0;
    }

    DirectDrawCreateExProc createEx = reinterpret_cast<DirectDrawCreateExProc>(
        GetProcAddress(hModule, "DirectDrawCreateEx"));
    if (createEx == NULL) return 1;

    const char* const windowClassName = "DxEmuSmokeSurfaceBlitWindow";
    HINSTANCE hInstance = GetModuleHandleA(NULL);
    WNDCLASSA windowClass = {};
    windowClass.lpfnWndProc = DefWindowProcA;
    windowClass.hInstance = hInstance;
    windowClass.lpszClassName = windowClassName;
    if (RegisterClassA(&windowClass) == 0) return 1;

    HWND hWnd = CreateWindowExA(0, windowClassName, "test", WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 64, 64, NULL, NULL, hInstance, NULL);
    if (hWnd == NULL) { UnregisterClassA(windowClassName, hInstance); return 1; }

    IDirectDraw7* dd7 = NULL;
    IDirectDrawSurface7* src = NULL;
    IDirectDrawSurface7* dst = NULL;
    int exitCode = 1;

    do
    {
        HRESULT hResult = createEx(NULL, reinterpret_cast<LPVOID*>(&dd7), IID_IDirectDraw7, NULL);
        if (FAILED(hResult) || dd7 == NULL) break;
        dd7->SetCooperativeLevel(hWnd, DDSCL_NORMAL);

        DDSURFACEDESC2 desc = {};
        desc.dwSize = sizeof(desc);
        desc.dwFlags = DDSD_CAPS | DDSD_WIDTH | DDSD_HEIGHT | DDSD_PIXELFORMAT;
        desc.dwWidth = 8;
        desc.dwHeight = 8;
        desc.ddsCaps.dwCaps = DDSCAPS_OFFSCREENPLAIN;
        desc.ddpfPixelFormat.dwSize = sizeof(desc.ddpfPixelFormat);
        desc.ddpfPixelFormat.dwFlags = DDPF_RGB;
        desc.ddpfPixelFormat.dwRGBBitCount = 32;

        if (FAILED(dd7->CreateSurface(&desc, &src, NULL)) || src == NULL) break;
        if (FAILED(dd7->CreateSurface(&desc, &dst, NULL)) || dst == NULL) break;

        DDSURFACEDESC2 locked = {};
        locked.dwSize = sizeof(locked);
        if (src->Lock(NULL, &locked, DDLOCK_WAIT, NULL) != DD_OK) break;
        for (DWORD y = 0; y < locked.dwHeight; y++)
        {
            DWORD* row = reinterpret_cast<DWORD*>(reinterpret_cast<BYTE*>(locked.lpSurface) + y * locked.lPitch);
            for (DWORD x = 0; x < locked.dwWidth; x++)
                row[x] = 0x00112233;
        }
        if (src->Unlock(NULL) != DD_OK) break;

        if (dst->Blt(NULL, src, NULL, DDBLT_WAIT, NULL) != DD_OK) break;

        locked = {};
        locked.dwSize = sizeof(locked);
        if (dst->Lock(NULL, &locked, DDLOCK_WAIT, NULL) != DD_OK) break;
        int colorOk = (*reinterpret_cast<DWORD*>(locked.lpSurface) == 0x00112233);
        dst->Unlock(NULL);
        if (!colorOk) break;

        if (dst->BltFast(0, 0, src, NULL, DDBLTFAST_WAIT) != DD_OK) break;

        if (dst->Release() != 0) break;
        dst = NULL;
        if (src->Release() != 0) break;
        src = NULL;
        if (dd7->Release() != 0) break;
        dd7 = NULL;

        exitCode = 0;
    } while (false);

    if (dst != NULL) dst->Release();
    if (src != NULL) src->Release();
    if (dd7 != NULL) dd7->Release();
    DestroyWindow(hWnd);
    UnregisterClassA(windowClassName, hInstance);
    return exitCode;
}

static int testSurfaceFlip(HMODULE hModule)
{
    if (getenv("CI") != NULL)
    {
        fprintf(stderr, "SKIP SurfaceFlip (CI)\n");
        fflush(stderr);
        return 0;
    }

    DirectDrawCreateExProc createEx = reinterpret_cast<DirectDrawCreateExProc>(
        GetProcAddress(hModule, "DirectDrawCreateEx"));
    if (createEx == NULL) return 1;

    const char* const windowClassName = "DxEmuSmokeSurfaceFlipWindow";
    HINSTANCE hInstance = GetModuleHandleA(NULL);
    WNDCLASSA windowClass = {};
    windowClass.lpfnWndProc = DefWindowProcA;
    windowClass.hInstance = hInstance;
    windowClass.lpszClassName = windowClassName;
    if (RegisterClassA(&windowClass) == 0) return 1;

    int exitCode = 0;

    auto createPrimary = [&](HWND hWnd, IDirectDraw7** outDd7, IDirectDrawSurface7** outPrimary) -> int
    {
        *outDd7 = NULL;
        *outPrimary = NULL;
        if (FAILED(createEx(NULL, reinterpret_cast<LPVOID*>(outDd7), IID_IDirectDraw7, NULL)) || *outDd7 == NULL)
            return 1;
        (*outDd7)->SetCooperativeLevel(hWnd, DDSCL_NORMAL);

        DDSURFACEDESC2 desc = {};
        desc.dwSize = sizeof(desc);
        desc.dwFlags = DDSD_CAPS | DDSD_WIDTH | DDSD_HEIGHT | DDSD_PIXELFORMAT | DDSD_BACKBUFFERCOUNT;
        desc.dwWidth = 16;
        desc.dwHeight = 16;
        desc.dwBackBufferCount = 1;
        desc.ddsCaps.dwCaps = DDSCAPS_PRIMARYSURFACE | DDSCAPS_FLIP | DDSCAPS_COMPLEX;
        desc.ddpfPixelFormat.dwSize = sizeof(desc.ddpfPixelFormat);
        desc.ddpfPixelFormat.dwFlags = DDPF_RGB | DDPF_PALETTEINDEXED8;
        desc.ddpfPixelFormat.dwRGBBitCount = 8;
        if (FAILED((*outDd7)->CreateSurface(&desc, outPrimary, NULL)) || *outPrimary == NULL)
        {
            (*outDd7)->Release();
            *outDd7 = NULL;
            return 1;
        }
        return 0;
    };

    // Non-flippable surface reports not flippable.
    {
        HWND hWnd = CreateWindowExA(0, windowClassName, "offscreen", WS_OVERLAPPEDWINDOW,
            CW_USEDEFAULT, CW_USEDEFAULT, 64, 64, NULL, NULL, hInstance, NULL);
        if (hWnd == NULL) { UnregisterClassA(windowClassName, hInstance); return 1; }

        IDirectDraw7* dd7 = NULL;
        IDirectDrawSurface7* surface = NULL;
        HRESULT hResult = createEx(NULL, reinterpret_cast<LPVOID*>(&dd7), IID_IDirectDraw7, NULL);
        if (SUCCEEDED(hResult) && dd7 != NULL)
        {
            dd7->SetCooperativeLevel(hWnd, DDSCL_NORMAL);
            DDSURFACEDESC2 desc = {};
            desc.dwSize = sizeof(desc);
            desc.dwFlags = DDSD_CAPS | DDSD_WIDTH | DDSD_HEIGHT | DDSD_PIXELFORMAT;
            desc.dwWidth = 16;
            desc.dwHeight = 16;
            desc.ddsCaps.dwCaps = DDSCAPS_OFFSCREENPLAIN;
            desc.ddpfPixelFormat.dwSize = sizeof(desc.ddpfPixelFormat);
            desc.ddpfPixelFormat.dwFlags = DDPF_RGB;
            desc.ddpfPixelFormat.dwRGBBitCount = 32;
            if (SUCCEEDED(dd7->CreateSurface(&desc, &surface, NULL)) && surface != NULL)
            {
                if (surface->Flip(NULL, 0) != DDERR_NOTFLIPPABLE) exitCode = 1;
                surface->Release();
                surface = NULL;
            }
            else exitCode = 1;
            dd7->Release();
            dd7 = NULL;
        }
        else exitCode = 1;
        DestroyWindow(hWnd);
        if (exitCode != 0) { UnregisterClassA(windowClassName, hInstance); return 1; }
    }

    // A flippable surface can flip without touching the rendering context.
    {
        HWND hWnd = CreateWindowExA(0, windowClassName, "flip", WS_OVERLAPPEDWINDOW,
            CW_USEDEFAULT, CW_USEDEFAULT, 64, 64, NULL, NULL, hInstance, NULL);
        if (hWnd == NULL) { UnregisterClassA(windowClassName, hInstance); return 1; }

        IDirectDraw7* dd7 = NULL;
        IDirectDrawSurface7* surface = NULL;
        HRESULT hResult = createEx(NULL, reinterpret_cast<LPVOID*>(&dd7), IID_IDirectDraw7, NULL);
        if (FAILED(hResult) || dd7 == NULL)
        {
            exitCode = 1;
        }
        else
        {
            dd7->SetCooperativeLevel(hWnd, DDSCL_NORMAL);
            DDSURFACEDESC2 desc = {};
            desc.dwSize = sizeof(desc);
            desc.dwFlags = DDSD_CAPS | DDSD_WIDTH | DDSD_HEIGHT | DDSD_PIXELFORMAT;
            desc.dwWidth = 16;
            desc.dwHeight = 16;
            desc.ddsCaps.dwCaps = DDSCAPS_FLIP | DDSCAPS_COMPLEX;
            desc.ddpfPixelFormat.dwSize = sizeof(desc.ddpfPixelFormat);
            desc.ddpfPixelFormat.dwFlags = DDPF_RGB;
            desc.ddpfPixelFormat.dwRGBBitCount = 32;
            if (FAILED(dd7->CreateSurface(&desc, &surface, NULL)) || surface == NULL)
            {
                fprintf(stderr, "FAIL SurfaceFlip create\n");
                exitCode = 1;
            }
            else
            {
                if (surface->Flip(NULL, DDFLIP_WAIT) != DD_OK)
                {
                    fprintf(stderr, "FAIL SurfaceFlip null\n");
                    exitCode = 1;
                }
                if (exitCode == 0 && surface->Flip(surface, 0) != DD_OK)
                {
                    fprintf(stderr, "FAIL SurfaceFlip override\n");
                    exitCode = 1;
                }
                if (surface->Release() != 0) { fprintf(stderr, "FAIL SurfaceFlip surface release\n"); exitCode = 1; }
                surface = NULL;
            }
            if (dd7->Release() != 0) { fprintf(stderr, "FAIL SurfaceFlip dd7 release\n"); exitCode = 1; }
            dd7 = NULL;
        }
        DestroyWindow(hWnd);
        if (exitCode != 0) { UnregisterClassA(windowClassName, hInstance); return 1; }
    }


    UnregisterClassA(windowClassName, hInstance);
    return exitCode;
}

static int testPrimarySurfaceFlip(HMODULE hModule)
{
    if (getenv("CI") != NULL)
    {
        fprintf(stderr, "SKIP PrimarySurfaceFlip (CI)\n");
        fflush(stderr);
        return 0;
    }

    DirectDrawCreateExProc createEx = reinterpret_cast<DirectDrawCreateExProc>(
        GetProcAddress(hModule, "DirectDrawCreateEx"));
    if (createEx == NULL) return 1;

    const char* const windowClassName = "DxEmuSmokePrimaryFlipRgbWindow";
    HINSTANCE hInstance = GetModuleHandleA(NULL);
    WNDCLASSA windowClass = {};
    windowClass.lpfnWndProc = DefWindowProcA;
    windowClass.hInstance = hInstance;
    windowClass.lpszClassName = windowClassName;
    if (RegisterClassA(&windowClass) == 0) return 1;

    HWND hWnd = CreateWindowExA(0, windowClassName, "test", WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 64, 64, NULL, NULL, hInstance, NULL);
    if (hWnd == NULL) { UnregisterClassA(windowClassName, hInstance); return 1; }

    IDirectDraw7* dd7 = NULL;
    IDirectDrawSurface7* primary = NULL;
    int exitCode = 1;

    do
    {
        HRESULT hResult = createEx(NULL, reinterpret_cast<LPVOID*>(&dd7), IID_IDirectDraw7, NULL);
        if (FAILED(hResult) || dd7 == NULL) break;
        if (FAILED(dd7->SetCooperativeLevel(hWnd, DDSCL_NORMAL))) break;

        DDSURFACEDESC2 desc = {};
        desc.dwSize = sizeof(desc);
        desc.dwFlags = DDSD_CAPS | DDSD_WIDTH | DDSD_HEIGHT | DDSD_PIXELFORMAT | DDSD_BACKBUFFERCOUNT;
        desc.dwWidth = 16;
        desc.dwHeight = 16;
        desc.dwBackBufferCount = 1;
        desc.ddsCaps.dwCaps = DDSCAPS_PRIMARYSURFACE | DDSCAPS_FLIP | DDSCAPS_COMPLEX;
        desc.ddpfPixelFormat.dwSize = sizeof(desc.ddpfPixelFormat);
        desc.ddpfPixelFormat.dwFlags = DDPF_RGB;
        desc.ddpfPixelFormat.dwRGBBitCount = 32;

        if (FAILED(dd7->CreateSurface(&desc, &primary, NULL)) || primary == NULL) break;

        DDSCAPS2 backCaps = {};
        backCaps.dwCaps = DDSCAPS_BACKBUFFER;
        IDirectDrawSurface7* backbuffer = NULL;
        if (FAILED(primary->GetAttachedSurface(&backCaps, &backbuffer)) || backbuffer == NULL) break;

        DDSURFACEDESC2 bdesc = {};
        bdesc.dwSize = sizeof(bdesc);
        if (FAILED(backbuffer->Lock(NULL, &bdesc, DDLOCK_WAIT, NULL)) || bdesc.lpSurface == NULL)
        {
            backbuffer->Release();
            backbuffer = NULL;
            break;
        }
        DWORD* bpixels = reinterpret_cast<DWORD*>(bdesc.lpSurface);
        for (int y = 0; y < 16; y++)
            for (int x = 0; x < 16; x++)
                bpixels[y * (bdesc.lPitch / 4) + x] = 0x12345678u;
        backbuffer->Unlock(NULL);

        if (primary->Flip(NULL, DDFLIP_WAIT) != DD_OK)
        {
            backbuffer->Release();
            backbuffer = NULL;
            break;
        }

        DDSURFACEDESC2 pdesc = {};
        pdesc.dwSize = sizeof(pdesc);
        if (FAILED(primary->Lock(NULL, &pdesc, DDLOCK_WAIT, NULL)) || pdesc.lpSurface == NULL)
        {
            backbuffer->Release();
            backbuffer = NULL;
            break;
        }
        DWORD flipped = *reinterpret_cast<DWORD*>(pdesc.lpSurface);
        primary->Unlock(NULL);
        if (flipped != 0x12345678u)
        {
            fprintf(stderr, "FAIL PrimarySurfaceFlip rgb pixel 0x%08x\n", flipped);
            backbuffer->Release();
            backbuffer = NULL;
            break;
        }

        backbuffer->Release();
        backbuffer = NULL;

        if (primary->Release() != 0) break;
        primary = NULL;
        if (dd7->Release() != 0) break;
        dd7 = NULL;

        exitCode = 0;
    } while (false);

    if (primary != NULL) primary->Release();
    if (dd7 != NULL) dd7->Release();
    DestroyWindow(hWnd);
    UnregisterClassA(windowClassName, hInstance);
    return exitCode;
}

static int testPrimarySurfaceFlipPalettized(HMODULE hModule)
{
    if (getenv("CI") != NULL)
    {
        fprintf(stderr, "SKIP PrimarySurfaceFlipPalettized (CI)\n");
        fflush(stderr);
        return 0;
    }

    DirectDrawCreateExProc createEx = reinterpret_cast<DirectDrawCreateExProc>(
        GetProcAddress(hModule, "DirectDrawCreateEx"));
    if (createEx == NULL) return 1;

    const char* const windowClassName = "DxEmuSmokePrimaryFlipWindow";
    HINSTANCE hInstance = GetModuleHandleA(NULL);
    WNDCLASSA windowClass = {};
    windowClass.lpfnWndProc = DefWindowProcA;
    windowClass.hInstance = hInstance;
    windowClass.lpszClassName = windowClassName;
    if (RegisterClassA(&windowClass) == 0) return 1;

    HWND hWnd = CreateWindowExA(0, windowClassName, "test", WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 64, 64, NULL, NULL, hInstance, NULL);
    if (hWnd == NULL) { UnregisterClassA(windowClassName, hInstance); return 1; }

    IDirectDraw7* dd7 = NULL;
    IDirectDrawSurface7* primary = NULL;
    int exitCode = 1;

    do
    {
        HRESULT hResult = createEx(NULL, reinterpret_cast<LPVOID*>(&dd7), IID_IDirectDraw7, NULL);
        if (FAILED(hResult) || dd7 == NULL) break;
        if (FAILED(dd7->SetCooperativeLevel(hWnd, DDSCL_NORMAL))) break;

        DDSURFACEDESC2 desc = {};
        desc.dwSize = sizeof(desc);
        desc.dwFlags = DDSD_CAPS | DDSD_WIDTH | DDSD_HEIGHT | DDSD_PIXELFORMAT | DDSD_BACKBUFFERCOUNT;
        desc.dwWidth = 16;
        desc.dwHeight = 16;
        desc.dwBackBufferCount = 1;
        desc.ddsCaps.dwCaps = DDSCAPS_PRIMARYSURFACE | DDSCAPS_FLIP | DDSCAPS_COMPLEX;
        desc.ddpfPixelFormat.dwSize = sizeof(desc.ddpfPixelFormat);
        desc.ddpfPixelFormat.dwFlags = DDPF_RGB | DDPF_PALETTEINDEXED8;
        desc.ddpfPixelFormat.dwRGBBitCount = 8;

        if (FAILED(dd7->CreateSurface(&desc, &primary, NULL)) || primary == NULL) break;

        DDSCAPS2 backCaps = {};
        backCaps.dwCaps = DDSCAPS_BACKBUFFER;
        IDirectDrawSurface7* backbuffer = NULL;
        if (FAILED(primary->GetAttachedSurface(&backCaps, &backbuffer)) || backbuffer == NULL) break;

        DDSURFACEDESC2 bdesc = {};
        bdesc.dwSize = sizeof(bdesc);
        if (FAILED(backbuffer->Lock(NULL, &bdesc, DDLOCK_WAIT, NULL)) || bdesc.lpSurface == NULL)
        {
            backbuffer->Release();
            backbuffer = NULL;
            break;
        }
        unsigned char* bpixels = reinterpret_cast<unsigned char*>(bdesc.lpSurface);
        for (int y = 0; y < 16; y++)
            for (int x = 0; x < 16; x++)
                bpixels[y * bdesc.lPitch + x] = 0x5Au;
        backbuffer->Unlock(NULL);

        if (primary->Flip(NULL, DDFLIP_WAIT) != DD_OK)
        {
            backbuffer->Release();
            backbuffer = NULL;
            break;
        }

        DDSURFACEDESC2 pdesc = {};
        pdesc.dwSize = sizeof(pdesc);
        if (FAILED(primary->Lock(NULL, &pdesc, DDLOCK_WAIT, NULL)) || pdesc.lpSurface == NULL)
        {
            backbuffer->Release();
            backbuffer = NULL;
            break;
        }
        unsigned char flipped = *reinterpret_cast<unsigned char*>(pdesc.lpSurface);
        primary->Unlock(NULL);
        if (flipped != 0x5Au)
        {
            fprintf(stderr, "FAIL PrimarySurfaceFlipPalettized pixel 0x%02x\n", flipped);
            backbuffer->Release();
            backbuffer = NULL;
            break;
        }

        backbuffer->Release();
        backbuffer = NULL;

        if (primary->Release() != 0) break;
        primary = NULL;
        if (dd7->Release() != 0) break;
        dd7 = NULL;

        exitCode = 0;
    } while (false);

    if (primary != NULL) primary->Release();
    if (dd7 != NULL) dd7->Release();
    DestroyWindow(hWnd);
    UnregisterClassA(windowClassName, hInstance);
    return exitCode;
}

static IDirectDrawSurface7* smokeCreateSurface(IDirectDraw7* dd7, DWORD width, DWORD height, DWORD bpp)
{
    DDSURFACEDESC2 desc = {};
    desc.dwSize = sizeof(desc);
    desc.dwFlags = DDSD_CAPS | DDSD_WIDTH | DDSD_HEIGHT | DDSD_PIXELFORMAT;
    desc.dwWidth = width;
    desc.dwHeight = height;
    desc.ddsCaps.dwCaps = DDSCAPS_OFFSCREENPLAIN;
    desc.ddpfPixelFormat.dwSize = sizeof(desc.ddpfPixelFormat);
    if (bpp == 8)
    {
        desc.ddpfPixelFormat.dwFlags = DDPF_RGB | DDPF_PALETTEINDEXED8;
        desc.ddpfPixelFormat.dwRGBBitCount = 8;
    }
    else if (bpp == 16)
    {
        desc.ddpfPixelFormat.dwFlags = DDPF_RGB;
        desc.ddpfPixelFormat.dwRGBBitCount = 16;
        desc.ddpfPixelFormat.dwRBitMask = 0xF800;
        desc.ddpfPixelFormat.dwGBitMask = 0x07E0;
        desc.ddpfPixelFormat.dwBBitMask = 0x001F;
    }
    else if (bpp == 24)
    {
        desc.ddpfPixelFormat.dwFlags = DDPF_RGB;
        desc.ddpfPixelFormat.dwRGBBitCount = 24;
        desc.ddpfPixelFormat.dwRBitMask = 0xFF0000;
        desc.ddpfPixelFormat.dwGBitMask = 0x00FF00;
        desc.ddpfPixelFormat.dwBBitMask = 0x0000FF;
    }
    else
    {
        desc.ddpfPixelFormat.dwFlags = DDPF_RGB;
        desc.ddpfPixelFormat.dwRGBBitCount = 32;
        desc.ddpfPixelFormat.dwRBitMask = 0x00FF0000;
        desc.ddpfPixelFormat.dwGBitMask = 0x0000FF00;
        desc.ddpfPixelFormat.dwBBitMask = 0x000000FF;
    }
    IDirectDrawSurface7* surface = NULL;
    if (FAILED(dd7->CreateSurface(&desc, &surface, NULL))) return NULL;
    return surface;
}

static void smokeWritePixelAt(BYTE* base, DWORD pitch, DWORD x, DWORD y, DWORD bpp, DWORD value)
{
    BYTE* p = base + y * pitch + x * (bpp / 8);
    if (bpp == 8) *p = (BYTE)value;
    else if (bpp == 16) *reinterpret_cast<WORD*>(p) = (WORD)value;
    else if (bpp == 24) { p[0] = (BYTE)value; p[1] = (BYTE)(value >> 8); p[2] = (BYTE)(value >> 16); }
    else *reinterpret_cast<DWORD*>(p) = value;
}

static DWORD smokeReadPixelAt(const BYTE* base, DWORD pitch, DWORD x, DWORD y, DWORD bpp)
{
    const BYTE* p = base + y * pitch + x * (bpp / 8);
    if (bpp == 8) return *p;
    if (bpp == 16) return *reinterpret_cast<const WORD*>(p);
    if (bpp == 24) return p[0] | (p[1] << 8) | (p[2] << 16);
    return *reinterpret_cast<const DWORD*>(p);
}

static int smokeFillSurface(IDirectDrawSurface7* surface, DWORD bpp, DWORD value)
{
    DDSURFACEDESC2 locked = {};
    locked.dwSize = sizeof(locked);
    if (surface->Lock(NULL, &locked, DDLOCK_WAIT, NULL) != DD_OK) return 0;
    for (DWORD y = 0; y < locked.dwHeight; y++)
        for (DWORD x = 0; x < locked.dwWidth; x++)
            smokeWritePixelAt(reinterpret_cast<BYTE*>(locked.lpSurface), locked.lPitch, x, y, bpp, value);
    return surface->Unlock(NULL) == DD_OK;
}

static HRESULT smokeColorFill(IDirectDrawSurface7* surface, RECT* rect, DWORD color)
{
    DDBLTFX fx = {};
    fx.dwSize = sizeof(fx);
    fx.dwFillColor = color;
    return surface->Blt(rect, NULL, NULL, DDBLT_COLORFILL | DDBLT_WAIT, &fx);
}

static int smokeWritePixel(IDirectDrawSurface7* surface, DWORD x, DWORD y, DWORD bpp, DWORD value)
{
    DDSURFACEDESC2 locked = {};
    locked.dwSize = sizeof(locked);
    if (surface->Lock(NULL, &locked, DDLOCK_WAIT, NULL) != DD_OK) return 0;
    smokeWritePixelAt(reinterpret_cast<BYTE*>(locked.lpSurface), locked.lPitch, x, y, bpp, value);
    return surface->Unlock(NULL) == DD_OK;
}

static DWORD smokeReadPixel(IDirectDrawSurface7* surface, DWORD x, DWORD y, DWORD bpp)
{
    DDSURFACEDESC2 locked = {};
    locked.dwSize = sizeof(locked);
    if (surface->Lock(NULL, &locked, DDLOCK_WAIT | DDLOCK_READONLY, NULL) != DD_OK) return 0xDEADBEEF;
    DWORD value = smokeReadPixelAt(reinterpret_cast<const BYTE*>(locked.lpSurface), locked.lPitch, x, y, bpp);
    surface->Unlock(NULL);
    return value;
}

static int smokeExpectPixel(IDirectDrawSurface7* surface, DWORD bpp, DWORD x, DWORD y,
    DWORD expected, const char* label)
{
    DWORD actual = smokeReadPixel(surface, x, y, bpp);
    if ((actual & 0x00FFFFFF) != (expected & 0x00FFFFFF))
    {
        fprintf(stderr, "FAIL %s: pixel (%lu,%lu) expected 0x%08lx got 0x%08lx", label,
            (unsigned long)x, (unsigned long)y, (unsigned long)expected, (unsigned long)actual);
        return 0;
    }
    return 1;
}

static int smokeExpectPixelExact(IDirectDrawSurface7* surface, DWORD bpp, DWORD x, DWORD y,
    DWORD expected, const char* label)
{
    DWORD actual = smokeReadPixel(surface, x, y, bpp);
    if (actual != expected)
    {
        fprintf(stderr, "FAIL %s: pixel (%lu,%lu) expected 0x%08lx got 0x%08lx", label,
            (unsigned long)x, (unsigned long)y, (unsigned long)expected, (unsigned long)actual);
        return 0;
    }
    return 1;
}

static int testSurfaceSelfBlit(HMODULE hModule)
{
    if (getenv("CI") != NULL)
    {
        fprintf(stderr, "SKIP SurfaceSelfBlit (CI)\n");
        fflush(stderr);
        return 0;
    }

    DirectDrawCreateExProc createEx = reinterpret_cast<DirectDrawCreateExProc>(
        GetProcAddress(hModule, "DirectDrawCreateEx"));
    if (createEx == NULL) return 1;

    const char* const windowClassName = "DxEmuSmokeSurfaceSelfBlitWindow";
    HINSTANCE hInstance = GetModuleHandleA(NULL);
    WNDCLASSA windowClass = {};
    windowClass.lpfnWndProc = DefWindowProcA;
    windowClass.hInstance = hInstance;
    windowClass.lpszClassName = windowClassName;
    if (RegisterClassA(&windowClass) == 0) return 1;

    HWND hWnd = CreateWindowExA(0, windowClassName, "test", WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 64, 64, NULL, NULL, hInstance, NULL);
    if (hWnd == NULL) { UnregisterClassA(windowClassName, hInstance); return 1; }

    IDirectDraw7* dd7 = NULL;
    IDirectDrawSurface7* surface = NULL;
    int exitCode = 1;

    do
    {
        HRESULT hResult = createEx(NULL, reinterpret_cast<LPVOID*>(&dd7), IID_IDirectDraw7, NULL);
        if (FAILED(hResult) || dd7 == NULL) break;
        dd7->SetCooperativeLevel(hWnd, DDSCL_NORMAL);

        surface = smokeCreateSurface(dd7, 8, 8, 32);
        if (surface == NULL) break;

        DDSURFACEDESC2 locked = {};
        locked.dwSize = sizeof(locked);
        if (surface->Lock(NULL, &locked, DDLOCK_WAIT, NULL) != DD_OK) break;
        for (DWORD y = 0; y < 8; y++)
            for (DWORD x = 0; x < 8; x++)
                smokeWritePixelAt(reinterpret_cast<BYTE*>(locked.lpSurface), locked.lPitch, x, y, 32, 0x00010000 + x * 0x100 + y);
        if (surface->Unlock(NULL) != DD_OK) break;

        RECT srcRect = { 0, 0, 4, 4 };
        RECT dstRect = { 4, 4, 8, 8 };
        if (surface->Blt(&dstRect, surface, &srcRect, DDBLT_WAIT, NULL) != DD_OK) break;
        if (!smokeExpectPixel(surface, 32, 4, 4, 0x00010000, "SelfBlit first")) break;
        if (!smokeExpectPixel(surface, 32, 7, 7, 0x00010303, "SelfBlit last")) break;
        if (!smokeExpectPixel(surface, 32, 0, 0, 0x00010000, "SelfBlit source first")) break;
        if (!smokeExpectPixel(surface, 32, 3, 3, 0x00010303, "SelfBlit source last")) break;
        if (!smokeExpectPixel(surface, 32, 7, 0, 0x00010700, "SelfBlit untouched")) break;

        // Overlapping self-blit must read the original pixels, not already written ones.
        if (!smokeFillSurface(surface, 32, 0x00112233)) break;
        if (!smokeWritePixel(surface, 0, 0, 32, 0x00000001)) break;
        if (!smokeWritePixel(surface, 1, 0, 32, 0x00000002)) break;
        if (!smokeWritePixel(surface, 0, 1, 32, 0x00000005)) break;
        if (!smokeWritePixel(surface, 1, 1, 32, 0x00000006)) break;
        if (!smokeWritePixel(surface, 3, 3, 32, 0x0000000F)) break;

        RECT overlapSrc = { 0, 0, 4, 4 };
        RECT overlapDst = { 1, 1, 5, 5 };
        if (surface->Blt(&overlapDst, surface, &overlapSrc, DDBLT_WAIT, NULL) != DD_OK) break;
        if (!smokeExpectPixel(surface, 32, 1, 1, 0x00000001, "SelfOverlap first")) break;
        if (!smokeExpectPixel(surface, 32, 2, 2, 0x00000006, "SelfOverlap diagonal")) break;
        if (!smokeExpectPixel(surface, 32, 4, 4, 0x0000000F, "SelfOverlap last")) break;
        if (!smokeExpectPixel(surface, 32, 0, 0, 0x00000001, "SelfOverlap source")) break;
        if (!smokeExpectPixel(surface, 32, 5, 5, 0x00112233, "SelfOverlap outside")) break;

        // Destination color-key self-blit must test the old destination pixels.
        DDCOLORKEY destKey = {};
        destKey.dwColorSpaceLowValue = 0x000000AA;
        destKey.dwColorSpaceHighValue = 0x000000AA;
        if (surface->SetColorKey(DDCKEY_DESTBLT, &destKey) != DD_OK) break;
        if (!smokeFillSurface(surface, 32, 0x00000010)) break;
        if (!smokeWritePixel(surface, 0, 0, 32, 0x00000055)) break;
        if (!smokeWritePixel(surface, 1, 1, 32, 0x000000AA)) break;
        if (!smokeWritePixel(surface, 2, 2, 32, 0x00000099)) break;
        if (!smokeWritePixel(surface, 3, 3, 32, 0x000000CC)) break;
        if (surface->Blt(&overlapDst, surface, &overlapSrc, DDBLT_WAIT | DDBLT_KEYDEST, NULL) != DD_OK) break;
        if (!smokeExpectPixel(surface, 32, 1, 1, 0x000000AA, "SelfDestKey preserved")) break;
        if (!smokeExpectPixel(surface, 32, 2, 2, 0x000000AA, "SelfDestKey copied")) break;
        if (!smokeExpectPixel(surface, 32, 3, 3, 0x00000099, "SelfDestKey overwritten")) break;
        if (!smokeExpectPixel(surface, 32, 4, 4, 0x000000CC, "SelfDestKey last")) break;
        if (!smokeExpectPixel(surface, 32, 0, 0, 0x00000055, "SelfDestKey source")) break;

        if (surface->Release() != 0) break;
        surface = NULL;
        if (dd7->Release() != 0) break;
        dd7 = NULL;

        exitCode = 0;
    } while (false);

    if (surface != NULL) surface->Release();
    if (dd7 != NULL) dd7->Release();
    DestroyWindow(hWnd);
    UnregisterClassA(windowClassName, hInstance);
    return exitCode;
}

static int testBlitInvalidParams(HMODULE hModule)
{
    if (getenv("CI") != NULL)
    {
        fprintf(stderr, "SKIP BlitInvalidParams (CI)\n");
        fflush(stderr);
        return 0;
    }

    DirectDrawCreateExProc createEx = reinterpret_cast<DirectDrawCreateExProc>(
        GetProcAddress(hModule, "DirectDrawCreateEx"));
    if (createEx == NULL) return 1;

    const char* const windowClassName = "DxEmuSmokeBlitInvalidParamsWindow";
    HINSTANCE hInstance = GetModuleHandleA(NULL);
    WNDCLASSA windowClass = {};
    windowClass.lpfnWndProc = DefWindowProcA;
    windowClass.hInstance = hInstance;
    windowClass.lpszClassName = windowClassName;
    if (RegisterClassA(&windowClass) == 0) return 1;

    HWND hWnd = CreateWindowExA(0, windowClassName, "test", WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 64, 64, NULL, NULL, hInstance, NULL);
    if (hWnd == NULL) { UnregisterClassA(windowClassName, hInstance); return 1; }

    IDirectDraw7* dd7 = NULL;
    IDirectDrawSurface7* src = NULL;
    IDirectDrawSurface7* dst = NULL;
    int exitCode = 1;

    do
    {
        HRESULT hResult = createEx(NULL, reinterpret_cast<LPVOID*>(&dd7), IID_IDirectDraw7, NULL);
        if (FAILED(hResult) || dd7 == NULL) break;
        dd7->SetCooperativeLevel(hWnd, DDSCL_NORMAL);

        src = smokeCreateSurface(dd7, 8, 8, 32);
        dst = smokeCreateSurface(dd7, 8, 8, 32);
        if (src == NULL || dst == NULL) break;

        RECT validRect = { 0, 0, 4, 4 };
        RECT invertedRect = { 4, 4, 2, 2 };
        RECT outsideSrcRect = { -1, 0, 4, 4 };
        DDCOLORKEY colorKey = {};

        if (src->GetColorKey(DDCKEY_SRCBLT, &colorKey) != DDERR_NOCOLORKEY) { fprintf(stderr, "FAIL GetColorKey missing src key\n"); break; }
        if (dst->GetColorKey(DDCKEY_DESTBLT, &colorKey) != DDERR_NOCOLORKEY) { fprintf(stderr, "FAIL GetColorKey missing dest key\n"); break; }
        if (dst->Blt(NULL, NULL, NULL, DDBLT_WAIT, NULL) != DDERR_INVALIDPARAMS) { fprintf(stderr, "FAIL Blt null source\n"); break; }
        if (dst->Blt(NULL, NULL, NULL, DDBLT_COLORFILL | DDBLT_WAIT, NULL) != DDERR_INVALIDPARAMS) { fprintf(stderr, "FAIL Blt colorfill null fx\n"); break; }
        if (dst->Blt(&invertedRect, src, &validRect, DDBLT_WAIT, NULL) != DDERR_INVALIDRECT) { fprintf(stderr, "FAIL Blt inverted dest\n"); break; }
        if (dst->Blt(&validRect, src, &invertedRect, DDBLT_WAIT, NULL) != DDERR_INVALIDRECT) { fprintf(stderr, "FAIL Blt inverted src\n"); break; }
        if (dst->Blt(&validRect, src, &outsideSrcRect, DDBLT_WAIT, NULL) != DDERR_INVALIDRECT) { fprintf(stderr, "FAIL Blt outside src\n"); break; }
        if (dst->Blt(NULL, src, NULL, DDBLT_WAIT | DDBLT_KEYSRC, NULL) != DDERR_NOCOLORKEY) { fprintf(stderr, "FAIL Blt missing src key\n"); break; }
        if (dst->Blt(NULL, src, NULL, DDBLT_WAIT | DDBLT_KEYDEST, NULL) != DDERR_NOCOLORKEY) { fprintf(stderr, "FAIL Blt missing dest key\n"); break; }
        if (dst->Blt(NULL, src, NULL, DDBLT_WAIT | DDBLT_KEYSRCOVERRIDE, NULL) != DDERR_INVALIDPARAMS) { fprintf(stderr, "FAIL Blt src key override null fx\n"); break; }
        if (dst->BltFast(0, 0, src, &outsideSrcRect, DDBLTFAST_WAIT) != DDERR_INVALIDRECT) { fprintf(stderr, "FAIL BltFast outside src\n"); break; }

        if (src->Release() != 0) break;
        src = NULL;
        if (dst->Release() != 0) break;
        dst = NULL;
        if (dd7->Release() != 0) break;
        dd7 = NULL;

        exitCode = 0;
    } while (false);

    if (src != NULL) src->Release();
    if (dst != NULL) dst->Release();
    if (dd7 != NULL) dd7->Release();
    DestroyWindow(hWnd);
    UnregisterClassA(windowClassName, hInstance);
    return exitCode;
}

static int testBlit32BitAlpha(HMODULE hModule)
{
    if (getenv("CI") != NULL)
    {
        fprintf(stderr, "SKIP Blit32BitAlpha (CI)\n");
        fflush(stderr);
        return 0;
    }

    DirectDrawCreateExProc createEx = reinterpret_cast<DirectDrawCreateExProc>(
        GetProcAddress(hModule, "DirectDrawCreateEx"));
    if (createEx == NULL) return 1;

    const char* const windowClassName = "DxEmuSmokeBlit32BitAlphaWindow";
    HINSTANCE hInstance = GetModuleHandleA(NULL);
    WNDCLASSA windowClass = {};
    windowClass.lpfnWndProc = DefWindowProcA;
    windowClass.hInstance = hInstance;
    windowClass.lpszClassName = windowClassName;
    if (RegisterClassA(&windowClass) == 0) return 1;

    HWND hWnd = CreateWindowExA(0, windowClassName, "test", WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 64, 64, NULL, NULL, hInstance, NULL);
    if (hWnd == NULL) { UnregisterClassA(windowClassName, hInstance); return 1; }

    IDirectDraw7* dd7 = NULL;
    IDirectDrawSurface7* src = NULL;
    IDirectDrawSurface7* dst = NULL;
    int exitCode = 1;

    do
    {
        HRESULT hResult = createEx(NULL, reinterpret_cast<LPVOID*>(&dd7), IID_IDirectDraw7, NULL);
        if (FAILED(hResult) || dd7 == NULL) break;
        dd7->SetCooperativeLevel(hWnd, DDSCL_NORMAL);

        src = smokeCreateSurface(dd7, 8, 8, 32);
        dst = smokeCreateSurface(dd7, 8, 8, 32);
        if (src == NULL || dst == NULL) break;

        if (!smokeFillSurface(src, 32, 0xA1B2C3D4)) break;
        if (!smokeWritePixel(src, 0, 0, 32, 0x11223344)) break;
        if (!smokeWritePixel(src, 1, 0, 32, 0x80A1B2C3)) break;
        if (!smokeFillSurface(dst, 32, 0x55667788)) break;

        if (dst->Blt(NULL, src, NULL, DDBLT_WAIT, NULL) != DD_OK) break;
        if (!smokeExpectPixelExact(dst, 32, 0, 0, 0x11223344, "Alpha32 first")) break;
        if (!smokeExpectPixelExact(dst, 32, 1, 0, 0x80A1B2C3, "Alpha32 second")) break;
        if (!smokeExpectPixelExact(dst, 32, 7, 7, 0xA1B2C3D4, "Alpha32 last")) break;

        RECT srcRect = { 0, 0, 2, 2 };
        RECT dstRect = { 4, 4, 6, 6 };
        if (dst->Blt(&dstRect, src, &srcRect, DDBLT_WAIT, NULL) != DD_OK) break;
        if (!smokeExpectPixelExact(dst, 32, 4, 4, 0x11223344, "Alpha32 rect first")) break;
        if (!smokeExpectPixelExact(dst, 32, 5, 5, 0xA1B2C3D4, "Alpha32 rect last")) break;
        if (!smokeExpectPixelExact(dst, 32, 6, 6, 0xA1B2C3D4, "Alpha32 rect outside")) break;

        if (dst->Release() != 0) break;
        dst = NULL;
        if (src->Release() != 0) break;
        src = NULL;
        if (dd7->Release() != 0) break;
        dd7 = NULL;

        exitCode = 0;
    } while (false);

    if (dst != NULL) dst->Release();
    if (src != NULL) src->Release();
    if (dd7 != NULL) dd7->Release();
    DestroyWindow(hWnd);
    UnregisterClassA(windowClassName, hInstance);
    return exitCode;
}

static IDirectDrawSurface7* smokeCreateZBufferSurface(IDirectDraw7* dd7, DWORD width, DWORD height, DWORD bpp)
{
    DDSURFACEDESC2 desc = {};
    desc.dwSize = sizeof(desc);
    desc.dwFlags = DDSD_CAPS | DDSD_WIDTH | DDSD_HEIGHT | DDSD_PIXELFORMAT;
    desc.dwWidth = width;
    desc.dwHeight = height;
    desc.ddsCaps.dwCaps = DDSCAPS_ZBUFFER;
    desc.ddpfPixelFormat.dwSize = sizeof(desc.ddpfPixelFormat);
    desc.ddpfPixelFormat.dwFlags = DDPF_ZBUFFER;
    desc.ddpfPixelFormat.dwRGBBitCount = bpp;
    desc.ddpfPixelFormat.dwZBufferBitDepth = bpp;
    IDirectDrawSurface7* surface = NULL;
    if (FAILED(dd7->CreateSurface(&desc, &surface, NULL))) return NULL;
    return surface;
}

static int testSubRectBlit(HMODULE hModule)
{
    DirectDrawCreateExProc createEx = reinterpret_cast<DirectDrawCreateExProc>(
        GetProcAddress(hModule, "DirectDrawCreateEx"));
    if (createEx == NULL) return 1;

    const char* const windowClassName = "DxEmuSmokeSubRectBlitWindow";
    HINSTANCE hInstance = GetModuleHandleA(NULL);
    WNDCLASSA windowClass = {};
    windowClass.lpfnWndProc = DefWindowProcA;
    windowClass.hInstance = hInstance;
    windowClass.lpszClassName = windowClassName;
    if (RegisterClassA(&windowClass) == 0) return 1;

    HWND hWnd = CreateWindowExA(0, windowClassName, "test", WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 64, 64, NULL, NULL, hInstance, NULL);
    if (hWnd == NULL) { UnregisterClassA(windowClassName, hInstance); return 1; }

    IDirectDraw7* dd7 = NULL;
    IDirectDrawSurface7* surface = NULL;
    int exitCode = 1;

    do
    {
        HRESULT hResult = createEx(NULL, reinterpret_cast<LPVOID*>(&dd7), IID_IDirectDraw7, NULL);
        if (FAILED(hResult) || dd7 == NULL) break;
        dd7->SetCooperativeLevel(hWnd, DDSCL_NORMAL);

        surface = smokeCreateSurface(dd7, 8, 8, 32);
        if (surface == NULL) break;

        if (!smokeFillSurface(surface, 32, 0x00000000)) break;

        // Lock a sub-rectangle and fill it with a marker.
        RECT subRect = { 2, 2, 6, 6 };
        DDSURFACEDESC2 locked = {};
        locked.dwSize = sizeof(locked);
        if (surface->Lock(&subRect, &locked, DDLOCK_WAIT, NULL) != DD_OK) break;
        for (DWORD y = 0; y < 4; y++)
            for (DWORD x = 0; x < 4; x++)
                smokeWritePixelAt(reinterpret_cast<BYTE*>(locked.lpSurface), locked.lPitch, x, y, 32, 0x00ABCDEF);
        if (surface->Unlock(NULL) != DD_OK) break;

        // Verify the sub-rect pixels and untouched background.
        {
            DDSURFACEDESC2 l2 = {};
            l2.dwSize = sizeof(l2);
            if (surface->Lock(NULL, &l2, DDLOCK_WAIT, NULL) != DD_OK) break;
            if (smokeReadPixelAt(reinterpret_cast<const BYTE*>(l2.lpSurface), l2.lPitch, 2, 2, 32) != 0x00ABCDEF) { surface->Unlock(NULL); break; }
            if (smokeReadPixelAt(reinterpret_cast<const BYTE*>(l2.lpSurface), l2.lPitch, 5, 5, 32) != 0x00ABCDEF) { surface->Unlock(NULL); break; }
            if (smokeReadPixelAt(reinterpret_cast<const BYTE*>(l2.lpSurface), l2.lPitch, 0, 0, 32) != 0x00000000) { surface->Unlock(NULL); break; }
            surface->Unlock(NULL);
        }

        // Blit the sub-rect to a non-overlapping destination.
        RECT srcRect = { 2, 2, 6, 6 };
        RECT dstRect = { 4, 4, 8, 8 };
        if (surface->Blt(&dstRect, surface, &srcRect, DDBLT_WAIT, NULL) != DD_OK) break;

        {
            DDSURFACEDESC2 l3 = {};
            l3.dwSize = sizeof(l3);
            if (surface->Lock(NULL, &l3, DDLOCK_WAIT, NULL) != DD_OK) break;
            if (smokeReadPixelAt(reinterpret_cast<const BYTE*>(l3.lpSurface), l3.lPitch, 4, 4, 32) != 0x00ABCDEF) { surface->Unlock(NULL); break; }
            if (smokeReadPixelAt(reinterpret_cast<const BYTE*>(l3.lpSurface), l3.lPitch, 7, 7, 32) != 0x00ABCDEF) { surface->Unlock(NULL); break; }
            surface->Unlock(NULL);
        }

        exitCode = 0;
    } while (0);

    if (surface != NULL) surface->Release();
    if (dd7 != NULL) dd7->Release();
    UnregisterClassA(windowClassName, hInstance);
    return exitCode;
}

static int testGetDC(HMODULE hModule)
{
    DirectDrawCreateExProc createEx = reinterpret_cast<DirectDrawCreateExProc>(
        GetProcAddress(hModule, "DirectDrawCreateEx"));
    if (createEx == NULL) return 1;

    const char* const windowClassName = "DxEmuSmokeGetDCWindow";
    HINSTANCE hInstance = GetModuleHandleA(NULL);
    WNDCLASSA windowClass = {};
    windowClass.lpfnWndProc = DefWindowProcA;
    windowClass.hInstance = hInstance;
    windowClass.lpszClassName = windowClassName;
    if (RegisterClassA(&windowClass) == 0) return 1;

    HWND hWnd = CreateWindowExA(0, windowClassName, "test", WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 64, 64, NULL, NULL, hInstance, NULL);
    if (hWnd == NULL) { UnregisterClassA(windowClassName, hInstance); return 1; }

    IDirectDraw7* dd7 = NULL;
    IDirectDrawSurface7* surface = NULL;
    int exitCode = 1;

    do
    {
        HRESULT hResult = createEx(NULL, reinterpret_cast<LPVOID*>(&dd7), IID_IDirectDraw7, NULL);
        if (FAILED(hResult) || dd7 == NULL) break;
        dd7->SetCooperativeLevel(hWnd, DDSCL_NORMAL);

        surface = smokeCreateSurface(dd7, 8, 8, 32);
        if (surface == NULL) break;

        HDC hDC = NULL;
        if (surface->GetDC(&hDC) != DD_OK || hDC == NULL) break;
        SetPixel(hDC, 2, 2, RGB(255, 0, 0));
        if (surface->ReleaseDC(hDC) != DD_OK) break;

        DDSURFACEDESC2 locked = {};
        locked.dwSize = sizeof(locked);
        if (surface->Lock(NULL, &locked, DDLOCK_WAIT, NULL) != DD_OK) break;
        DWORD pixel = smokeReadPixelAt(reinterpret_cast<const BYTE*>(locked.lpSurface), locked.lPitch, 2, 2, 32);
        surface->Unlock(NULL);
        if (pixel == 0) break;

        exitCode = 0;
    } while (0);

    if (surface != NULL) surface->Release();
    if (dd7 != NULL) dd7->Release();
    UnregisterClassA(windowClassName, hInstance);
    return exitCode;
}

static int testSurfacePadding(HMODULE hModule)
{
    DirectDrawCreateExProc createEx = reinterpret_cast<DirectDrawCreateExProc>(
        GetProcAddress(hModule, "DirectDrawCreateEx"));
    if (createEx == NULL) return 1;

    const char* const windowClassName = "DxEmuSmokeSurfacePaddingWindow";
    HINSTANCE hInstance = GetModuleHandleA(NULL);
    WNDCLASSA windowClass = {};
    windowClass.lpfnWndProc = DefWindowProcA;
    windowClass.hInstance = hInstance;
    windowClass.lpszClassName = windowClassName;
    if (RegisterClassA(&windowClass) == 0) return 1;

    HWND hWnd = CreateWindowExA(0, windowClassName, "test", WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 64, 64, NULL, NULL, hInstance, NULL);
    if (hWnd == NULL) { UnregisterClassA(windowClassName, hInstance); return 1; }

    IDirectDraw7* dd7 = NULL;
    IDirectDrawSurface7* surface = NULL;
    int exitCode = 1;

    do
    {
        HRESULT hResult = createEx(NULL, reinterpret_cast<LPVOID*>(&dd7), IID_IDirectDraw7, NULL);
        if (FAILED(hResult) || dd7 == NULL) break;
        dd7->SetCooperativeLevel(hWnd, DDSCL_NORMAL);

        surface = smokeCreateSurface(dd7, 4, 4, 32);
        if (surface == NULL) break;

        DDSURFACEDESC2 locked = {};
        locked.dwSize = sizeof(locked);
        if (surface->Lock(NULL, &locked, DDLOCK_WAIT, NULL) != DD_OK) break;

        // Write a marker just past the logical buffer; padding must absorb it.
        BYTE* p = reinterpret_cast<BYTE*>(locked.lpSurface) + (locked.dwHeight * locked.lPitch);
        const DWORD marker = 0xDEADBEEF;
        *reinterpret_cast<DWORD*>(p) = marker;
        if (*reinterpret_cast<DWORD*>(p) != marker) { surface->Unlock(NULL); break; }

        surface->Unlock(NULL);
        exitCode = 0;
    } while (0);

    if (surface != NULL) surface->Release();
    if (dd7 != NULL) dd7->Release();
    UnregisterClassA(windowClassName, hInstance);
    return exitCode;
}

static int testDepthFill(HMODULE hModule)
{
    DirectDrawCreateExProc createEx = reinterpret_cast<DirectDrawCreateExProc>(
        GetProcAddress(hModule, "DirectDrawCreateEx"));
    if (createEx == NULL) return 1;

    const char* const windowClassName = "DxEmuSmokeDepthFillWindow";
    HINSTANCE hInstance = GetModuleHandleA(NULL);
    WNDCLASSA windowClass = {};
    windowClass.lpfnWndProc = DefWindowProcA;
    windowClass.hInstance = hInstance;
    windowClass.lpszClassName = windowClassName;
    if (RegisterClassA(&windowClass) == 0) return 1;

    HWND hWnd = CreateWindowExA(0, windowClassName, "test", WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 64, 64, NULL, NULL, hInstance, NULL);
    if (hWnd == NULL) { UnregisterClassA(windowClassName, hInstance); return 1; }

    IDirectDraw7* dd7 = NULL;
    IDirectDrawSurface7* s16 = NULL;
    IDirectDrawSurface7* s32 = NULL;
    int exitCode = 1;

    auto depthFill = [](IDirectDrawSurface7* surface, RECT* rect, DWORD depth) -> HRESULT
    {
        DDBLTFX fx = {};
        fx.dwSize = sizeof(fx);
        fx.dwFillDepth = depth;
        return surface->Blt(rect, NULL, NULL, DDBLT_DEPTHFILL | DDBLT_WAIT, &fx);
    };

    auto allPixelsEqual = [](IDirectDrawSurface7* surface, DWORD bpp, DWORD value) -> int
    {
        DDSURFACEDESC2 locked = {};
        locked.dwSize = sizeof(locked);
        if (surface->Lock(NULL, &locked, DDLOCK_WAIT, NULL) != DD_OK) return 0;
        for (DWORD y = 0; y < locked.dwHeight; y++)
            for (DWORD x = 0; x < locked.dwWidth; x++)
                if (smokeReadPixelAt(reinterpret_cast<const BYTE*>(locked.lpSurface), locked.lPitch, x, y, bpp) != value)
                {
                    surface->Unlock(NULL);
                    return 0;
                }
        return surface->Unlock(NULL) == DD_OK;
    };

    do
    {
        HRESULT hResult = createEx(NULL, reinterpret_cast<LPVOID*>(&dd7), IID_IDirectDraw7, NULL);
        if (FAILED(hResult) || dd7 == NULL) break;
        dd7->SetCooperativeLevel(hWnd, DDSCL_NORMAL);
        fputs("DepthFill: dd7 ok", stderr); fflush(stderr);

        s16 = smokeCreateZBufferSurface(dd7, 8, 8, 16);
        s32 = smokeCreateZBufferSurface(dd7, 8, 8, 32);
        fprintf(stderr, "DepthFill: s16=%p s32=%p", (void*)s16, (void*)s32); fputc(10, stderr); fflush(stderr);
        if (s16 == NULL || s32 == NULL) break;

        fputs("DepthFill: fill16 start", stderr); fflush(stderr);
        HRESULT hr16 = depthFill(s16, NULL, 0x1234);
        fprintf(stderr, "DepthFill: fill16 result=%08X", (unsigned)hr16); fputc(10, stderr); fflush(stderr);
        if (hr16 != DD_OK) break;
        fputs("DepthFill: check16 start", stderr); fflush(stderr);
        if (!allPixelsEqual(s16, 16, 0x1234)) { fputs("DepthFill: check16 fail", stderr); fflush(stderr); break; }
        fputs("DepthFill: check16 ok", stderr); fflush(stderr);

        fputs("DepthFill: fill32 start", stderr); fflush(stderr);
        HRESULT hr32 = depthFill(s32, NULL, 0xA1B2C3D4);
        fprintf(stderr, "DepthFill: fill32 result=%08X", (unsigned)hr32); fputc(10, stderr); fflush(stderr);
        if (hr32 != DD_OK) break;
        fputs("DepthFill: check32 start", stderr); fflush(stderr);
        if (!allPixelsEqual(s32, 32, 0xA1B2C3D4)) { fputs("DepthFill: check32 fail", stderr); fflush(stderr); break; }
        fputs("DepthFill: check32 ok", stderr); fflush(stderr);

        if (!smokeFillSurface(s32, 32, 0x55667788)) { fputs("DepthFill: fillsurface fail", stderr); fflush(stderr); break; }
        RECT r = { 1, 1, 4, 4 };
        fputs("DepthFill: fillrect start", stderr); fflush(stderr);
        HRESULT hrRect = depthFill(s32, &r, 0xA1B2C3D4);
        fprintf(stderr, "DepthFill: fillrect result=%08X", (unsigned)hrRect); fputc(10, stderr); fflush(stderr);
        if (hrRect != DD_OK) break;
        {
            DDSURFACEDESC2 locked = {};
            locked.dwSize = sizeof(locked);
            if (s32->Lock(NULL, &locked, DDLOCK_WAIT, NULL) != DD_OK) break;
            if (smokeReadPixelAt(reinterpret_cast<const BYTE*>(locked.lpSurface), locked.lPitch, 1, 1, 32) != 0xA1B2C3D4) { s32->Unlock(NULL); break; }
            if (smokeReadPixelAt(reinterpret_cast<const BYTE*>(locked.lpSurface), locked.lPitch, 3, 3, 32) != 0xA1B2C3D4) { s32->Unlock(NULL); break; }
            if (smokeReadPixelAt(reinterpret_cast<const BYTE*>(locked.lpSurface), locked.lPitch, 0, 0, 32) != 0x55667788) { s32->Unlock(NULL); break; }
            s32->Unlock(NULL);
        }

        exitCode = 0;
    } while (0);

    if (s32 != NULL) s32->Release();
    if (s16 != NULL) s16->Release();
    if (dd7 != NULL) dd7->Release();
    UnregisterClassA(windowClassName, hInstance);
    return exitCode;
}

static int testBlitColorFill(HMODULE hModule)
{
    if (getenv("CI") != NULL)
    {
        fprintf(stderr, "SKIP BlitColorFill (CI)\n");
        fflush(stderr);
        return 0;
    }

    DirectDrawCreateExProc createEx = reinterpret_cast<DirectDrawCreateExProc>(
        GetProcAddress(hModule, "DirectDrawCreateEx"));
    if (createEx == NULL) return 1;

    const char* const windowClassName = "DxEmuSmokeBlitColorFillWindow";
    HINSTANCE hInstance = GetModuleHandleA(NULL);
    WNDCLASSA windowClass = {};
    windowClass.lpfnWndProc = DefWindowProcA;
    windowClass.hInstance = hInstance;
    windowClass.lpszClassName = windowClassName;
    if (RegisterClassA(&windowClass) == 0) return 1;

    HWND hWnd = CreateWindowExA(0, windowClassName, "test", WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 64, 64, NULL, NULL, hInstance, NULL);
    if (hWnd == NULL) { UnregisterClassA(windowClassName, hInstance); return 1; }

    IDirectDraw7* dd7 = NULL;
    IDirectDrawSurface7* surface8 = NULL;
    IDirectDrawSurface7* surface16 = NULL;
    IDirectDrawSurface7* surface24 = NULL;
    IDirectDrawSurface7* surface32 = NULL;
    int exitCode = 1;

    auto colorFill = [](IDirectDrawSurface7* surface, RECT* rect, DWORD color) -> HRESULT
    {
        DDBLTFX fx = {};
        fx.dwSize = sizeof(fx);
        fx.dwFillColor = color;
        return surface->Blt(rect, NULL, NULL, DDBLT_COLORFILL | DDBLT_WAIT, &fx);
    };

    do
    {
        HRESULT hResult = createEx(NULL, reinterpret_cast<LPVOID*>(&dd7), IID_IDirectDraw7, NULL);
        if (FAILED(hResult) || dd7 == NULL) break;
        dd7->SetCooperativeLevel(hWnd, DDSCL_NORMAL);

        surface8 = smokeCreateSurface(dd7, 8, 8, 8);
        surface16 = smokeCreateSurface(dd7, 8, 8, 16);
        surface24 = smokeCreateSurface(dd7, 8, 8, 24);
        surface32 = smokeCreateSurface(dd7, 8, 8, 32);
        if (surface8 == NULL || surface16 == NULL || surface24 == NULL || surface32 == NULL) break;

        if (!smokeFillSurface(surface8, 8, 0)) break;
        RECT rect8 = { 2, 2, 6, 6 };
        if (colorFill(surface8, &rect8, 7) != DD_OK) break;
        if (!smokeExpectPixelExact(surface8, 8, 2, 2, 7, "ColorFill8 rect first")) break;
        if (!smokeExpectPixelExact(surface8, 8, 5, 5, 7, "ColorFill8 rect last")) break;
        if (!smokeExpectPixelExact(surface8, 8, 0, 0, 0, "ColorFill8 outside")) break;
        if (colorFill(surface8, NULL, 0xA5) != DD_OK) break;
        if (!smokeExpectPixelExact(surface8, 8, 7, 7, 0xA5, "ColorFill8 full")) break;

        if (!smokeFillSurface(surface16, 16, 0xF81F)) break;
        if (colorFill(surface16, NULL, 0x07E0) != DD_OK) break;
        if (!smokeExpectPixelExact(surface16, 16, 0, 0, 0x07E0, "ColorFill16 first")) break;
        if (!smokeExpectPixelExact(surface16, 16, 7, 7, 0x07E0, "ColorFill16 last")) break;

        if (!smokeFillSurface(surface24, 24, 0xA1B2C3)) break;
        if (colorFill(surface24, NULL, 0x123456) != DD_OK) break;
        if (!smokeExpectPixelExact(surface24, 24, 0, 0, 0x123456, "ColorFill24 first")) break;
        if (!smokeExpectPixelExact(surface24, 24, 7, 7, 0x123456, "ColorFill24 last")) break;

        if (!smokeFillSurface(surface32, 32, 0x55667788)) break;
        RECT rect32 = { 1, 1, 4, 4 };
        if (colorFill(surface32, &rect32, 0xA1B2C3D4) != DD_OK) break;
        if (!smokeExpectPixelExact(surface32, 32, 1, 1, 0xA1B2C3D4, "ColorFill32 first")) break;
        if (!smokeExpectPixelExact(surface32, 32, 3, 3, 0xA1B2C3D4, "ColorFill32 last")) break;
        if (!smokeExpectPixelExact(surface32, 32, 0, 0, 0x55667788, "ColorFill32 outside")) break;
        if (colorFill(surface32, NULL, 0x11223344) != DD_OK) break;
        if (!smokeExpectPixelExact(surface32, 32, 7, 7, 0x11223344, "ColorFill32 full")) break;

        if (surface32->Release() != 0) break;
        surface32 = NULL;
        if (surface24->Release() != 0) break;
        surface24 = NULL;
        if (surface16->Release() != 0) break;
        surface16 = NULL;
        if (surface8->Release() != 0) break;
        surface8 = NULL;
        if (dd7->Release() != 0) break;
        dd7 = NULL;

        exitCode = 0;
    } while (false);

    if (surface32 != NULL) surface32->Release();
    if (surface24 != NULL) surface24->Release();
    if (surface16 != NULL) surface16->Release();
    if (surface8 != NULL) surface8->Release();
    if (dd7 != NULL) dd7->Release();
    DestroyWindow(hWnd);
    UnregisterClassA(windowClassName, hInstance);
    return exitCode;
}

#ifdef DDRAW_SMOKE_TEST_D3D9
typedef BOOL (WINAPI *ResetD3D9DeviceProc)();

static int testD3D9DeviceReset(HMODULE hModule)
{
    if (getenv("DDRAW_D3D9_REF") != NULL)
    {
        fprintf(stderr, "SKIP D3D9DeviceReset (REF/headless)\n");
        fflush(stderr);
        return 0;
    }

    DirectDrawCreateExProc createEx = reinterpret_cast<DirectDrawCreateExProc>(
        GetProcAddress(hModule, "DirectDrawCreateEx"));
    ResetD3D9DeviceProc resetDevice = reinterpret_cast<ResetD3D9DeviceProc>(
        GetProcAddress(hModule, "DDrawEmuTestResetD3D9Device"));
    if (createEx == NULL || resetDevice == NULL) return 1;

    const char* const windowClassName = "DxEmuSmokeDeviceResetWindow";
    HINSTANCE hInstance = GetModuleHandleA(NULL);
    WNDCLASSA windowClass = {};
    windowClass.lpfnWndProc = DefWindowProcA;
    windowClass.hInstance = hInstance;
    windowClass.lpszClassName = windowClassName;
    if (RegisterClassA(&windowClass) == 0) return 1;

    HWND hWnd = CreateWindowExA(0, windowClassName, "test", WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 64, 64, NULL, NULL, hInstance, NULL);
    if (hWnd == NULL) { UnregisterClassA(windowClassName, hInstance); return 1; }

    IDirectDraw7* dd7 = NULL;
    IDirectDrawSurface7* src = NULL;
    IDirectDrawSurface7* dst = NULL;
    IDirectDrawSurface7* src16 = NULL;
    IDirectDrawSurface7* dst16 = NULL;
    int exitCode = 1;

    do
    {
        HRESULT hResult = createEx(NULL, reinterpret_cast<LPVOID*>(&dd7), IID_IDirectDraw7, NULL);
        if (FAILED(hResult) || dd7 == NULL) break;
        dd7->SetCooperativeLevel(hWnd, DDSCL_NORMAL);

        src = smokeCreateSurface(dd7, 8, 8, 32);
        dst = smokeCreateSurface(dd7, 8, 8, 32);
        src16 = smokeCreateSurface(dd7, 8, 8, 16);
        dst16 = smokeCreateSurface(dd7, 8, 8, 16);
        if (src == NULL || dst == NULL || src16 == NULL || dst16 == NULL) break;

        if (!smokeFillSurface(src, 32, 0x11223344)) break;
        if (!smokeWritePixel(src, 1, 0, 32, 0x80A1B2C3)) break;
        if (!smokeFillSurface(dst, 32, 0x00445566)) break;
        if (dst->Blt(NULL, src, NULL, DDBLT_WAIT, NULL) != DD_OK) break;
        if (!smokeExpectPixelExact(dst, 32, 0, 0, 0x11223344, "DeviceReset before")) break;

        if (!smokeWritePixel(src, 0, 0, 32, 0x0A0B0C0D)) break;
        if (!smokeFillSurface(dst, 32, 0x00445566)) break;
        if (!smokeFillSurface(src16, 16, 0xF81F)) break;
        if (!smokeWritePixel(src16, 0, 0, 16, 0x07E0)) break;
        if (!smokeFillSurface(dst16, 16, 0x001F)) break;

        if (!resetDevice())
        {
            fprintf(stderr, "FAIL DeviceReset: reset failed\n");
            break;
        }

        if (dst->Blt(NULL, src, NULL, DDBLT_WAIT, NULL) != DD_OK) break;
        if (!smokeExpectPixelExact(dst, 32, 0, 0, 0x0A0B0C0D, "DeviceReset32 first")) break;
        if (!smokeExpectPixelExact(dst, 32, 1, 0, 0x80A1B2C3, "DeviceReset32 second")) break;
        if (!smokeExpectPixelExact(dst, 32, 7, 7, 0x11223344, "DeviceReset32 tail")) break;

        RECT fillRect = { 2, 2, 4, 4 };
        DDBLTFX fx = {};
        fx.dwSize = sizeof(fx);
        fx.dwFillColor = 0xCAFEBABE;
        if (dst->Blt(&fillRect, NULL, NULL, DDBLT_COLORFILL | DDBLT_WAIT, &fx) != DD_OK) break;
        if (!smokeExpectPixelExact(dst, 32, 2, 2, 0xCAFEBABE, "DeviceReset32 fill")) break;
        if (!smokeExpectPixelExact(dst, 32, 0, 0, 0x0A0B0C0D, "DeviceReset32 fill outside")) break;

        if (dst16->Blt(NULL, src16, NULL, DDBLT_WAIT, NULL) != DD_OK) break;
        if (!smokeExpectPixelExact(dst16, 16, 0, 0, 0x07E0, "DeviceReset16 first")) break;
        if (!smokeExpectPixelExact(dst16, 16, 7, 7, 0xF81F, "DeviceReset16 tail")) break;

        if (dst16->Release() != 0) break;
        dst16 = NULL;
        if (src16->Release() != 0) break;
        src16 = NULL;
        if (dst->Release() != 0) break;
        dst = NULL;
        if (src->Release() != 0) break;
        src = NULL;
        if (dd7->Release() != 0) break;
        dd7 = NULL;

        exitCode = 0;
    } while (false);

    if (dst16 != NULL) dst16->Release();
    if (src16 != NULL) src16->Release();
    if (dst != NULL) dst->Release();
    if (src != NULL) src->Release();
    if (dd7 != NULL) dd7->Release();
    DestroyWindow(hWnd);
    UnregisterClassA(windowClassName, hInstance);
    return exitCode;
}

static int testD3D9FullscreenPresentParams(HMODULE hModule)
{
    if (getenv("CI") != NULL)
    {
        fprintf(stderr, "SKIP D3D9FullscreenPresentParams (CI)\n");
        fflush(stderr);
        return 0;
    }

    DirectDrawCreateExProc createEx = reinterpret_cast<DirectDrawCreateExProc>(
        GetProcAddress(hModule, "DirectDrawCreateEx"));
    typedef BOOL (WINAPI *GetPresentParamsProc)(DWORD*, DWORD*, DWORD*, DWORD*);
    GetPresentParamsProc getPresentParams = reinterpret_cast<GetPresentParamsProc>(
        GetProcAddress(hModule, "DDrawEmuTestGetD3D9PresentParams"));
    if (createEx == NULL || getPresentParams == NULL) return 1;

    const char* const windowClassName = "DxEmuSmokeD3D9FullscreenWindow";
    HINSTANCE hInstance = GetModuleHandleA(NULL);
    WNDCLASSA windowClass = {};
    windowClass.lpfnWndProc = DefWindowProcA;
    windowClass.hInstance = hInstance;
    windowClass.lpszClassName = windowClassName;
    if (RegisterClassA(&windowClass) == 0) return 1;

    HWND hWnd = CreateWindowExA(0, windowClassName, "test", WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 64, 64, NULL, NULL, hInstance, NULL);
    if (hWnd == NULL) { UnregisterClassA(windowClassName, hInstance); return 1; }

    IDirectDraw7* dd7 = NULL;
    IDirectDrawSurface7* surface = NULL;
    int exitCode = 1;

    do
    {
        HRESULT hResult = createEx(NULL, reinterpret_cast<LPVOID*>(&dd7), IID_IDirectDraw7, NULL);
        if (FAILED(hResult) || dd7 == NULL) break;
        // Fullscreen cooperative level: present params must report Windowed=FALSE.
        if (FAILED(dd7->SetCooperativeLevel(hWnd, DDSCL_EXCLUSIVE | DDSCL_FULLSCREEN))) break;

        // Create a surface to trigger window/device initialization.
        surface = smokeCreateSurface(dd7, 8, 8, 32);
        if (surface == NULL) break;

        DWORD windowed = 1, width = 0, height = 0, refresh = 0;
        if (!getPresentParams(&windowed, &width, &height, &refresh)) break;
        if (windowed != 0) break; // expected fullscreen (Windowed=FALSE)
        if (width == 0 || height == 0) break;

        // Mode change should reset the device and keep fullscreen params.
        if (FAILED(dd7->SetDisplayMode(GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN), 32, 0, 0))) break;
        if (!getPresentParams(&windowed, &width, &height, &refresh)) break;
        if (windowed != 0) break;
        if (width == 0 || height == 0) break;

        exitCode = 0;
    } while (false);

    if (surface != NULL) surface->Release();
    if (dd7 != NULL) dd7->Release();
    DestroyWindow(hWnd);
    UnregisterClassA(windowClassName, hInstance);
    return exitCode;
}
#endif

static int testBlitPalettizedColors(HMODULE hModule)
{
    if (getenv("CI") != NULL)
    {
        fprintf(stderr, "SKIP BlitPalettizedColors (CI)\n");
        fflush(stderr);
        return 0;
    }

    DirectDrawCreateExProc createEx = reinterpret_cast<DirectDrawCreateExProc>(
        GetProcAddress(hModule, "DirectDrawCreateEx"));
    if (createEx == NULL) return 1;

    const char* const windowClassName = "DxEmuSmokeBlitPalettizedColorsWindow";
    HINSTANCE hInstance = GetModuleHandleA(NULL);
    WNDCLASSA windowClass = {};
    windowClass.lpfnWndProc = DefWindowProcA;
    windowClass.hInstance = hInstance;
    windowClass.lpszClassName = windowClassName;
    if (RegisterClassA(&windowClass) == 0) return 1;

    HWND hWnd = CreateWindowExA(0, windowClassName, "test", WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 64, 64, NULL, NULL, hInstance, NULL);
    if (hWnd == NULL) { UnregisterClassA(windowClassName, hInstance); return 1; }

    IDirectDraw7* dd7 = NULL;
    IDirectDrawSurface7* src = NULL;
    IDirectDrawSurface7* dstRgb = NULL;
    IDirectDrawSurface7* dstPal = NULL;
    IDirectDrawPalette* palette = NULL;
    int exitCode = 1;

    do
    {
        HRESULT hResult = createEx(NULL, reinterpret_cast<LPVOID*>(&dd7), IID_IDirectDraw7, NULL);
        if (FAILED(hResult) || dd7 == NULL) break;
        dd7->SetCooperativeLevel(hWnd, DDSCL_NORMAL);

        PALETTEENTRY entries[256];
        memset(entries, 0, sizeof(entries));
        entries[1].peRed = 255;
        entries[2].peGreen = 255;
        entries[3].peBlue = 255;
        entries[4].peRed = 255; // duplicate of entry 1
        if (FAILED(dd7->CreatePalette(DDPCAPS_8BIT | DDPCAPS_INITIALIZE | DDPCAPS_ALLOW256,
            entries, &palette, NULL)) || palette == NULL) break;

        src = smokeCreateSurface(dd7, 8, 8, 8);
        dstRgb = smokeCreateSurface(dd7, 8, 8, 32);
        dstPal = smokeCreateSurface(dd7, 8, 8, 8);
        if (src == NULL || dstRgb == NULL || dstPal == NULL) break;
        if (FAILED(src->SetPalette(palette))) break;
        if (FAILED(dstPal->SetPalette(palette))) break;

        if (!smokeFillSurface(src, 8, 1)) break;
        if (!smokeWritePixel(src, 1, 0, 8, 2)) break;
        if (!smokeWritePixel(src, 2, 0, 8, 3)) break;

        if (!smokeFillSurface(dstRgb, 32, 0)) break;
        if (dstRgb->Blt(NULL, src, NULL, DDBLT_WAIT, NULL) != DD_OK) break;
        if (!smokeExpectPixel(dstRgb, 32, 0, 0, 0x00FF0000, "PalToRgb red")) break;
        if (!smokeExpectPixel(dstRgb, 32, 1, 0, 0x0000FF00, "PalToRgb green")) break;
        if (!smokeExpectPixel(dstRgb, 32, 2, 0, 0x000000FF, "PalToRgb blue")) break;
        if (!smokeExpectPixel(dstRgb, 32, 7, 7, 0x00FF0000, "PalToRgb tail")) break;

        if (!smokeFillSurface(dstPal, 8, 0)) break;
        if (dstPal->Blt(NULL, src, NULL, DDBLT_WAIT, NULL) != DD_OK) break;
        if (!smokeExpectPixel(dstPal, 8, 0, 0, 1, "PalToPal index 0")) break;
        if (!smokeExpectPixel(dstPal, 8, 1, 0, 2, "PalToPal index 1")) break;
        if (!smokeExpectPixel(dstPal, 8, 2, 0, 3, "PalToPal index 2")) break;

        DDCOLORKEY palKey = {};
        palKey.dwColorSpaceLowValue = 2;
        palKey.dwColorSpaceHighValue = 2;
        if (src->SetColorKey(DDCKEY_SRCBLT, &palKey) != DD_OK) break;
        if (!smokeFillSurface(dstRgb, 32, 0x00123456)) break;
        if (dstRgb->Blt(NULL, src, NULL, DDBLT_WAIT | DDBLT_KEYSRC, NULL) != DD_OK) break;
        if (!smokeExpectPixel(dstRgb, 32, 0, 0, 0x00FF0000, "PalKey red")) break;
        if (!smokeExpectPixel(dstRgb, 32, 1, 0, 0x00123456, "PalKey key")) break;
        if (!smokeExpectPixel(dstRgb, 32, 2, 0, 0x000000FF, "PalKey blue")) break;

        // Palettized source key to palettized destination.
        if (!smokeFillSurface(dstPal, 8, 0)) break;
        if (dstPal->Blt(NULL, src, NULL, DDBLT_WAIT | DDBLT_KEYSRC, NULL) != DD_OK) break;
        if (!smokeExpectPixel(dstPal, 8, 0, 0, 1, "PalToPalKey copy")) break;
        if (!smokeExpectPixel(dstPal, 8, 1, 0, 0, "PalToPalKey key")) break;
        if (!smokeExpectPixel(dstPal, 8, 2, 0, 3, "PalToPalKey tail")) break;

        // Palettized destination key.
        DDCOLORKEY destPalKey = {};
        destPalKey.dwColorSpaceLowValue = 3;
        destPalKey.dwColorSpaceHighValue = 3;
        if (dstPal->SetColorKey(DDCKEY_DESTBLT, &destPalKey) != DD_OK) break;
        if (!smokeFillSurface(dstPal, 8, 3)) break;
        if (!smokeWritePixel(dstPal, 0, 0, 8, 0)) break;
        if (dstPal->Blt(NULL, src, NULL, DDBLT_WAIT | DDBLT_KEYDEST, NULL) != DD_OK) break;
        if (!smokeExpectPixel(dstPal, 8, 0, 0, 1, "PalDestKey copy")) break;
        if (!smokeExpectPixel(dstPal, 8, 1, 0, 3, "PalDestKey key")) break;
        if (!smokeExpectPixel(dstPal, 8, 7, 7, 3, "PalDestKey tail")) break;

        // Same-palette copy keeps raw indices even with duplicate palette entries.
        if (!smokeFillSurface(src, 8, 4)) break;
        if (!smokeWritePixel(src, 1, 0, 8, 1)) break;
        if (!smokeFillSurface(dstPal, 8, 2)) break;
        if (dstPal->Blt(NULL, src, NULL, DDBLT_WAIT, NULL) != DD_OK) break;
        if (!smokeExpectPixel(dstPal, 8, 0, 0, 4, "DupPal copy first")) break;
        if (!smokeExpectPixel(dstPal, 8, 1, 0, 1, "DupPal copy duplicate")) break;
        if (!smokeExpectPixel(dstPal, 8, 7, 7, 4, "DupPal copy tail")) break;

        // Source key skips keep the raw destination index.
        if (!smokeFillSurface(src, 8, 4)) break;
        if (!smokeWritePixel(src, 1, 0, 8, 2)) break;
        if (!smokeFillSurface(dstPal, 8, 4)) break;
        if (dstPal->Blt(NULL, src, NULL, DDBLT_WAIT | DDBLT_KEYSRC, NULL) != DD_OK) break;
        if (!smokeExpectPixel(dstPal, 8, 0, 0, 4, "DupPal srcKey copy")) break;
        if (!smokeExpectPixel(dstPal, 8, 1, 0, 4, "DupPal srcKey skip")) break;

        // Destination key protects duplicate palette entries.
        DDCOLORKEY dupPalKey = {};
        dupPalKey.dwColorSpaceLowValue = 4;
        dupPalKey.dwColorSpaceHighValue = 4;
        if (dstPal->SetColorKey(DDCKEY_DESTBLT, &dupPalKey) != DD_OK) break;
        if (!smokeFillSurface(src, 8, 1)) break;
        if (!smokeFillSurface(dstPal, 8, 4)) break;
        if (!smokeWritePixel(dstPal, 0, 0, 8, 0)) break;
        if (dstPal->Blt(NULL, src, NULL, DDBLT_WAIT | DDBLT_KEYDEST, NULL) != DD_OK) break;
        if (!smokeExpectPixel(dstPal, 8, 0, 0, 1, "DupPal destKey copy")) break;
        if (!smokeExpectPixel(dstPal, 8, 1, 0, 4, "DupPal destKey key")) break;
        if (!smokeExpectPixel(dstPal, 8, 7, 7, 4, "DupPal destKey tail")) break;

        if (dstPal->Release() != 0) break;
        dstPal = NULL;
        if (dstRgb->Release() != 0) break;
        dstRgb = NULL;
        if (src->Release() != 0) break;
        src = NULL;
        if (palette->Release() != 0) break;
        palette = NULL;
        if (dd7->Release() != 0) break;
        dd7 = NULL;

        exitCode = 0;
    } while (false);

    if (dstPal != NULL) dstPal->Release();
    if (dstRgb != NULL) dstRgb->Release();
    if (src != NULL) src->Release();
    if (palette != NULL) palette->Release();
    if (dd7 != NULL) dd7->Release();
    DestroyWindow(hWnd);
    UnregisterClassA(windowClassName, hInstance);
    return exitCode;
}

static int testBlitDifferentPalettes(HMODULE hModule)
{
    if (getenv("CI") != NULL)
    {
        fprintf(stderr, "SKIP BlitDifferentPalettes (CI)\n");
        fflush(stderr);
        return 0;
    }

    DirectDrawCreateExProc createEx = reinterpret_cast<DirectDrawCreateExProc>(
        GetProcAddress(hModule, "DirectDrawCreateEx"));
    if (createEx == NULL) return 1;

    const char* const windowClassName = "DxEmuSmokeBlitDifferentPalettesWindow";
    HINSTANCE hInstance = GetModuleHandleA(NULL);
    WNDCLASSA windowClass = {};
    windowClass.lpfnWndProc = DefWindowProcA;
    windowClass.hInstance = hInstance;
    windowClass.lpszClassName = windowClassName;
    if (RegisterClassA(&windowClass) == 0) return 1;

    HWND hWnd = CreateWindowExA(0, windowClassName, "test", WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 64, 64, NULL, NULL, hInstance, NULL);
    if (hWnd == NULL) { UnregisterClassA(windowClassName, hInstance); return 1; }

    IDirectDraw7* dd7 = NULL;
    IDirectDrawSurface7* src = NULL;
    IDirectDrawSurface7* dst = NULL;
    IDirectDrawPalette* srcPalette = NULL;
    IDirectDrawPalette* dstPalette = NULL;
    int exitCode = 1;

    do
    {
        HRESULT hResult = createEx(NULL, reinterpret_cast<LPVOID*>(&dd7), IID_IDirectDraw7, NULL);
        if (FAILED(hResult) || dd7 == NULL) break;
        dd7->SetCooperativeLevel(hWnd, DDSCL_NORMAL);

        // Source palette: red, green, blue, white, and an unmatched color.
        PALETTEENTRY srcEntries[256];
        memset(srcEntries, 0, sizeof(srcEntries));
        srcEntries[1].peRed = 255;
        srcEntries[2].peGreen = 255;
        srcEntries[3].peBlue = 255;
        srcEntries[4].peRed = 255; srcEntries[4].peGreen = 255; srcEntries[4].peBlue = 255;
        srcEntries[5].peRed = 0x12; srcEntries[5].peGreen = 0x34; srcEntries[5].peBlue = 0x56;
        if (FAILED(dd7->CreatePalette(DDPCAPS_8BIT | DDPCAPS_INITIALIZE | DDPCAPS_ALLOW256,
            srcEntries, &srcPalette, NULL)) || srcPalette == NULL) break;

        // Destination palette: other indices and duplicate colors.
        // First match wins: red at 3, green at 2, blue at 1, white at 6.
        PALETTEENTRY dstEntries[256];
        memset(dstEntries, 0, sizeof(dstEntries));
        dstEntries[1].peBlue = 255;
        dstEntries[2].peGreen = 255;
        dstEntries[3].peRed = 255;
        dstEntries[4].peRed = 255; // duplicate of index 3
        dstEntries[5].peGreen = 255; // duplicate of index 2
        dstEntries[6].peRed = 255; dstEntries[6].peGreen = 255; dstEntries[6].peBlue = 255;
        dstEntries[7].peRed = 255; dstEntries[7].peBlue = 255; // magenta fill marker
        if (FAILED(dd7->CreatePalette(DDPCAPS_8BIT | DDPCAPS_INITIALIZE | DDPCAPS_ALLOW256,
            dstEntries, &dstPalette, NULL)) || dstPalette == NULL) break;

        src = smokeCreateSurface(dd7, 8, 8, 8);
        dst = smokeCreateSurface(dd7, 8, 8, 8);
        if (src == NULL || dst == NULL) break;
        if (FAILED(src->SetPalette(srcPalette))) break;
        if (FAILED(dst->SetPalette(dstPalette))) break;

        if (!smokeFillSurface(src, 8, 1)) break; // red
        if (!smokeWritePixel(src, 1, 0, 8, 2)) break; // green
        if (!smokeWritePixel(src, 2, 0, 8, 3)) break; // blue
        if (!smokeWritePixel(src, 3, 0, 8, 4)) break; // white
        if (!smokeWritePixel(src, 4, 0, 8, 5)) break; // unmatched

        // Plain blit matches by palette RGB. The first matching entry in the
        // destination palette wins; an unmatched color becomes index 0.
        if (!smokeFillSurface(dst, 8, 7)) break;
        if (dst->Blt(NULL, src, NULL, DDBLT_WAIT, NULL) != DD_OK) break;
        if (!smokeExpectPixel(dst, 8, 0, 0, 3, "DiffPal red first match")) break;
        if (!smokeExpectPixel(dst, 8, 1, 0, 2, "DiffPal green first match")) break;
        if (!smokeExpectPixel(dst, 8, 2, 0, 1, "DiffPal blue")) break;
        if (!smokeExpectPixel(dst, 8, 3, 0, 6, "DiffPal white")) break;
        if (!smokeExpectPixel(dst, 8, 4, 0, 0, "DiffPal unmatched")) break;
        if (!smokeExpectPixel(dst, 8, 7, 7, 3, "DiffPal tail")) break;

        // Source key is the raw source index; skipped pixels keep the raw
        // destination index.
        DDCOLORKEY srcKey = {};
        srcKey.dwColorSpaceLowValue = 2; // green
        srcKey.dwColorSpaceHighValue = 2;
        if (src->SetColorKey(DDCKEY_SRCBLT, &srcKey) != DD_OK) break;
        if (!smokeFillSurface(dst, 8, 7)) break;
        if (dst->Blt(NULL, src, NULL, DDBLT_WAIT | DDBLT_KEYSRC, NULL) != DD_OK) break;
        if (!smokeExpectPixel(dst, 8, 0, 0, 3, "DiffPal srcKey red")) break;
        if (!smokeExpectPixel(dst, 8, 1, 0, 7, "DiffPal srcKey skip")) break;
        if (!smokeExpectPixel(dst, 8, 2, 0, 1, "DiffPal srcKey blue")) break;
        if (!smokeExpectPixel(dst, 8, 3, 0, 6, "DiffPal srcKey white")) break;
        if (!smokeExpectPixel(dst, 8, 4, 0, 0, "DiffPal srcKey unmatched")) break;
        if (!smokeExpectPixel(dst, 8, 7, 7, 3, "DiffPal srcKey tail")) break;

        // Destination key is the raw destination index; matching pixels keep
        // their raw value.
        DDCOLORKEY dstKey = {};
        dstKey.dwColorSpaceLowValue = 1; // blue
        dstKey.dwColorSpaceHighValue = 1;
        if (dst->SetColorKey(DDCKEY_DESTBLT, &dstKey) != DD_OK) break;
        if (!smokeFillSurface(dst, 8, 1)) break; // all keyed
        if (!smokeWritePixel(dst, 0, 0, 8, 6)) break; // non-key white
        if (!smokeWritePixel(dst, 5, 5, 8, 4)) break; // non-key duplicate red
        if (dst->Blt(NULL, src, NULL, DDBLT_WAIT | DDBLT_KEYDEST, NULL) != DD_OK) break;
        if (!smokeExpectPixel(dst, 8, 0, 0, 3, "DiffPal destKey write non-key")) break;
        if (!smokeExpectPixel(dst, 8, 1, 0, 1, "DiffPal destKey protect green")) break;
        if (!smokeExpectPixel(dst, 8, 2, 0, 1, "DiffPal destKey protect blue")) break;
        if (!smokeExpectPixel(dst, 8, 3, 0, 1, "DiffPal destKey protect white")) break;
        if (!smokeExpectPixel(dst, 8, 4, 0, 1, "DiffPal destKey protect unmatched")) break;
        if (!smokeExpectPixel(dst, 8, 5, 5, 3, "DiffPal destKey duplicate not key")) break;
        if (!smokeExpectPixel(dst, 8, 7, 7, 1, "DiffPal destKey protect tail")) break;

        if (dst->Release() != 0) break;
        dst = NULL;
        if (src->Release() != 0) break;
        src = NULL;
        if (dstPalette->Release() != 0) break;
        dstPalette = NULL;
        if (srcPalette->Release() != 0) break;
        srcPalette = NULL;
        if (dd7->Release() != 0) break;
        dd7 = NULL;

        exitCode = 0;
    } while (false);

    if (dst != NULL) dst->Release();
    if (src != NULL) src->Release();
    if (dstPalette != NULL) dstPalette->Release();
    if (srcPalette != NULL) srcPalette->Release();
    if (dd7 != NULL) dd7->Release();
    DestroyWindow(hWnd);
    UnregisterClassA(windowClassName, hInstance);
    return exitCode;
}

static int testBlitFormatConversion(HMODULE hModule)
{
    if (getenv("CI") != NULL)
    {
        fprintf(stderr, "SKIP BlitFormatConversion (CI)\n");
        fflush(stderr);
        return 0;
    }

    DirectDrawCreateExProc createEx = reinterpret_cast<DirectDrawCreateExProc>(
        GetProcAddress(hModule, "DirectDrawCreateEx"));
    if (createEx == NULL) return 1;

    const char* const windowClassName = "DxEmuSmokeBlitFormatConversionWindow";
    HINSTANCE hInstance = GetModuleHandleA(NULL);
    WNDCLASSA windowClass = {};
    windowClass.lpfnWndProc = DefWindowProcA;
    windowClass.hInstance = hInstance;
    windowClass.lpszClassName = windowClassName;
    if (RegisterClassA(&windowClass) == 0) return 1;

    HWND hWnd = CreateWindowExA(0, windowClassName, "test", WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 64, 64, NULL, NULL, hInstance, NULL);
    if (hWnd == NULL) { UnregisterClassA(windowClassName, hInstance); return 1; }

    IDirectDraw7* dd7 = NULL;
    IDirectDrawSurface7* src32 = NULL;
    IDirectDrawSurface7* dst16 = NULL;
    IDirectDrawSurface7* dst24 = NULL;
    IDirectDrawSurface7* src16 = NULL;
    IDirectDrawSurface7* src24 = NULL;
    IDirectDrawSurface7* dst32 = NULL;
    int exitCode = 1;

    do
    {
        HRESULT hResult = createEx(NULL, reinterpret_cast<LPVOID*>(&dd7), IID_IDirectDraw7, NULL);
        if (FAILED(hResult) || dd7 == NULL) break;
        dd7->SetCooperativeLevel(hWnd, DDSCL_NORMAL);

        src32 = smokeCreateSurface(dd7, 8, 8, 32);
        dst16 = smokeCreateSurface(dd7, 8, 8, 16);
        dst24 = smokeCreateSurface(dd7, 8, 8, 24);
        src16 = smokeCreateSurface(dd7, 8, 8, 16);
        src24 = smokeCreateSurface(dd7, 8, 8, 24);
        dst32 = smokeCreateSurface(dd7, 8, 8, 32);
        if (src32 == NULL || dst16 == NULL || dst24 == NULL || src16 == NULL || src24 == NULL || dst32 == NULL) break;

        if (!smokeFillSurface(src32, 32, 0)) break;
        if (!smokeWritePixel(src32, 0, 0, 32, 0x00FF0000)) break;
        if (!smokeWritePixel(src32, 1, 0, 32, 0x0000FF00)) break;
        if (!smokeWritePixel(src32, 2, 0, 32, 0x000000FF)) break;

        if (!smokeFillSurface(dst16, 16, 0)) break;
        if (dst16->Blt(NULL, src32, NULL, DDBLT_WAIT, NULL) != DD_OK) break;
        if (!smokeExpectPixel(dst16, 16, 0, 0, 0xF800, "Rgb32To16 red")) break;
        if (!smokeExpectPixel(dst16, 16, 1, 0, 0x07E0, "Rgb32To16 green")) break;
        if (!smokeExpectPixel(dst16, 16, 2, 0, 0x001F, "Rgb32To16 blue")) break;

        if (!smokeFillSurface(dst24, 24, 0)) break;
        if (dst24->Blt(NULL, src32, NULL, DDBLT_WAIT, NULL) != DD_OK) break;
        if (!smokeExpectPixel(dst24, 24, 0, 0, 0xFF0000, "Rgb32To24 red")) break;
        if (!smokeExpectPixel(dst24, 24, 1, 0, 0x00FF00, "Rgb32To24 green")) break;
        if (!smokeExpectPixel(dst24, 24, 2, 0, 0x0000FF, "Rgb32To24 blue")) break;

        if (!smokeFillSurface(src16, 16, 0)) break;
        if (!smokeWritePixel(src16, 0, 0, 16, 0xF800)) break;
        if (!smokeWritePixel(src16, 1, 0, 16, 0x07E0)) break;
        if (!smokeWritePixel(src16, 2, 0, 16, 0x001F)) break;
        if (!smokeFillSurface(dst32, 32, 0x80112233)) break;
        if (dst32->Blt(NULL, src16, NULL, DDBLT_WAIT, NULL) != DD_OK) break;
        if (!smokeExpectPixel(dst32, 32, 0, 0, 0x00FF0000, "Rgb16To32 red")) break;
        if (!smokeExpectPixel(dst32, 32, 1, 0, 0x0000FF00, "Rgb16To32 green")) break;
        if (!smokeExpectPixel(dst32, 32, 2, 0, 0x000000FF, "Rgb16To32 blue")) break;

        if (!smokeFillSurface(src24, 24, 0)) break;
        if (!smokeWritePixel(src24, 0, 0, 24, 0x00112233)) break;
        if (!smokeFillSurface(dst32, 32, 0x80112233)) break;
        if (dst32->Blt(NULL, src24, NULL, DDBLT_WAIT, NULL) != DD_OK) break;
        if (!smokeExpectPixel(dst32, 32, 0, 0, 0x00112233, "Rgb24To32")) break;

        if (!smokeFillSurface(dst32, 32, 0x80112233)) break;
        RECT partialRect16 = {0, 0, 3, 1};
        if (dst32->Blt(&partialRect16, src16, &partialRect16, DDBLT_WAIT, NULL) != DD_OK) break;
        if (!smokeExpectPixelExact(dst32, 32, 5, 5, 0x80112233, "Rgb16To32 untouched")) break;

        if (!smokeFillSurface(dst32, 32, 0x80112233)) break;
        RECT partialRect24 = {0, 0, 1, 1};
        if (dst32->Blt(&partialRect24, src24, &partialRect24, DDBLT_WAIT, NULL) != DD_OK) break;
        if (!smokeExpectPixelExact(dst32, 32, 5, 5, 0x80112233, "Rgb24To32 untouched")) break;

        if (dst32->Release() != 0) break;
        dst32 = NULL;
        if (src24->Release() != 0) break;
        src24 = NULL;
        if (src32->Release() != 0) break;
        src32 = NULL;
        if (dst16->Release() != 0) break;
        dst16 = NULL;
        if (dst24->Release() != 0) break;
        dst24 = NULL;
        if (src16->Release() != 0) break;
        src16 = NULL;
        if (dd7->Release() != 0) break;
        dd7 = NULL;

        exitCode = 0;
    } while (false);

    if (dst32 != NULL) dst32->Release();
    if (src24 != NULL) src24->Release();
    if (src32 != NULL) src32->Release();
    if (dst16 != NULL) dst16->Release();
    if (dst24 != NULL) dst24->Release();
    if (src16 != NULL) src16->Release();
    if (dd7 != NULL) dd7->Release();
    DestroyWindow(hWnd);
    UnregisterClassA(windowClassName, hInstance);
    return exitCode;
}

static int testBlitColorKey(HMODULE hModule)
{
    if (getenv("CI") != NULL)
    {
        fprintf(stderr, "SKIP BlitColorKey (CI)\n");
        fflush(stderr);
        return 0;
    }

    DirectDrawCreateExProc createEx = reinterpret_cast<DirectDrawCreateExProc>(
        GetProcAddress(hModule, "DirectDrawCreateEx"));
    if (createEx == NULL) return 1;

    const char* const windowClassName = "DxEmuSmokeBlitColorKeyWindow";
    HINSTANCE hInstance = GetModuleHandleA(NULL);
    WNDCLASSA windowClass = {};
    windowClass.lpfnWndProc = DefWindowProcA;
    windowClass.hInstance = hInstance;
    windowClass.lpszClassName = windowClassName;
    if (RegisterClassA(&windowClass) == 0) return 1;

    HWND hWnd = CreateWindowExA(0, windowClassName, "test", WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 64, 64, NULL, NULL, hInstance, NULL);
    if (hWnd == NULL) { UnregisterClassA(windowClassName, hInstance); return 1; }

    IDirectDraw7* dd7 = NULL;
    IDirectDrawSurface7* src = NULL;
    IDirectDrawSurface7* dst = NULL;
    int exitCode = 1;

    do
    {
        HRESULT hResult = createEx(NULL, reinterpret_cast<LPVOID*>(&dd7), IID_IDirectDraw7, NULL);
        if (FAILED(hResult) || dd7 == NULL) break;
        dd7->SetCooperativeLevel(hWnd, DDSCL_NORMAL);

        src = smokeCreateSurface(dd7, 8, 8, 32);
        dst = smokeCreateSurface(dd7, 8, 8, 32);
        if (src == NULL || dst == NULL) break;

        if (!smokeFillSurface(src, 32, 0x000000FF)) break;
        if (!smokeWritePixel(src, 0, 0, 32, 0x00FF0000)) break;

        DDCOLORKEY colorKey = {};
        colorKey.dwColorSpaceLowValue = 0x00FF0000;
        colorKey.dwColorSpaceHighValue = 0x00FF0000;
        if (src->SetColorKey(DDCKEY_SRCBLT, &colorKey) != DD_OK) break;

        if (!smokeFillSurface(dst, 32, 0x8000FF00)) break;
        if (dst->Blt(NULL, src, NULL, DDBLT_WAIT | DDBLT_KEYSRC, NULL) != DD_OK) break;
        if (!smokeExpectPixelExact(dst, 32, 0, 0, 0x8000FF00, "SrcKeyBlt key")) break;
        if (!smokeExpectPixel(dst, 32, 1, 0, 0x000000FF, "SrcKeyBlt copy")) break;

        if (!smokeFillSurface(dst, 32, 0x0000FF00)) break;
        if (dst->Blt(NULL, src, NULL, DDBLT_WAIT, NULL) != DD_OK) break;
        if (!smokeExpectPixel(dst, 32, 0, 0, 0x00FF0000, "NoKeyBlt key copied")) break;

        if (!smokeFillSurface(dst, 32, 0x8000FF00)) break;
        if (dst->BltFast(0, 0, src, NULL, DDBLTFAST_WAIT | DDBLTFAST_SRCCOLORKEY) != DD_OK) break;
        if (!smokeExpectPixelExact(dst, 32, 0, 0, 0x8000FF00, "SrcKeyBltFast key")) break;
        if (!smokeExpectPixel(dst, 32, 1, 0, 0x000000FF, "SrcKeyBltFast copy")) break;

        // Destination color key: destination pixels that match the key keep their color.
        DDCOLORKEY destKey = {};
        destKey.dwColorSpaceLowValue = 0x80FF0000;
        destKey.dwColorSpaceHighValue = 0x80FF0000;
        if (dst->SetColorKey(DDCKEY_DESTBLT, &destKey) != DD_OK) break;
        if (!smokeFillSurface(src, 32, 0x000000FF)) break;
        if (!smokeFillSurface(dst, 32, 0x8000FF00)) break;
        if (!smokeWritePixel(dst, 0, 0, 32, 0x80FF0000)) break;
        if (!smokeWritePixel(dst, 5, 5, 32, 0x80FF0000)) break;
        if (dst->Blt(NULL, src, NULL, DDBLT_WAIT | DDBLT_KEYDEST, NULL) != DD_OK) break;
        if (!smokeExpectPixelExact(dst, 32, 0, 0, 0x80FF0000, "DestKey key0")) break;
        if (!smokeExpectPixelExact(dst, 32, 5, 5, 0x80FF0000, "DestKey key1")) break;
        if (!smokeExpectPixel(dst, 32, 1, 0, 0x000000FF, "DestKey copy0")) break;
        if (!smokeExpectPixel(dst, 32, 7, 7, 0x000000FF, "DestKey copy1")) break;

        // Blt without the key flag overwrites the key pixels.
        if (dst->Blt(NULL, src, NULL, DDBLT_WAIT, NULL) != DD_OK) break;
        if (!smokeExpectPixel(dst, 32, 0, 0, 0x000000FF, "NoDestKey overwrite")) break;

        // BltFast also supports the destination color key.
        if (!smokeFillSurface(dst, 32, 0x8000FF00)) break;
        if (!smokeWritePixel(dst, 0, 0, 32, 0x80FF0000)) break;
        if (dst->BltFast(0, 0, src, NULL, DDBLTFAST_WAIT | DDBLTFAST_DESTCOLORKEY) != DD_OK) break;
        if (!smokeExpectPixelExact(dst, 32, 0, 0, 0x80FF0000, "DestKeyBltFast key")) break;
        if (!smokeExpectPixel(dst, 32, 1, 0, 0x000000FF, "DestKeyBltFast copy")) break;

        // Source and destination color keys can come from DDBLTFX.
        DDCOLORKEY srcOverride = {};
        srcOverride.dwColorSpaceLowValue = 0x0000FF00;
        srcOverride.dwColorSpaceHighValue = 0x0000FF00;
        DDBLTFX bltFx = {};
        bltFx.dwSize = sizeof(bltFx);
        bltFx.ddckSrcColorkey = srcOverride;
        if (!smokeFillSurface(src, 32, 0x0000FF00)) break;
        if (!smokeWritePixel(src, 0, 0, 32, 0x000000FF)) break;
        if (!smokeFillSurface(dst, 32, 0x80112233)) break;
        if (dst->Blt(NULL, src, NULL, DDBLT_WAIT | DDBLT_KEYSRCOVERRIDE, &bltFx) != DD_OK) break;
        if (!smokeExpectPixel(dst, 32, 0, 0, 0x000000FF, "SrcKeyOverride copy")) break;
        if (!smokeExpectPixelExact(dst, 32, 1, 0, 0x80112233, "SrcKeyOverride key")) break;

        DDCOLORKEY dstOverride = {};
        dstOverride.dwColorSpaceLowValue = 0x80112233;
        dstOverride.dwColorSpaceHighValue = 0x80112233;
        bltFx = {};
        bltFx.dwSize = sizeof(bltFx);
        bltFx.ddckDestColorkey = dstOverride;
        if (!smokeFillSurface(src, 32, 0x000000FF)) break;
        if (!smokeFillSurface(dst, 32, 0x00FF0000)) break;
        if (!smokeWritePixel(dst, 0, 0, 32, 0x80112233)) break;
        if (dst->Blt(NULL, src, NULL, DDBLT_WAIT | DDBLT_KEYDESTOVERRIDE | DDBLT_DDFX, &bltFx) != DD_OK) break;
        if (!smokeExpectPixelExact(dst, 32, 0, 0, 0x80112233, "DestKeyOverride key")) break;
        if (!smokeExpectPixel(dst, 32, 1, 0, 0x000000FF, "DestKeyOverride copy")) break;

        if (dst->Release() != 0) break;
        dst = NULL;
        if (src->Release() != 0) break;
        src = NULL;
        if (dd7->Release() != 0) break;
        dd7 = NULL;

        exitCode = 0;
    } while (false);

    if (dst != NULL) dst->Release();
    if (src != NULL) src->Release();
    if (dd7 != NULL) dd7->Release();
    DestroyWindow(hWnd);
    UnregisterClassA(windowClassName, hInstance);
    return exitCode;
}

static int testBltNullRects(HMODULE hModule)
{
    if (getenv("CI") != NULL)
    {
        fprintf(stderr, "SKIP BltNullRects (CI)\n");
        fflush(stderr);
        return 0;
    }

    DirectDrawCreateExProc createEx = reinterpret_cast<DirectDrawCreateExProc>(
        GetProcAddress(hModule, "DirectDrawCreateEx"));
    if (createEx == NULL) return 1;

    const char* const windowClassName = "DxEmuSmokeBltNullRectsWindow";
    HINSTANCE hInstance = GetModuleHandleA(NULL);
    WNDCLASSA windowClass = {};
    windowClass.lpfnWndProc = DefWindowProcA;
    windowClass.hInstance = hInstance;
    windowClass.lpszClassName = windowClassName;
    if (RegisterClassA(&windowClass) == 0) return 1;

    HWND hWnd = CreateWindowExA(0, windowClassName, "test", WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 64, 64, NULL, NULL, hInstance, NULL);
    if (hWnd == NULL) { UnregisterClassA(windowClassName, hInstance); return 1; }

    IDirectDraw7* dd7 = NULL;
    IDirectDrawSurface7* src = NULL;
    IDirectDrawSurface7* dst = NULL;
    int exitCode = 1;

    do
    {
        HRESULT hResult = createEx(NULL, reinterpret_cast<LPVOID*>(&dd7), IID_IDirectDraw7, NULL);
        if (FAILED(hResult) || dd7 == NULL) break;
        dd7->SetCooperativeLevel(hWnd, DDSCL_NORMAL);

        src = smokeCreateSurface(dd7, 8, 8, 32);
        dst = smokeCreateSurface(dd7, 8, 8, 32);
        if (src == NULL || dst == NULL) break;

        if (!smokeFillSurface(src, 32, 0x00123456)) break;
        if (!smokeWritePixel(src, 3, 4, 32, 0x00ABCDEF)) break;
        if (!smokeFillSurface(dst, 32, 0x00654321)) break;

        if (dst->Blt(NULL, src, NULL, DDBLT_WAIT, NULL) != DD_OK) break;
        if (!smokeExpectPixel(dst, 32, 0, 0, 0x00123456, "NullRects first")) break;
        if (!smokeExpectPixel(dst, 32, 3, 4, 0x00ABCDEF, "NullRects pixel")) break;
        if (!smokeExpectPixel(dst, 32, 7, 7, 0x00123456, "NullRects last")) break;

        if (dst->Release() != 0) break;
        dst = NULL;
        if (src->Release() != 0) break;
        src = NULL;
        if (dd7->Release() != 0) break;
        dd7 = NULL;

        exitCode = 0;
    } while (false);

    if (dst != NULL) dst->Release();
    if (src != NULL) src->Release();
    if (dd7 != NULL) dd7->Release();
    DestroyWindow(hWnd);
    UnregisterClassA(windowClassName, hInstance);
    return exitCode;
}

static int testBltOverlapReverse(HMODULE hModule)
{
    if (getenv("CI") != NULL)
    {
        fprintf(stderr, "SKIP BltOverlapReverse (CI)\n");
        fflush(stderr);
        return 0;
    }

    DirectDrawCreateExProc createEx = reinterpret_cast<DirectDrawCreateExProc>(
        GetProcAddress(hModule, "DirectDrawCreateEx"));
    if (createEx == NULL) return 1;

    const char* const windowClassName = "DxEmuSmokeBltOverlapReverseWindow";
    HINSTANCE hInstance = GetModuleHandleA(NULL);
    WNDCLASSA windowClass = {};
    windowClass.lpfnWndProc = DefWindowProcA;
    windowClass.hInstance = hInstance;
    windowClass.lpszClassName = windowClassName;
    if (RegisterClassA(&windowClass) == 0) return 1;

    HWND hWnd = CreateWindowExA(0, windowClassName, "test", WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 64, 64, NULL, NULL, hInstance, NULL);
    if (hWnd == NULL) { UnregisterClassA(windowClassName, hInstance); return 1; }

    IDirectDraw7* dd7 = NULL;
    IDirectDrawSurface7* surface = NULL;
    int exitCode = 1;

    do
    {
        HRESULT hResult = createEx(NULL, reinterpret_cast<LPVOID*>(&dd7), IID_IDirectDraw7, NULL);
        if (FAILED(hResult) || dd7 == NULL) break;
        dd7->SetCooperativeLevel(hWnd, DDSCL_NORMAL);

        surface = smokeCreateSurface(dd7, 8, 8, 32);
        if (surface == NULL) break;

        if (!smokeFillSurface(surface, 32, 0x00112233)) break;
        bool wroteAll = true;
        for (DWORD i = 0; i < 16; i++)
            if (!smokeWritePixel(surface, 1 + (i % 4), 1 + (i / 4), 32, 0x00000010 + i)) { wroteAll = false; break; }
        if (!wroteAll) break;

        RECT srcRect = { 1, 1, 5, 5 };
        RECT dstRect = { 0, 0, 4, 4 };
        if (surface->Blt(&dstRect, surface, &srcRect, DDBLT_WAIT, NULL) != DD_OK) break;
        if (!smokeExpectPixel(surface, 32, 0, 0, 0x00000010, "OverlapReverse first")) break;
        if (!smokeExpectPixel(surface, 32, 3, 3, 0x0000001F, "OverlapReverse last")) break;
        if (!smokeExpectPixel(surface, 32, 4, 4, 0x0000001F, "OverlapReverse source tail")) break;
        if (!smokeExpectPixel(surface, 32, 7, 7, 0x00112233, "OverlapReverse outside")) break;

        if (surface->Release() != 0) break;
        surface = NULL;
        if (dd7->Release() != 0) break;
        dd7 = NULL;

        exitCode = 0;
    } while (false);

    if (surface != NULL) surface->Release();
    if (dd7 != NULL) dd7->Release();
    DestroyWindow(hWnd);
    UnregisterClassA(windowClassName, hInstance);
    return exitCode;
}

static int testBltColorKeyRange(HMODULE hModule)
{
    if (getenv("CI") != NULL)
    {
        fprintf(stderr, "SKIP BltColorKeyRange (CI)\n");
        fflush(stderr);
        return 0;
    }

    DirectDrawCreateExProc createEx = reinterpret_cast<DirectDrawCreateExProc>(
        GetProcAddress(hModule, "DirectDrawCreateEx"));
    if (createEx == NULL) return 1;

    const char* const windowClassName = "DxEmuSmokeBlitColorKeyRangeWindow";
    HINSTANCE hInstance = GetModuleHandleA(NULL);
    WNDCLASSA windowClass = {};
    windowClass.lpfnWndProc = DefWindowProcA;
    windowClass.hInstance = hInstance;
    windowClass.lpszClassName = windowClassName;
    if (RegisterClassA(&windowClass) == 0) return 1;

    HWND hWnd = CreateWindowExA(0, windowClassName, "test", WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 64, 64, NULL, NULL, hInstance, NULL);
    if (hWnd == NULL) { UnregisterClassA(windowClassName, hInstance); return 1; }

    IDirectDraw7* dd7 = NULL;
    IDirectDrawSurface7* src = NULL;
    IDirectDrawSurface7* dst = NULL;
    int exitCode = 1;

    do
    {
        HRESULT hResult = createEx(NULL, reinterpret_cast<LPVOID*>(&dd7), IID_IDirectDraw7, NULL);
        if (FAILED(hResult) || dd7 == NULL) break;
        dd7->SetCooperativeLevel(hWnd, DDSCL_NORMAL);

        src = smokeCreateSurface(dd7, 8, 8, 32);
        dst = smokeCreateSurface(dd7, 8, 8, 32);
        if (src == NULL || dst == NULL) break;

        if (!smokeFillSurface(src, 32, 0x00000020)) break;
        if (!smokeWritePixel(src, 0, 0, 32, 0x00000001)) break;
        if (!smokeWritePixel(src, 1, 0, 32, 0x00000020)) break;
        if (!smokeWritePixel(src, 2, 0, 32, 0x00020000)) break;

        DDCOLORKEY srcKey = {};
        srcKey.dwColorSpaceLowValue = 0x00000000;
        srcKey.dwColorSpaceHighValue = 0x00010000;
        if (src->SetColorKey(DDCKEY_SRCBLT, &srcKey) != DD_OK) break;

        if (!smokeFillSurface(dst, 32, 0x00808080)) break;
        if (dst->Blt(NULL, src, NULL, DDBLT_WAIT | DDBLT_KEYSRC, NULL) != DD_OK) break;
        if (!smokeExpectPixelExact(dst, 32, 0, 0, 0x00808080, "SrcKeyRange key0")) break;
        if (!smokeExpectPixelExact(dst, 32, 1, 0, 0x00808080, "SrcKeyRange key1")) break;
        if (!smokeExpectPixel(dst, 32, 2, 0, 0x00020000, "SrcKeyRange copy")) break;

        DDCOLORKEY dstKey = {};
        dstKey.dwColorSpaceLowValue = 0x00000000;
        dstKey.dwColorSpaceHighValue = 0x00010000;
        if (dst->SetColorKey(DDCKEY_DESTBLT, &dstKey) != DD_OK) break;
        if (!smokeFillSurface(src, 32, 0x00000030)) break;
        if (!smokeFillSurface(dst, 32, 0x00020000)) break;
        if (!smokeWritePixel(dst, 0, 0, 32, 0x00000001)) break;
        if (!smokeWritePixel(dst, 5, 5, 32, 0x00000020)) break;
        if (!smokeWritePixel(dst, 1, 0, 32, 0x00020000)) break;
        if (dst->Blt(NULL, src, NULL, DDBLT_WAIT | DDBLT_KEYDEST, NULL) != DD_OK) break;
        if (!smokeExpectPixelExact(dst, 32, 0, 0, 0x00000001, "DestKeyRange key0")) break;
        if (!smokeExpectPixelExact(dst, 32, 5, 5, 0x00000020, "DestKeyRange key1")) break;
        if (!smokeExpectPixel(dst, 32, 1, 0, 0x00000030, "DestKeyRange copy")) break;

        if (dst->Release() != 0) break;
        dst = NULL;
        if (src->Release() != 0) break;
        src = NULL;
        if (dd7->Release() != 0) break;
        dd7 = NULL;

        exitCode = 0;
    } while (false);

    if (dst != NULL) dst->Release();
    if (src != NULL) src->Release();
    if (dd7 != NULL) dd7->Release();
    DestroyWindow(hWnd);
    UnregisterClassA(windowClassName, hInstance);
    return exitCode;
}

static int testBlitRectClipping(HMODULE hModule)
{
    if (getenv("CI") != NULL)
    {
        fprintf(stderr, "SKIP BlitRectClipping (CI)\n");
        fflush(stderr);
        return 0;
    }

    DirectDrawCreateExProc createEx = reinterpret_cast<DirectDrawCreateExProc>(
        GetProcAddress(hModule, "DirectDrawCreateEx"));
    if (createEx == NULL) return 1;

    const char* const windowClassName = "DxEmuSmokeBlitRectClippingWindow";
    HINSTANCE hInstance = GetModuleHandleA(NULL);
    WNDCLASSA windowClass = {};
    windowClass.lpfnWndProc = DefWindowProcA;
    windowClass.hInstance = hInstance;
    windowClass.lpszClassName = windowClassName;
    if (RegisterClassA(&windowClass) == 0) return 1;

    HWND hWnd = CreateWindowExA(0, windowClassName, "test", WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 64, 64, NULL, NULL, hInstance, NULL);
    if (hWnd == NULL) { UnregisterClassA(windowClassName, hInstance); return 1; }

    IDirectDraw7* dd7 = NULL;
    IDirectDrawSurface7* src = NULL;
    IDirectDrawSurface7* dst = NULL;
    int exitCode = 1;

    do
    {
        HRESULT hResult = createEx(NULL, reinterpret_cast<LPVOID*>(&dd7), IID_IDirectDraw7, NULL);
        if (FAILED(hResult) || dd7 == NULL) break;
        dd7->SetCooperativeLevel(hWnd, DDSCL_NORMAL);

        src = smokeCreateSurface(dd7, 8, 8, 32);
        dst = smokeCreateSurface(dd7, 8, 8, 32);
        if (src == NULL || dst == NULL) break;

        DDSURFACEDESC2 locked = {};
        locked.dwSize = sizeof(locked);
        if (src->Lock(NULL, &locked, DDLOCK_WAIT, NULL) != DD_OK) break;
        for (DWORD y = 0; y < 8; y++)
            for (DWORD x = 0; x < 8; x++)
                smokeWritePixelAt(reinterpret_cast<BYTE*>(locked.lpSurface), locked.lPitch, x, y, 32, 0x00010000 + x * 0x100 + y);
        if (src->Unlock(NULL) != DD_OK) break;

        RECT srcRect = { 2, 2, 6, 6 };
        RECT dstRect = { 0, 0, 4, 4 };
        if (!smokeFillSurface(dst, 32, 0x00555555)) break;
        if (dst->Blt(&dstRect, src, &srcRect, DDBLT_WAIT, NULL) != DD_OK) break;
        if (!smokeExpectPixel(dst, 32, 0, 0, 0x00010202, "RectSrc first")) break;
        if (!smokeExpectPixel(dst, 32, 3, 3, 0x00010505, "RectSrc last")) break;
        if (!smokeExpectPixel(dst, 32, 4, 0, 0x00555555, "RectSrc right")) break;
        if (!smokeExpectPixel(dst, 32, 0, 4, 0x00555555, "RectSrc bottom")) break;

        RECT outLeft = { -2, 1, 6, 9 };
        if (!smokeFillSurface(dst, 32, 0x00555555)) break;
        if (dst->Blt(&outLeft, src, NULL, DDBLT_WAIT, NULL) != DD_OK) break;
        if (!smokeExpectPixel(dst, 32, 0, 1, 0x00010200, "RectOutLeft clip")) break;
        if (!smokeExpectPixel(dst, 32, 5, 7, 0x00010706, "RectOutLeft tail")) break;
        if (!smokeExpectPixel(dst, 32, 6, 1, 0x00555555, "RectOutLeft right")) break;
        if (!smokeExpectPixel(dst, 32, 0, 0, 0x00555555, "RectOutLeft top")) break;
        if (!smokeExpectPixel(dst, 32, 2, 0, 0x00555555, "RectOutLeft outside")) break;

        RECT outTopLeft = { -1, -1, 7, 7 };
        if (!smokeFillSurface(dst, 32, 0x00555555)) break;
        if (dst->Blt(&outTopLeft, src, NULL, DDBLT_WAIT, NULL) != DD_OK) break;
        if (!smokeExpectPixel(dst, 32, 0, 0, 0x00010101, "RectOutTopLeft clip")) break;
        if (!smokeExpectPixel(dst, 32, 6, 6, 0x00010707, "RectOutTopLeft tail")) break;
        if (!smokeExpectPixel(dst, 32, 7, 7, 0x00555555, "RectOutTopLeft right")) break;

        if (dst->Release() != 0) break;
        dst = NULL;
        if (src->Release() != 0) break;
        src = NULL;
        if (dd7->Release() != 0) break;
        dd7 = NULL;

        exitCode = 0;
    } while (false);

    if (dst != NULL) dst->Release();
    if (src != NULL) src->Release();
    if (dd7 != NULL) dd7->Release();
    DestroyWindow(hWnd);
    UnregisterClassA(windowClassName, hInstance);
    return exitCode;
}

static int testBlitClipper(HMODULE hModule)
{
    if (getenv("CI") != NULL)
    {
        fprintf(stderr, "SKIP BlitClipper (CI)\n");
        fflush(stderr);
        return 0;
    }

    DirectDrawCreateExProc createEx = reinterpret_cast<DirectDrawCreateExProc>(
        GetProcAddress(hModule, "DirectDrawCreateEx"));
    if (createEx == NULL) return 1;

    const char* const windowClassName = "DxEmuSmokeBlitClipperWindow";
    HINSTANCE hInstance = GetModuleHandleA(NULL);
    WNDCLASSA windowClass = {};
    windowClass.lpfnWndProc = DefWindowProcA;
    windowClass.hInstance = hInstance;
    windowClass.lpszClassName = windowClassName;
    if (RegisterClassA(&windowClass) == 0) return 1;

    HWND hWnd = CreateWindowExA(0, windowClassName, "test", WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 64, 64, NULL, NULL, hInstance, NULL);
    if (hWnd == NULL) { UnregisterClassA(windowClassName, hInstance); return 1; }

    IDirectDraw7* dd7 = NULL;
    IDirectDrawSurface7* src = NULL;
    IDirectDrawSurface7* dst = NULL;
    IDirectDrawClipper* clipper = NULL;
    int exitCode = 1;

    do
    {
        HRESULT hResult = createEx(NULL, reinterpret_cast<LPVOID*>(&dd7), IID_IDirectDraw7, NULL);
        if (FAILED(hResult) || dd7 == NULL) break;
        dd7->SetCooperativeLevel(hWnd, DDSCL_NORMAL);

        src = smokeCreateSurface(dd7, 8, 8, 32);
        dst = smokeCreateSurface(dd7, 8, 8, 32);
        if (src == NULL || dst == NULL) break;
        if (FAILED(dd7->CreateClipper(0, &clipper, NULL)) || clipper == NULL) break;

        struct { RGNDATAHEADER h; RECT r[4]; } data;
        memset(&data, 0, sizeof(data));
        data.h.dwSize = sizeof(RGNDATAHEADER);
        data.h.iType = RDH_RECTANGLES;
        data.h.nCount = 2;
        data.h.nRgnSize = 2 * sizeof(RECT);
        data.h.rcBound.left = 0; data.h.rcBound.top = 0;
        data.h.rcBound.right = 8; data.h.rcBound.bottom = 8;
        data.r[0].left = 0; data.r[0].top = 0; data.r[0].right = 2; data.r[0].bottom = 2;
        data.r[1].left = 6; data.r[1].top = 6; data.r[1].right = 8; data.r[1].bottom = 8;
        if (clipper->SetClipList(reinterpret_cast<LPRGNDATA>(&data), 0) != DD_OK) break;
        if (dst->SetClipper(clipper) != DD_OK) break;

        if (!smokeFillSurface(src, 32, 0x00112233)) break;
        if (!smokeFillSurface(dst, 32, 0x00445566)) break;
        if (dst->Blt(NULL, src, NULL, DDBLT_WAIT, NULL) != DD_OK) break;
        if (!smokeExpectPixel(dst, 32, 0, 0, 0x00112233, "Clipper rect0 first")) break;
        if (!smokeExpectPixel(dst, 32, 0, 2, 0x00445566, "Clipper rect0 below")) break;
        if (!smokeExpectPixel(dst, 32, 6, 6, 0x00112233, "Clipper rect1 first")) break;
        if (!smokeExpectPixel(dst, 32, 5, 5, 0x00445566, "Clipper rect1 left")) break;
        if (!smokeExpectPixel(dst, 32, 3, 3, 0x00445566, "Clipper middle")) break;

        DDBLTFX fillFx = {};
        fillFx.dwSize = sizeof(fillFx);
        fillFx.dwFillColor = 0x00AABBCC;
        if (!smokeFillSurface(dst, 32, 0x00445566)) break;
        if (dst->Blt(NULL, NULL, NULL, DDBLT_COLORFILL | DDBLT_WAIT, &fillFx) != DD_OK) break;
        if (!smokeExpectPixel(dst, 32, 0, 0, 0x00AABBCC, "Clipper fill rect0 first")) break;
        if (!smokeExpectPixel(dst, 32, 0, 2, 0x00445566, "Clipper fill rect0 below")) break;
        if (!smokeExpectPixel(dst, 32, 6, 6, 0x00AABBCC, "Clipper fill rect1 first")) break;
        if (!smokeExpectPixel(dst, 32, 5, 5, 0x00445566, "Clipper fill rect1 left")) break;
        if (!smokeExpectPixel(dst, 32, 3, 3, 0x00445566, "Clipper fill middle")) break;

        // Clip rectangles that extend past the surface must be clipped to its bounds.
        data.h.nCount = 2;
        data.h.nRgnSize = 2 * sizeof(RECT);
        data.h.rcBound.left = -2; data.h.rcBound.top = -2;
        data.h.rcBound.right = 10; data.h.rcBound.bottom = 10;
        data.r[0].left = -2; data.r[0].top = -2; data.r[0].right = 2; data.r[0].bottom = 2;
        data.r[1].left = 6; data.r[1].top = 6; data.r[1].right = 10; data.r[1].bottom = 10;
        if (clipper->SetClipList(reinterpret_cast<LPRGNDATA>(&data), 0) != DD_OK) break;
        if (!smokeFillSurface(dst, 32, 0x00445566)) break;
        if (dst->Blt(NULL, NULL, NULL, DDBLT_COLORFILL | DDBLT_WAIT, &fillFx) != DD_OK) break;
        if (!smokeExpectPixel(dst, 32, 0, 0, 0x00AABBCC, "Clipper out-of-bounds fill rect0 first")) break;
        if (!smokeExpectPixel(dst, 32, 2, 2, 0x00445566, "Clipper out-of-bounds fill rect0 outside")) break;
        if (!smokeExpectPixel(dst, 32, 6, 6, 0x00AABBCC, "Clipper out-of-bounds fill rect1 first")) break;
        if (!smokeExpectPixel(dst, 32, 3, 3, 0x00445566, "Clipper out-of-bounds fill middle")) break;

        // Blt with a source offset and clip rectangles outside the surface.
        if (!smokeFillSurface(src, 32, 0x00112233)) break;
        if (!smokeWritePixel(src, 2, 2, 32, 0x0099AABB)) break;
        if (!smokeFillSurface(dst, 32, 0x00445566)) break;
        RECT srcRect = { 2, 2, 6, 6 };
        RECT dstRect = { 0, 0, 4, 4 };
        if (dst->Blt(&dstRect, src, &srcRect, DDBLT_WAIT, NULL) != DD_OK) break;
        if (!smokeExpectPixel(dst, 32, 0, 0, 0x0099AABB, "Clipper out-of-bounds blit src offset first")) break;
        if (!smokeExpectPixel(dst, 32, 1, 1, 0x00112233, "Clipper out-of-bounds blit src offset last")) break;
        if (!smokeExpectPixel(dst, 32, 2, 2, 0x00445566, "Clipper out-of-bounds blit outside")) break;

        // Blt with a source color key and a partial clipper.
        if (!smokeFillSurface(src, 32, 0x000000FF)) break;
        if (!smokeWritePixel(src, 0, 0, 32, 0x00FF0000)) break;
        DDCOLORKEY srcKey = {};
        srcKey.dwColorSpaceLowValue = 0x00FF0000;
        srcKey.dwColorSpaceHighValue = 0x00FF0000;
        if (src->SetColorKey(DDCKEY_SRCBLT, &srcKey) != DD_OK) break;
        if (!smokeFillSurface(dst, 32, 0x8000FF00)) break;
        if (dst->Blt(NULL, src, NULL, DDBLT_WAIT | DDBLT_KEYSRC, NULL) != DD_OK) break;
        if (!smokeExpectPixelExact(dst, 32, 0, 0, 0x8000FF00, "Partial clipper src key inside")) break;
        if (!smokeExpectPixel(dst, 32, 1, 0, 0x000000FF, "Partial clipper src key copy")) break;
        if (!smokeExpectPixelExact(dst, 32, 2, 2, 0x8000FF00, "Partial clipper src key outside")) break;

        // Blt with a destination color key and a partial clipper.
        if (!smokeFillSurface(src, 32, 0x000000FF)) break;
        if (!smokeFillSurface(dst, 32, 0x8000FF00)) break;
        if (!smokeWritePixel(dst, 0, 0, 32, 0x80FF0000)) break;
        if (!smokeWritePixel(dst, 6, 6, 32, 0x80FF0000)) break;
        DDCOLORKEY dstKey = {};
        dstKey.dwColorSpaceLowValue = 0x80FF0000;
        dstKey.dwColorSpaceHighValue = 0x80FF0000;
        if (dst->SetColorKey(DDCKEY_DESTBLT, &dstKey) != DD_OK) break;
        if (dst->Blt(NULL, src, NULL, DDBLT_WAIT | DDBLT_KEYDEST, NULL) != DD_OK) break;
        if (!smokeExpectPixelExact(dst, 32, 0, 0, 0x80FF0000, "Partial clipper dest key inside0")) break;
        if (!smokeExpectPixel(dst, 32, 1, 0, 0x000000FF, "Partial clipper dest key copy0")) break;
        if (!smokeExpectPixelExact(dst, 32, 6, 6, 0x80FF0000, "Partial clipper dest key inside1")) break;
        if (!smokeExpectPixelExact(dst, 32, 2, 2, 0x8000FF00, "Partial clipper dest key outside")) break;

        // Blt with both source and destination color keys and a partial clipper.
        if (!smokeFillSurface(src, 32, 0x000000FF)) break;
        if (!smokeWritePixel(src, 0, 0, 32, 0x00FF0000)) break;
        DDCOLORKEY bothSrcKey = {};
        bothSrcKey.dwColorSpaceLowValue = 0x00FF0000;
        bothSrcKey.dwColorSpaceHighValue = 0x00FF0000;
        if (src->SetColorKey(DDCKEY_SRCBLT, &bothSrcKey) != DD_OK) break;
        if (!smokeFillSurface(dst, 32, 0x8000FF00)) break;
        if (!smokeWritePixel(dst, 1, 0, 32, 0x80FF0000)) break;
        DDCOLORKEY bothDstKey = {};
        bothDstKey.dwColorSpaceLowValue = 0x80FF0000;
        bothDstKey.dwColorSpaceHighValue = 0x80FF0000;
        if (dst->SetColorKey(DDCKEY_DESTBLT, &bothDstKey) != DD_OK) break;
        if (dst->Blt(NULL, src, NULL, DDBLT_WAIT | DDBLT_KEYSRC | DDBLT_KEYDEST, NULL) != DD_OK) break;
        if (!smokeExpectPixelExact(dst, 32, 0, 0, 0x8000FF00, "Partial clipper both keys src key")) break;
        if (!smokeExpectPixelExact(dst, 32, 1, 0, 0x80FF0000, "Partial clipper both keys dest key")) break;
        if (!smokeExpectPixel(dst, 32, 0, 1, 0x000000FF, "Partial clipper both keys copy0")) break;
        if (!smokeExpectPixelExact(dst, 32, 2, 2, 0x8000FF00, "Partial clipper both keys outside")) break;

        // Blt with a destination rectangle starting off screen.
        if (!smokeFillSurface(src, 32, 0x00112233)) break;
        if (!smokeWritePixel(src, 2, 2, 32, 0x0099AABB)) break;
        if (!smokeFillSurface(dst, 32, 0x00445566)) break;
        RECT offscreenDest = { -2, -2, 2, 2 };
        RECT sourceRect = { 0, 0, 4, 4 };
        if (dst->Blt(&offscreenDest, src, &sourceRect, DDBLT_WAIT, NULL) != DD_OK) break;
        if (!smokeExpectPixel(dst, 32, 0, 0, 0x0099AABB, "Offscreen dest blit first")) break;
        if (!smokeExpectPixel(dst, 32, 1, 1, 0x00112233, "Offscreen dest blit last")) break;
        if (!smokeExpectPixel(dst, 32, 2, 2, 0x00445566, "Offscreen dest blit outside")) break;

        // Four scattered clip rectangles must all be drawn.
        memset(&data, 0, sizeof(data));
        data.h.dwSize = sizeof(RGNDATAHEADER);
        data.h.iType = RDH_RECTANGLES;
        data.h.nCount = 4;
        data.h.nRgnSize = 4 * sizeof(RECT);
        data.h.rcBound.left = 0; data.h.rcBound.top = 0;
        data.h.rcBound.right = 8; data.h.rcBound.bottom = 8;
        data.r[0].left = 0; data.r[0].top = 0; data.r[0].right = 2; data.r[0].bottom = 2;
        data.r[1].left = 3; data.r[1].top = 3; data.r[1].right = 5; data.r[1].bottom = 5;
        data.r[2].left = 6; data.r[2].top = 0; data.r[2].right = 8; data.r[2].bottom = 2;
        data.r[3].left = 0; data.r[3].top = 6; data.r[3].right = 2; data.r[3].bottom = 8;
        if (clipper->SetClipList(reinterpret_cast<LPRGNDATA>(&data), 0) != DD_OK) break;
        if (!smokeFillSurface(src, 32, 0x00112233)) break;
        if (!smokeFillSurface(dst, 32, 0x00445566)) break;
        if (dst->Blt(NULL, src, NULL, DDBLT_WAIT, NULL) != DD_OK) break;
        if (!smokeExpectPixel(dst, 32, 0, 0, 0x00112233, "Scattered clip rect0")) break;
        if (!smokeExpectPixel(dst, 32, 4, 4, 0x00112233, "Scattered clip rect1")) break;
        if (!smokeExpectPixel(dst, 32, 7, 1, 0x00112233, "Scattered clip rect2")) break;
        if (!smokeExpectPixel(dst, 32, 1, 7, 0x00112233, "Scattered clip rect3")) break;
        if (!smokeExpectPixel(dst, 32, 2, 2, 0x00445566, "Scattered clip gap0")) break;

        // BltFast must also respect the active clipper.
        if (!smokeFillSurface(dst, 32, 0x00445566)) break;
        if (dst->BltFast(0, 0, src, NULL, DDBLTFAST_WAIT) != DD_OK) break;
        if (!smokeExpectPixel(dst, 32, 0, 0, 0x00112233, "BltFast clip rect0")) break;
        if (!smokeExpectPixel(dst, 32, 2, 2, 0x00445566, "BltFast clip gap")) break;

        if (dst->SetClipper(NULL) != DD_OK) break;
        if (clipper->Release() != 0) break;
        clipper = NULL;
        if (dst->Release() != 0) break;
        dst = NULL;
        if (src->Release() != 0) break;
        src = NULL;
        if (dd7->Release() != 0) break;
        dd7 = NULL;

        exitCode = 0;
    } while (false);

    if (clipper != NULL) clipper->Release();
    if (dst != NULL) dst->Release();
    if (src != NULL) src->Release();
    if (dd7 != NULL) dd7->Release();
    DestroyWindow(hWnd);
    UnregisterClassA(windowClassName, hInstance);
    return exitCode;
}

static int smokeExpectClipListChanged(IDirectDrawClipper* clipper, BOOL expected, const char* label)
{
    BOOL changed = expected ? FALSE : TRUE;
    HRESULT hr = clipper->IsClipListChanged(&changed);
    if (hr != DD_OK || changed != expected)
    {
        fprintf(stderr, "FAIL %s: IsClipListChanged hr=0x%08lx changed=%d expected=%d\n",
            label, static_cast<unsigned long>(hr), changed ? 1 : 0, expected ? 1 : 0);
        return 0;
    }
    return 1;
}

static int smokeExpectClipListChangeAndClear(IDirectDrawClipper* clipper, const char* label)
{
    char clearLabel[128];
    if (!smokeExpectClipListChanged(clipper, TRUE, label)) return 0;
    snprintf(clearLabel, sizeof(clearLabel), "%s cleared", label);
    return smokeExpectClipListChanged(clipper, FALSE, clearLabel);
}

static int testWindowClipperPrimary(HMODULE hModule)
{
    if (getenv("CI") != NULL)
    {
        fprintf(stderr, "SKIP WindowClipperPrimary (CI)\n");
        return 0;
    }
    if (getenv("DDRAW_PROXY") != NULL || getenv("DDRAW_D3D9_REF") != NULL)
    {
        fprintf(stderr, "SKIP WindowClipperPrimary (proxy/REF/headless)\n");
        fflush(stderr);
        return 0;
    }

    DirectDrawCreateExProc createEx = reinterpret_cast<DirectDrawCreateExProc>(
        GetProcAddress(hModule, "DirectDrawCreateEx"));
    if (createEx == NULL) return 1;

    const char* const windowClassName = "DxEmuSmokeWindowClipperPrimaryWindow";
    HINSTANCE hInstance = GetModuleHandleA(NULL);
    WNDCLASSA windowClass = {};
    windowClass.lpfnWndProc = DefWindowProcA;
    windowClass.hInstance = hInstance;
    windowClass.lpszClassName = windowClassName;
    if (RegisterClassA(&windowClass) == 0) return 1;

    HWND hWnd = CreateWindowExA(0, windowClassName, "test", WS_POPUP,
        0, 0, 32, 32, NULL, NULL, hInstance, NULL);
    if (hWnd == NULL) { UnregisterClassA(windowClassName, hInstance); return 1; }
    ShowWindow(hWnd, SW_SHOW);

    HWND hChild = CreateWindowExA(0, "STATIC", "", WS_CHILD | WS_VISIBLE,
        8, 8, 16, 16, hWnd, NULL, hInstance, NULL);
    if (hChild == NULL) { DestroyWindow(hWnd); UnregisterClassA(windowClassName, hInstance); return 1; }
    ShowWindow(hChild, SW_SHOW);

    IDirectDraw7* dd7 = NULL;
    IDirectDrawSurface7* primary = NULL;
    IDirectDrawSurface7* src = NULL;
    IDirectDrawClipper* clipper = NULL;
    int exitCode = 1;

    do
    {
        HRESULT hResult = createEx(NULL, reinterpret_cast<LPVOID*>(&dd7), IID_IDirectDraw7, NULL);
        if (FAILED(hResult) || dd7 == NULL) break;
        dd7->SetCooperativeLevel(hWnd, DDSCL_NORMAL);

        DDSURFACEDESC2 desc = {};
        desc.dwSize = sizeof(desc);
        desc.dwFlags = DDSD_CAPS | DDSD_WIDTH | DDSD_HEIGHT | DDSD_PIXELFORMAT;
        desc.dwWidth = 32;
        desc.dwHeight = 32;
        desc.ddsCaps.dwCaps = DDSCAPS_PRIMARYSURFACE;
        desc.ddpfPixelFormat.dwSize = sizeof(desc.ddpfPixelFormat);
        desc.ddpfPixelFormat.dwFlags = DDPF_RGB;
        desc.ddpfPixelFormat.dwRGBBitCount = 32;
        desc.ddpfPixelFormat.dwRBitMask = 0x00FF0000;
        desc.ddpfPixelFormat.dwGBitMask = 0x0000FF00;
        desc.ddpfPixelFormat.dwBBitMask = 0x000000FF;
        if (FAILED(dd7->CreateSurface(&desc, &primary, NULL)) || primary == NULL) break;

        // Keep the test window above other top-level windows on the desktop.
        ::SetWindowPos(hWnd, HWND_TOPMOST, 0, 0, 0, 0,
            SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW);

        src = smokeCreateSurface(dd7, 32, 32, 32);
        if (src == NULL) break;

        if (FAILED(dd7->CreateClipper(0, &clipper, NULL)) || clipper == NULL) break;
        if (clipper->SetHWnd(0, hWnd) != DD_OK) break;
        if (primary->SetClipper(clipper) != DD_OK) break;

        if (!smokeFillSurface(src, 32, 0x00112233)) break;
        if (!smokeFillSurface(primary, 32, 0x00445566)) break;
        if (primary->Blt(NULL, src, NULL, DDBLT_WAIT, NULL) != DD_OK) break;

        // A pixel outside the child window should receive the source color.
        if (!smokeExpectPixel(primary, 32, 0, 0, 0x00112233, "Window clipper primary outside child")) break;
        // A pixel under the visible child window should keep the destination color.
        if (!smokeExpectPixel(primary, 32, 12, 12, 0x00445566, "Window clipper primary under child")) break;

        if (!smokeExpectClipListChanged(clipper, FALSE, "Child initial unchanged")) break;

        // Move the child window and check that the clip list follows it.
        ::SetWindowPos(hChild, NULL, 16, 16, 0, 0,
            SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
        if (!smokeExpectClipListChangeAndClear(clipper, "Child moved")) break;
        if (!smokeFillSurface(primary, 32, 0x00445566)) break;
        if (primary->Blt(NULL, src, NULL, DDBLT_WAIT, NULL) != DD_OK) break;
        if (!smokeExpectPixel(primary, 32, 12, 12, 0x00112233, "Child moved old area visible")) break;
        if (!smokeExpectPixel(primary, 32, 20, 20, 0x00445566, "Child moved new area hidden")) break;

        // Hiding the child restores drawing under it.
        ::ShowWindow(hChild, SW_HIDE);
        if (!smokeExpectClipListChangeAndClear(clipper, "Child hidden")) break;
        if (!smokeFillSurface(primary, 32, 0x00445566)) break;
        if (primary->Blt(NULL, src, NULL, DDBLT_WAIT, NULL) != DD_OK) break;
        if (!smokeExpectPixel(primary, 32, 20, 20, 0x00112233, "Child hidden area visible")) break;

        // Show the child again, verify clipping, then destroy it.
        ::ShowWindow(hChild, SW_SHOWNOACTIVATE);
        ::SetWindowPos(hChild, NULL, 8, 8, 0, 0,
            SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
        if (!smokeExpectClipListChangeAndClear(clipper, "Child shown")) break;
        if (!smokeFillSurface(primary, 32, 0x00445566)) break;
        if (primary->Blt(NULL, src, NULL, DDBLT_WAIT, NULL) != DD_OK) break;
        if (!smokeExpectPixel(primary, 32, 12, 12, 0x00445566, "Child shown area hidden")) break;

        DestroyWindow(hChild);
        hChild = NULL;
        if (!smokeExpectClipListChangeAndClear(clipper, "Child destroyed")) break;
        if (!smokeFillSurface(primary, 32, 0x00445566)) break;
        if (primary->Blt(NULL, src, NULL, DDBLT_WAIT, NULL) != DD_OK) break;
        if (!smokeExpectPixel(primary, 32, 12, 12, 0x00112233, "Child destroyed area visible")) break;

        if (primary->SetClipper(NULL) != DD_OK) break;
        if (clipper->Release() != 0) break;
        clipper = NULL;
        if (primary->Release() != 0) break;
        primary = NULL;
        if (src->Release() != 0) break;
        src = NULL;
        if (dd7->Release() != 0) break;
        dd7 = NULL;

        exitCode = 0;
    } while (false);

    if (clipper != NULL) clipper->Release();
    if (primary != NULL) primary->Release();
    if (src != NULL) src->Release();
    if (dd7 != NULL) dd7->Release();
    DestroyWindow(hWnd);
    UnregisterClassA(windowClassName, hInstance);
    return exitCode;
}

static int testWindowClipperOffset(HMODULE hModule)
{
    if (getenv("CI") != NULL)
    {
        fprintf(stderr, "SKIP WindowClipperOffset (CI)\n");
        fflush(stderr);
        return 0;
    }

    DirectDrawCreateExProc createEx = reinterpret_cast<DirectDrawCreateExProc>(
        GetProcAddress(hModule, "DirectDrawCreateEx"));
    if (createEx == NULL) return 1;

    const char* const windowClassName = "DxEmuSmokeWindowClipperOffsetWindow";
    HINSTANCE hInstance = GetModuleHandleA(NULL);
    WNDCLASSA windowClass = {};
    windowClass.lpfnWndProc = DefWindowProcA;
    windowClass.hInstance = hInstance;
    windowClass.lpszClassName = windowClassName;
    if (RegisterClassA(&windowClass) == 0) return 1;

    HWND hWnd = CreateWindowExA(0, windowClassName, "test", WS_POPUP,
        0, 0, 32, 32, NULL, NULL, hInstance, NULL);
    if (hWnd == NULL) { UnregisterClassA(windowClassName, hInstance); return 1; }
    ShowWindow(hWnd, SW_SHOW);

    IDirectDraw7* dd7 = NULL;
    IDirectDrawSurface7* primary = NULL;
    IDirectDrawSurface7* src = NULL;
    IDirectDrawClipper* clipper = NULL;
    HWND hChild = NULL;
    int exitCode = 1;

    do
    {
        HRESULT hResult = createEx(NULL, reinterpret_cast<LPVOID*>(&dd7), IID_IDirectDraw7, NULL);
        if (FAILED(hResult) || dd7 == NULL) break;
        dd7->SetCooperativeLevel(hWnd, DDSCL_NORMAL);

        DDSURFACEDESC2 desc = {};
        desc.dwSize = sizeof(desc);
        desc.dwFlags = DDSD_CAPS | DDSD_WIDTH | DDSD_HEIGHT | DDSD_PIXELFORMAT;
        desc.dwWidth = 32;
        desc.dwHeight = 32;
        desc.ddsCaps.dwCaps = DDSCAPS_PRIMARYSURFACE;
        desc.ddpfPixelFormat.dwSize = sizeof(desc.ddpfPixelFormat);
        desc.ddpfPixelFormat.dwFlags = DDPF_RGB;
        desc.ddpfPixelFormat.dwRGBBitCount = 32;
        desc.ddpfPixelFormat.dwRBitMask = 0x00FF0000;
        desc.ddpfPixelFormat.dwGBitMask = 0x0000FF00;
        desc.ddpfPixelFormat.dwBBitMask = 0x000000FF;
        if (FAILED(dd7->CreateSurface(&desc, &primary, NULL)) || primary == NULL) break;

        ::SetWindowPos(hWnd, HWND_TOPMOST, 120, 80, 0, 0, SWP_NOSIZE | SWP_NOACTIVATE);
        hChild = CreateWindowExA(0, "STATIC", "", WS_CHILD | WS_VISIBLE,
            8, 8, 16, 16, hWnd, NULL, hInstance, NULL);
        if (hChild == NULL) break;
        ShowWindow(hChild, SW_SHOW);

        POINT origin = {0, 0};
        ::ClientToScreen(hWnd, &origin);
        if (origin.x == 0 && origin.y == 0) break;

        src = smokeCreateSurface(dd7, 32, 32, 32);
        if (src == NULL) break;
        if (FAILED(dd7->CreateClipper(0, &clipper, NULL)) || clipper == NULL) break;
        if (clipper->SetHWnd(0, hWnd) != DD_OK) break;
        if (primary->SetClipper(clipper) != DD_OK) break;

        if (!smokeFillSurface(src, 32, 0x00112233)) break;
        if (!smokeFillSurface(primary, 32, 0x00445566)) break;
        RECT clientScreen = { origin.x, origin.y, origin.x + 32, origin.y + 32 };
        if (primary->Blt(&clientScreen, src, NULL, DDBLT_WAIT, NULL) != DD_OK) break;
        if (!smokeExpectPixel(primary, 32, 0, 0, 0x00112233, "Window offset blit outside child")) break;
        if (!smokeExpectPixel(primary, 32, 12, 12, 0x00445566, "Window offset blit under child")) break;

        if (smokeColorFill(primary, &clientScreen, 0x00AABBCC) != DD_OK) break;
        if (!smokeExpectPixel(primary, 32, 0, 0, 0x00AABBCC, "Window offset fill outside child")) break;
        if (!smokeExpectPixel(primary, 32, 12, 12, 0x00445566, "Window offset fill under child")) break;

        // Repeat with a negative screen origin at the top-left edge of the primary monitor.
        // Only the bottom-right quarter of the client area is visible on screen.
        POINT frameOffset = {0, 0};
        ::SetWindowPos(hWnd, NULL, 0, 0, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
        ::ClientToScreen(hWnd, &frameOffset);
        ::SetWindowPos(hWnd, NULL, -16 - frameOffset.x, -16 - frameOffset.y, 0, 0,
            SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
        origin.x = 0;
        origin.y = 0;
        ::ClientToScreen(hWnd, &origin);
        if (origin.x >= 0 || origin.y >= 0)
        {
            fprintf(stderr, "FAIL Negative offset origin (%ld,%ld)\n",
                static_cast<long>(origin.x), static_cast<long>(origin.y));
            break;
        }

        if (!smokeFillSurface(src, 32, 0x00112233)) break;
        if (!smokeFillSurface(primary, 32, 0x00445566)) break;
        RECT negativeClientScreen = { origin.x, origin.y, origin.x + 32, origin.y + 32 };
        if (primary->Blt(&negativeClientScreen, src, NULL, DDBLT_WAIT, NULL) != DD_OK) break;
        if (!smokeExpectPixel(primary, 32, 4, 4, 0x00445566, "Negative offset blit off screen")) break;
        if (!smokeExpectPixel(primary, 32, 20, 20, 0x00445566, "Negative offset blit under child")) break;
        if (!smokeExpectPixel(primary, 32, 26, 26, 0x00112233, "Negative offset blit visible outside child")) break;

        if (smokeColorFill(primary, &negativeClientScreen, 0x00AABBCC) != DD_OK) break;
        if (!smokeExpectPixel(primary, 32, 4, 4, 0x00445566, "Negative offset fill off screen")) break;
        if (!smokeExpectPixel(primary, 32, 20, 20, 0x00445566, "Negative offset fill under child")) break;
        if (!smokeExpectPixel(primary, 32, 26, 26, 0x00AABBCC, "Negative offset fill visible outside child")) break;

        // Move back to positive screen coordinates and use a positive destination rectangle again.
        ::SetWindowPos(hWnd, NULL, 120, 80, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
        origin.x = 0;
        origin.y = 0;
        ::ClientToScreen(hWnd, &origin);
        if (origin.x <= 0 || origin.y <= 0)
        {
            fprintf(stderr, "FAIL Positive offset origin (%ld,%ld)\n",
                static_cast<long>(origin.x), static_cast<long>(origin.y));
            break;
        }

        if (!smokeFillSurface(src, 32, 0x00112233)) break;
        if (!smokeFillSurface(primary, 32, 0x00445566)) break;
        RECT positiveClientScreen = { origin.x, origin.y, origin.x + 32, origin.y + 32 };
        if (primary->Blt(&positiveClientScreen, src, NULL, DDBLT_WAIT, NULL) != DD_OK) break;
        if (!smokeExpectPixel(primary, 32, 0, 0, 0x00112233, "Positive offset blit outside child")) break;
        if (!smokeExpectPixel(primary, 32, 12, 12, 0x00445566, "Positive offset blit under child")) break;
        if (!smokeExpectPixel(primary, 32, 31, 31, 0x00112233, "Positive offset blit last")) break;

        if (smokeColorFill(primary, &positiveClientScreen, 0x00AABBCC) != DD_OK) break;
        if (!smokeExpectPixel(primary, 32, 0, 0, 0x00AABBCC, "Positive offset fill outside child")) break;
        if (!smokeExpectPixel(primary, 32, 12, 12, 0x00445566, "Positive offset fill under child")) break;

        if (primary->SetClipper(NULL) != DD_OK) break;
        if (clipper->Release() != 0) break;
        clipper = NULL;
        if (primary->Release() != 0) break;
        primary = NULL;
        if (src->Release() != 0) break;
        src = NULL;
        if (dd7->Release() != 0) break;
        dd7 = NULL;

        exitCode = 0;
    } while (false);

    if (clipper != NULL) clipper->Release();
    if (primary != NULL) primary->Release();
    if (src != NULL) src->Release();
    if (dd7 != NULL) dd7->Release();
    if (hChild != NULL) DestroyWindow(hChild);
    DestroyWindow(hWnd);
    UnregisterClassA(windowClassName, hInstance);
    return exitCode;
}

static int runWindowCoverHelper(int argc, char** argv)
{
    if (argc != 6) return 1;
    long x = 0;
    long y = 0;
    if (sscanf(argv[2], "%ld", &x) != 1 || sscanf(argv[3], "%ld", &y) != 1) return 1;

    HANDLE hReady = OpenEventA(EVENT_MODIFY_STATE, FALSE, argv[4]);
    HANDLE hDone = OpenEventA(SYNCHRONIZE, FALSE, argv[5]);
    if (hReady == NULL || hDone == NULL)
    {
        if (hReady != NULL) CloseHandle(hReady);
        if (hDone != NULL) CloseHandle(hDone);
        return 1;
    }

    const char* const windowClassName = "DxEmuSmokeCrossProcessCoverWindow";
    HINSTANCE hInstance = GetModuleHandleA(NULL);
    WNDCLASSA windowClass = {};
    windowClass.lpfnWndProc = DefWindowProcA;
    windowClass.hInstance = hInstance;
    windowClass.lpszClassName = windowClassName;
    if (RegisterClassA(&windowClass) == 0)
    {
        CloseHandle(hReady);
        CloseHandle(hDone);
        return 1;
    }

    HWND hWnd = CreateWindowExA(WS_EX_TOPMOST, windowClassName, "cover", WS_POPUP,
        static_cast<int>(x), static_cast<int>(y), 16, 16, NULL, NULL, hInstance, NULL);
    int exitCode = 1;
    if (hWnd != NULL)
    {
        ::SetWindowPos(hWnd, HWND_TOPMOST, static_cast<int>(x), static_cast<int>(y), 16, 16,
            SWP_SHOWWINDOW | SWP_NOACTIVATE);
        ::UpdateWindow(hWnd);
        SetEvent(hReady);

        // Keep the message queue active while the parent checks clipping.
        const DWORD startTime = GetTickCount();
        for (;;)
        {
            const DWORD elapsed = GetTickCount() - startTime;
            if (elapsed >= 15000) break;
            DWORD wait = MsgWaitForMultipleObjects(1, &hDone, FALSE, 15000 - elapsed, QS_ALLINPUT);
            if (wait == WAIT_OBJECT_0) break;
            if (wait != WAIT_OBJECT_0 + 1) break;
            MSG msg;
            while (PeekMessageA(&msg, NULL, 0, 0, PM_REMOVE))
            {
                TranslateMessage(&msg);
                DispatchMessageA(&msg);
            }
        }

        DestroyWindow(hWnd);
        exitCode = 0;
    }

    UnregisterClassA(windowClassName, hInstance);
    CloseHandle(hReady);
    CloseHandle(hDone);
    return exitCode;
}

static int testWindowClipperOccluded(HMODULE hModule)
{
    if (getenv("CI") != NULL)
    {
        fprintf(stderr, "SKIP WindowClipperOccluded (CI)\n");
        fflush(stderr);
        return 0;
    }
    if (getenv("DDRAW_PROXY") != NULL || getenv("DDRAW_D3D9_REF") != NULL)
    {
        fprintf(stderr, "SKIP WindowClipperOccluded (proxy/REF/headless)\n");
        fflush(stderr);
        return 0;
    }

    DirectDrawCreateExProc createEx = reinterpret_cast<DirectDrawCreateExProc>(
        GetProcAddress(hModule, "DirectDrawCreateEx"));
    if (createEx == NULL) return 1;

    const char* const windowClassName = "DxEmuSmokeWindowClipperOccludedWindow";
    HINSTANCE hInstance = GetModuleHandleA(NULL);
    WNDCLASSA windowClass = {};
    windowClass.lpfnWndProc = DefWindowProcA;
    windowClass.hInstance = hInstance;
    windowClass.lpszClassName = windowClassName;
    if (RegisterClassA(&windowClass) == 0) return 1;

    HWND hWnd = CreateWindowExA(0, windowClassName, "test", WS_POPUP,
        0, 0, 32, 32, NULL, NULL, hInstance, NULL);
    if (hWnd == NULL) { UnregisterClassA(windowClassName, hInstance); return 1; }
    ShowWindow(hWnd, SW_SHOW);

    IDirectDraw7* dd7 = NULL;
    IDirectDrawSurface7* primary = NULL;
    IDirectDrawSurface7* src = NULL;
    IDirectDrawClipper* clipper = NULL;
    HWND hCover = NULL;
    HANDLE hReady = NULL;
    HANDLE hDone = NULL;
    HANDLE hChildProcess = NULL;
    int exitCode = 1;

    do
    {
        HRESULT hResult = createEx(NULL, reinterpret_cast<LPVOID*>(&dd7), IID_IDirectDraw7, NULL);
        if (FAILED(hResult) || dd7 == NULL) break;
        dd7->SetCooperativeLevel(hWnd, DDSCL_NORMAL);

        DDSURFACEDESC2 desc = {};
        desc.dwSize = sizeof(desc);
        desc.dwFlags = DDSD_CAPS | DDSD_WIDTH | DDSD_HEIGHT | DDSD_PIXELFORMAT;
        desc.dwWidth = 32;
        desc.dwHeight = 32;
        desc.ddsCaps.dwCaps = DDSCAPS_PRIMARYSURFACE;
        desc.ddpfPixelFormat.dwSize = sizeof(desc.ddpfPixelFormat);
        desc.ddpfPixelFormat.dwFlags = DDPF_RGB;
        desc.ddpfPixelFormat.dwRGBBitCount = 32;
        desc.ddpfPixelFormat.dwRBitMask = 0x00FF0000;
        desc.ddpfPixelFormat.dwGBitMask = 0x0000FF00;
        desc.ddpfPixelFormat.dwBBitMask = 0x000000FF;
        if (FAILED(dd7->CreateSurface(&desc, &primary, NULL)) || primary == NULL) break;

        ::SetWindowPos(hWnd, HWND_TOPMOST, 140, 100, 0, 0, SWP_NOSIZE | SWP_NOACTIVATE);
        POINT origin = {0, 0};
        ::ClientToScreen(hWnd, &origin);
        if (origin.x <= 0 || origin.y <= 0) break;

        hCover = CreateWindowExA(0, windowClassName, "cover", WS_POPUP,
            origin.x + 8, origin.y + 8, 16, 16, NULL, NULL, hInstance, NULL);
        if (hCover == NULL) break;
        ::SetWindowPos(hCover, HWND_TOPMOST, origin.x + 8, origin.y + 8, 16, 16,
            SWP_SHOWWINDOW | SWP_NOACTIVATE);
        ::UpdateWindow(hCover);

        src = smokeCreateSurface(dd7, 32, 32, 32);
        if (src == NULL) break;
        if (FAILED(dd7->CreateClipper(0, &clipper, NULL)) || clipper == NULL) break;
        if (clipper->SetHWnd(0, hWnd) != DD_OK) break;
        if (primary->SetClipper(clipper) != DD_OK) break;

        if (!smokeFillSurface(src, 32, 0x00112233)) break;
        if (!smokeFillSurface(primary, 32, 0x00445566)) break;
        RECT clientScreen = { origin.x, origin.y, origin.x + 32, origin.y + 32 };
        if (primary->Blt(&clientScreen, src, NULL, DDBLT_WAIT, NULL) != DD_OK) break;
        if (!smokeExpectPixel(primary, 32, 0, 0, 0x00112233, "Occluded blit outside cover")) break;
        if (!smokeExpectPixel(primary, 32, 12, 12, 0x00445566, "Occluded blit under cover")) break;
        if (!smokeExpectPixel(primary, 32, 31, 31, 0x00112233, "Occluded blit after cover")) break;

        if (smokeColorFill(primary, &clientScreen, 0x00AABBCC) != DD_OK) break;
        if (!smokeExpectPixel(primary, 32, 0, 0, 0x00AABBCC, "Occluded fill outside cover")) break;
        if (!smokeExpectPixel(primary, 32, 12, 12, 0x00445566, "Occluded fill under cover")) break;

        BOOL initialChanged = FALSE;
        if (clipper->IsClipListChanged(&initialChanged) != DD_OK) break;
        if (!smokeExpectClipListChanged(clipper, FALSE, "Occluded initial changed cleared")) break;

        // Move the cover away and back over the game window.
        ::SetWindowPos(hCover, NULL, origin.x + 100, origin.y + 100, 0, 0,
            SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
        if (!smokeExpectClipListChangeAndClear(clipper, "Cover moved away")) break;
        if (!smokeFillSurface(primary, 32, 0x00445566)) break;
        if (primary->Blt(&clientScreen, src, NULL, DDBLT_WAIT, NULL) != DD_OK) break;
        if (!smokeExpectPixel(primary, 32, 12, 12, 0x00112233, "Cover away area visible")) break;

        ::SetWindowPos(hCover, NULL, origin.x + 8, origin.y + 8, 0, 0,
            SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
        if (!smokeExpectClipListChangeAndClear(clipper, "Cover moved over")) break;
        if (!smokeFillSurface(primary, 32, 0x00445566)) break;
        if (primary->Blt(&clientScreen, src, NULL, DDBLT_WAIT, NULL) != DD_OK) break;
        if (!smokeExpectPixel(primary, 32, 12, 12, 0x00445566, "Cover over area hidden")) break;

        // Move the cover window and check that the clip region follows it.
        ::SetWindowPos(hCover, NULL, origin.x + 16, origin.y + 16, 0, 0,
            SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
        if (!smokeExpectClipListChangeAndClear(clipper, "Cover moved")) break;
        if (!smokeFillSurface(primary, 32, 0x00445566)) break;
        if (primary->Blt(&clientScreen, src, NULL, DDBLT_WAIT, NULL) != DD_OK) break;
        if (!smokeExpectPixel(primary, 32, 12, 12, 0x00112233, "Moved cover old area visible")) break;
        if (!smokeExpectPixel(primary, 32, 20, 20, 0x00445566, "Moved cover new area hidden")) break;

        // Hiding the cover restores clipping on the next blit.
        ::ShowWindow(hCover, SW_HIDE);
        if (!smokeExpectClipListChangeAndClear(clipper, "Cover hidden")) break;
        if (!smokeFillSurface(primary, 32, 0x00445566)) break;
        if (primary->Blt(&clientScreen, src, NULL, DDBLT_WAIT, NULL) != DD_OK) break;
        if (!smokeExpectPixel(primary, 32, 12, 12, 0x00112233, "Hidden cover old area visible")) break;
        if (!smokeExpectPixel(primary, 32, 20, 20, 0x00112233, "Hidden cover new area visible")) break;

        // Show it again, then destroy it and check the next blit.
        ::ShowWindow(hCover, SW_SHOWNOACTIVATE);
        ::SetWindowPos(hCover, HWND_TOPMOST, 0, 0, 0, 0,
            SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
        if (!smokeExpectClipListChangeAndClear(clipper, "Cover shown")) break;
        if (!smokeFillSurface(primary, 32, 0x00445566)) break;
        if (primary->Blt(&clientScreen, src, NULL, DDBLT_WAIT, NULL) != DD_OK) break;
        if (!smokeExpectPixel(primary, 32, 20, 20, 0x00445566, "Shown cover new area hidden")) break;

        DestroyWindow(hCover);
        hCover = NULL;
        if (!smokeExpectClipListChangeAndClear(clipper, "Cover destroyed")) break;
        if (!smokeFillSurface(primary, 32, 0x00445566)) break;
        if (primary->Blt(&clientScreen, src, NULL, DDBLT_WAIT, NULL) != DD_OK) break;
        if (!smokeExpectPixel(primary, 32, 20, 20, 0x00112233, "Destroyed cover new area visible")) break;

        // An opaque layered window must still obscure the game window.
        hCover = CreateWindowExA(WS_EX_LAYERED, windowClassName, "layered cover", WS_POPUP,
            origin.x + 8, origin.y + 8, 16, 16, NULL, NULL, hInstance, NULL);
        if (hCover == NULL) break;
        if (!::SetLayeredWindowAttributes(hCover, 0, 255, LWA_ALPHA)) break;
        ::SetWindowPos(hCover, HWND_TOPMOST, origin.x + 8, origin.y + 8, 16, 16,
            SWP_SHOWWINDOW | SWP_NOACTIVATE);
        ::UpdateWindow(hCover);

        if (!smokeFillSurface(src, 32, 0x00112233)) break;
        if (!smokeFillSurface(primary, 32, 0x00445566)) break;
        if (primary->Blt(&clientScreen, src, NULL, DDBLT_WAIT, NULL) != DD_OK) break;
        if (!smokeExpectPixel(primary, 32, 0, 0, 0x00112233, "Layered cover blit outside cover")) break;
        if (!smokeExpectPixel(primary, 32, 12, 12, 0x00445566, "Layered cover blit under cover")) break;

        if (smokeColorFill(primary, &clientScreen, 0x00AABBCC) != DD_OK) break;
        if (!smokeExpectPixel(primary, 32, 0, 0, 0x00AABBCC, "Layered cover fill outside cover")) break;
        if (!smokeExpectPixel(primary, 32, 12, 12, 0x00445566, "Layered cover fill under cover")) break;

        DestroyWindow(hCover);
        hCover = NULL;

        // A shaped cover window must subtract only its window region.
        hCover = CreateWindowExA(0, windowClassName, "shaped cover", WS_POPUP,
            origin.x + 8, origin.y + 8, 16, 16, NULL, NULL, hInstance, NULL);
        if (hCover == NULL) break;
        HRGN hShapedRgn = ::CreateRectRgn(0, 0, 8, 8);
        if (hShapedRgn == NULL) break;
        if (!::SetWindowRgn(hCover, hShapedRgn, TRUE))
        {
            ::DeleteObject(hShapedRgn);
            break;
        }
        ::SetWindowPos(hCover, HWND_TOPMOST, origin.x + 8, origin.y + 8, 16, 16,
            SWP_SHOWWINDOW | SWP_NOACTIVATE);
        ::UpdateWindow(hCover);

        if (!smokeFillSurface(src, 32, 0x00112233)) break;
        if (!smokeFillSurface(primary, 32, 0x00445566)) break;
        if (primary->Blt(&clientScreen, src, NULL, DDBLT_WAIT, NULL) != DD_OK) break;
        if (!smokeExpectPixel(primary, 32, 12, 12, 0x00445566, "Shaped cover blit inside region")) break;
        if (!smokeExpectPixel(primary, 32, 20, 20, 0x00112233, "Shaped cover blit outside region")) break;

        if (smokeColorFill(primary, &clientScreen, 0x00AABBCC) != DD_OK) break;
        if (!smokeExpectPixel(primary, 32, 12, 12, 0x00445566, "Shaped cover fill inside region")) break;
        if (!smokeExpectPixel(primary, 32, 20, 20, 0x00AABBCC, "Shaped cover fill outside region")) break;

        DestroyWindow(hCover);
        hCover = NULL;

        // A WS_EX_TRANSPARENT layered overlay must not obscure the game window.
        hCover = CreateWindowExA(WS_EX_LAYERED | WS_EX_TRANSPARENT, windowClassName,
            "transparent overlay", WS_POPUP, origin.x + 8, origin.y + 8, 16, 16,
            NULL, NULL, hInstance, NULL);
        if (hCover == NULL) break;
        if (!::SetLayeredWindowAttributes(hCover, 0, 128, LWA_ALPHA)) break;
        ::SetWindowPos(hCover, HWND_TOPMOST, origin.x + 8, origin.y + 8, 16, 16,
            SWP_SHOWWINDOW | SWP_NOACTIVATE);
        ::UpdateWindow(hCover);

        if (!smokeFillSurface(src, 32, 0x00112233)) break;
        if (!smokeFillSurface(primary, 32, 0x00445566)) break;
        if (primary->Blt(&clientScreen, src, NULL, DDBLT_WAIT, NULL) != DD_OK) break;
        if (!smokeExpectPixel(primary, 32, 0, 0, 0x00112233, "Transparent overlay blit outside overlay")) break;
        if (!smokeExpectPixel(primary, 32, 12, 12, 0x00112233, "Transparent overlay blit under overlay")) break;

        if (smokeColorFill(primary, &clientScreen, 0x00AABBCC) != DD_OK) break;
        if (!smokeExpectPixel(primary, 32, 0, 0, 0x00AABBCC, "Transparent overlay fill outside overlay")) break;
        if (!smokeExpectPixel(primary, 32, 12, 12, 0x00AABBCC, "Transparent overlay fill under overlay")) break;

        DestroyWindow(hCover);
        hCover = NULL;

        // Repeat with the cover window in another process.
        char readyName[64];
        char doneName[64];
        snprintf(readyName, sizeof(readyName), "DxEmuSmokeCoverReady_%lu_%lu",
            static_cast<unsigned long>(GetCurrentProcessId()),
            static_cast<unsigned long>(GetTickCount()));
        snprintf(doneName, sizeof(doneName), "DxEmuSmokeCoverDone_%lu_%lu",
            static_cast<unsigned long>(GetCurrentProcessId()),
            static_cast<unsigned long>(GetTickCount()));
        hReady = CreateEventA(NULL, TRUE, FALSE, readyName);
        hDone = CreateEventA(NULL, TRUE, FALSE, doneName);
        if (hReady == NULL || hDone == NULL) break;

        char exePath[MAX_PATH];
        if (GetModuleFileNameA(NULL, exePath, sizeof(exePath)) == 0) break;
        char commandLine[1024];
        snprintf(commandLine, sizeof(commandLine),
            "\"%s\" --window-cover-helper %ld %ld \"%s\" \"%s\"",
            exePath, static_cast<long>(origin.x + 8), static_cast<long>(origin.y + 8),
            readyName, doneName);

        STARTUPINFOA startupInfo = {};
        startupInfo.cb = sizeof(startupInfo);
        PROCESS_INFORMATION processInfo = {};
        if (!CreateProcessA(exePath, commandLine, NULL, NULL, FALSE, 0, NULL, NULL,
            &startupInfo, &processInfo))
            break;
        CloseHandle(processInfo.hThread);
        hChildProcess = processInfo.hProcess;
        if (WaitForSingleObject(hReady, 10000) != WAIT_OBJECT_0)
        {
            fprintf(stderr, "FAIL CrossProcessOccluded cover helper did not start\n");
            break;
        }
        HWND hRemoteCover = FindWindowA("DxEmuSmokeCrossProcessCoverWindow", "cover");
        if (hRemoteCover == NULL)
        {
            fprintf(stderr, "FAIL CrossProcessOccluded cover window not found\n");
            break;
        }
        DWORD coverProcessId = 0;
        GetWindowThreadProcessId(hRemoteCover, &coverProcessId);
        if (coverProcessId != processInfo.dwProcessId)
        {
            fprintf(stderr, "FAIL CrossProcessOccluded cover window is not from the helper process\n");
            break;
        }
        ::SetWindowPos(hRemoteCover, HWND_TOPMOST, origin.x + 8, origin.y + 8, 16, 16,
            SWP_SHOWWINDOW | SWP_NOACTIVATE);
        if (!smokeExpectClipListChangeAndClear(clipper, "Cross-process cover")) break;

        if (!smokeFillSurface(src, 32, 0x00112233)) break;
        if (!smokeFillSurface(primary, 32, 0x00445566)) break;
        if (primary->Blt(&clientScreen, src, NULL, DDBLT_WAIT, NULL) != DD_OK) break;
        if (!smokeExpectPixel(primary, 32, 0, 0, 0x00112233, "CrossProcessOccluded blit outside cover")) break;
        if (!smokeExpectPixel(primary, 32, 12, 12, 0x00445566, "CrossProcessOccluded blit under cover")) break;
        if (!smokeExpectPixel(primary, 32, 31, 31, 0x00112233, "CrossProcessOccluded blit after cover")) break;

        if (smokeColorFill(primary, &clientScreen, 0x00AABBCC) != DD_OK) break;
        if (!smokeExpectPixel(primary, 32, 0, 0, 0x00AABBCC, "CrossProcessOccluded fill outside cover")) break;
        if (!smokeExpectPixel(primary, 32, 12, 12, 0x00445566, "CrossProcessOccluded fill under cover")) break;

        if (primary->SetClipper(NULL) != DD_OK) break;
        if (clipper->Release() != 0) break;
        clipper = NULL;
        if (primary->Release() != 0) break;
        primary = NULL;
        if (src->Release() != 0) break;
        src = NULL;
        if (dd7->Release() != 0) break;
        dd7 = NULL;

        exitCode = 0;
    } while (false);

    if (clipper != NULL) clipper->Release();
    if (primary != NULL) primary->Release();
    if (src != NULL) src->Release();
    if (dd7 != NULL) dd7->Release();
    if (hChildProcess != NULL)
    {
        if (hDone != NULL) SetEvent(hDone);
        if (WaitForSingleObject(hChildProcess, 5000) != WAIT_OBJECT_0)
            TerminateProcess(hChildProcess, 1);
        CloseHandle(hChildProcess);
    }
    if (hReady != NULL) CloseHandle(hReady);
    if (hDone != NULL) CloseHandle(hDone);
    if (hCover != NULL) DestroyWindow(hCover);
    DestroyWindow(hWnd);
    UnregisterClassA(windowClassName, hInstance);
    return exitCode;
}

static int smokeExpectClipRect(IDirectDrawClipper* clipper, const RECT& expected, const char* label)
{
    DWORD required = 0;
    if (clipper->GetClipList(NULL, NULL, &required) != DD_OK || required < sizeof(RGNDATAHEADER) + sizeof(RECT))
    {
        fprintf(stderr, "FAIL %s: size %lu\n", label, static_cast<unsigned long>(required));
        return 0;
    }

    struct ClipBuffer
    {
        RGNDATAHEADER header;
        RECT rects[16];
    } data;
    memset(&data, 0, sizeof(data));
    DWORD size = sizeof(data);
    if (clipper->GetClipList(NULL, reinterpret_cast<LPRGNDATA>(&data), &size) != DD_OK)
    {
        fprintf(stderr, "FAIL %s: GetClipList failed\n", label);
        return 0;
    }
    if (data.header.nCount != 1 || data.rects[0].left != expected.left || data.rects[0].top != expected.top ||
        data.rects[0].right != expected.right || data.rects[0].bottom != expected.bottom)
    {
        fprintf(stderr, "FAIL %s: count=%lu rect=%ld,%ld,%ld,%ld expected=%ld,%ld,%ld,%ld\n", label,
            static_cast<unsigned long>(data.header.nCount),
            static_cast<long>(data.rects[0].left), static_cast<long>(data.rects[0].top),
            static_cast<long>(data.rects[0].right), static_cast<long>(data.rects[0].bottom),
            static_cast<long>(expected.left), static_cast<long>(expected.top),
            static_cast<long>(expected.right), static_cast<long>(expected.bottom));
        return 0;
    }
    return 1;
}

static RECT smokeGetClientScreenRect(HWND hWnd)
{
    RECT client = {0};
    ::GetClientRect(hWnd, &client);
    POINT origin = {0, 0};
    ::ClientToScreen(hWnd, &origin);
    ::OffsetRect(&client, origin.x, origin.y);
    return client;
}

static int testWindowClipperMove(HMODULE hModule)
{
    if (getenv("CI") != NULL)
    {
        fprintf(stderr, "SKIP WindowClipperMove (CI)\n");
        fflush(stderr);
        return 0;
    }

    DirectDrawCreateExProc createEx = reinterpret_cast<DirectDrawCreateExProc>(
        GetProcAddress(hModule, "DirectDrawCreateEx"));
    if (createEx == NULL) return 1;

    const char* const windowClassName = "DxEmuSmokeWindowClipperMoveWindow";
    HINSTANCE hInstance = GetModuleHandleA(NULL);
    WNDCLASSA windowClass = {};
    windowClass.lpfnWndProc = DefWindowProcA;
    windowClass.hInstance = hInstance;
    windowClass.lpszClassName = windowClassName;
    if (RegisterClassA(&windowClass) == 0) return 1;

    HWND hWnd = CreateWindowExA(0, windowClassName, "test", WS_POPUP,
        0, 0, 32, 32, NULL, NULL, hInstance, NULL);
    if (hWnd == NULL) { UnregisterClassA(windowClassName, hInstance); return 1; }
    ShowWindow(hWnd, SW_SHOW);

    IDirectDraw7* dd7 = NULL;
    IDirectDrawSurface7* primary = NULL;
    IDirectDrawClipper* clipper = NULL;
    int exitCode = 1;

    do
    {
        HRESULT hResult = createEx(NULL, reinterpret_cast<LPVOID*>(&dd7), IID_IDirectDraw7, NULL);
        if (FAILED(hResult) || dd7 == NULL) break;
        dd7->SetCooperativeLevel(hWnd, DDSCL_NORMAL);

        DDSURFACEDESC2 desc = {};
        desc.dwSize = sizeof(desc);
        desc.dwFlags = DDSD_CAPS | DDSD_WIDTH | DDSD_HEIGHT | DDSD_PIXELFORMAT;
        desc.dwWidth = 32;
        desc.dwHeight = 32;
        desc.ddsCaps.dwCaps = DDSCAPS_PRIMARYSURFACE;
        desc.ddpfPixelFormat.dwSize = sizeof(desc.ddpfPixelFormat);
        desc.ddpfPixelFormat.dwFlags = DDPF_RGB;
        desc.ddpfPixelFormat.dwRGBBitCount = 32;
        desc.ddpfPixelFormat.dwRBitMask = 0x00FF0000;
        desc.ddpfPixelFormat.dwGBitMask = 0x0000FF00;
        desc.ddpfPixelFormat.dwBBitMask = 0x000000FF;
        if (FAILED(dd7->CreateSurface(&desc, &primary, NULL)) || primary == NULL) break;

        ::SetWindowPos(hWnd, HWND_TOPMOST, 200, 160, 0, 0, SWP_NOSIZE | SWP_NOACTIVATE);
        if (FAILED(dd7->CreateClipper(0, &clipper, NULL)) || clipper == NULL) break;
        if (clipper->SetHWnd(0, hWnd) != DD_OK) break;
        if (primary->SetClipper(clipper) != DD_OK) break;

        if (!smokeExpectClipRect(clipper, smokeGetClientScreenRect(hWnd), "Move initial clip list")) break;

        // Consume any initial change flag before moving the window.
        BOOL changed = FALSE;
        if (clipper->IsClipListChanged(&changed) != DD_OK) break;

        RECT windowRect = {0};
        ::GetWindowRect(hWnd, &windowRect);
        ::SetWindowPos(hWnd, NULL, windowRect.left + 60, windowRect.top + 40, 0, 0,
            SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);

        changed = FALSE;
        if (clipper->IsClipListChanged(&changed) != DD_OK || !changed)
        {
            fprintf(stderr, "FAIL Move changed flag not set\n");
            break;
        }
        changed = TRUE;
        if (clipper->IsClipListChanged(&changed) != DD_OK || changed)
        {
            fprintf(stderr, "FAIL Move changed flag not cleared\n");
            break;
        }

        if (!smokeExpectClipRect(clipper, smokeGetClientScreenRect(hWnd), "Move updated clip list")) break;

        changed = TRUE;
        if (clipper->IsClipListChanged(&changed) != DD_OK || changed)
        {
            fprintf(stderr, "FAIL Move changed flag after GetClipList\n");
            break;
        }

        // Move again and check IsClipListChanged and GetClipList follow the window.
        ::SetWindowPos(hWnd, NULL, windowRect.left - 30, windowRect.top + 50, 0, 0,
            SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
        changed = FALSE;
        if (clipper->IsClipListChanged(&changed) != DD_OK || !changed)
        {
            fprintf(stderr, "FAIL Second move changed flag not set\n");
            break;
        }
        if (!smokeExpectClipRect(clipper, smokeGetClientScreenRect(hWnd), "Second move clip list")) break;
        changed = TRUE;
        if (clipper->IsClipListChanged(&changed) != DD_OK || changed)
        {
            fprintf(stderr, "FAIL Second move changed flag after GetClipList\n");
            break;
        }

        if (primary->SetClipper(NULL) != DD_OK) break;
        if (clipper->Release() != 0) break;
        clipper = NULL;
        if (primary->Release() != 0) break;
        primary = NULL;
        if (dd7->Release() != 0) break;
        dd7 = NULL;

        exitCode = 0;
    } while (false);

    if (clipper != NULL) clipper->Release();
    if (primary != NULL) primary->Release();
    if (dd7 != NULL) dd7->Release();
    DestroyWindow(hWnd);
    UnregisterClassA(windowClassName, hInstance);
    return exitCode;
}

static int testFlipClipper(HMODULE hModule)
{
    if (getenv("CI") != NULL)
    {
        fprintf(stderr, "SKIP FlipClipper (CI)\n");
        fflush(stderr);
        return 0;
    }

    DirectDrawCreateExProc createEx = reinterpret_cast<DirectDrawCreateExProc>(
        GetProcAddress(hModule, "DirectDrawCreateEx"));
    if (createEx == NULL) return 1;

    const char* const windowClassName = "DxEmuSmokeFlipClipperWindow";
    HINSTANCE hInstance = GetModuleHandleA(NULL);
    WNDCLASSA windowClass = {};
    windowClass.lpfnWndProc = DefWindowProcA;
    windowClass.hInstance = hInstance;
    windowClass.lpszClassName = windowClassName;
    if (RegisterClassA(&windowClass) == 0) return 1;

    HWND hWnd = CreateWindowExA(0, windowClassName, "test", WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 64, 64, NULL, NULL, hInstance, NULL);
    if (hWnd == NULL) { UnregisterClassA(windowClassName, hInstance); return 1; }

    IDirectDraw7* dd7 = NULL;
    IDirectDrawSurface7* primary = NULL;
    IDirectDrawSurface7* backbuffer = NULL;
    IDirectDrawSurface7* src = NULL;
    IDirectDrawClipper* clipper = NULL;
    int exitCode = 1;

    do
    {
        HRESULT hResult = createEx(NULL, reinterpret_cast<LPVOID*>(&dd7), IID_IDirectDraw7, NULL);
        if (FAILED(hResult) || dd7 == NULL) break;
        dd7->SetCooperativeLevel(hWnd, DDSCL_NORMAL);

        DDSURFACEDESC2 desc = {};
        desc.dwSize = sizeof(desc);
        desc.dwFlags = DDSD_CAPS | DDSD_WIDTH | DDSD_HEIGHT | DDSD_PIXELFORMAT | DDSD_BACKBUFFERCOUNT;
        desc.dwWidth = 16;
        desc.dwHeight = 16;
        desc.dwBackBufferCount = 1;
        desc.ddsCaps.dwCaps = DDSCAPS_PRIMARYSURFACE | DDSCAPS_FLIP | DDSCAPS_COMPLEX;
        desc.ddpfPixelFormat.dwSize = sizeof(desc.ddpfPixelFormat);
        desc.ddpfPixelFormat.dwFlags = DDPF_RGB;
        desc.ddpfPixelFormat.dwRGBBitCount = 32;
        desc.ddpfPixelFormat.dwRBitMask = 0x00FF0000;
        desc.ddpfPixelFormat.dwGBitMask = 0x0000FF00;
        desc.ddpfPixelFormat.dwBBitMask = 0x000000FF;
        if (FAILED(dd7->CreateSurface(&desc, &primary, NULL)) || primary == NULL) break;

        DDSCAPS2 backCaps = {};
        backCaps.dwCaps = DDSCAPS_BACKBUFFER;
        if (FAILED(primary->GetAttachedSurface(&backCaps, &backbuffer)) || backbuffer == NULL) break;

        src = smokeCreateSurface(dd7, 16, 16, 32);
        if (src == NULL) break;
        if (FAILED(dd7->CreateClipper(0, &clipper, NULL)) || clipper == NULL) break;

        struct { RGNDATAHEADER h; RECT r[1]; } data;
        memset(&data, 0, sizeof(data));
        data.h.dwSize = sizeof(RGNDATAHEADER);
        data.h.iType = RDH_RECTANGLES;
        data.h.nCount = 1;
        data.h.nRgnSize = sizeof(RECT);
        data.h.rcBound.left = 2; data.h.rcBound.top = 2;
        data.h.rcBound.right = 6; data.h.rcBound.bottom = 6;
        data.r[0].left = 2; data.r[0].top = 2; data.r[0].right = 6; data.r[0].bottom = 6;
        if (clipper->SetClipList(reinterpret_cast<LPRGNDATA>(&data), 0) != DD_OK) break;
        if (backbuffer->SetClipper(clipper) != DD_OK) break;

        if (!smokeFillSurface(src, 32, 0x00112233)) break;
        if (!smokeFillSurface(backbuffer, 32, 0x00445566)) break;
        if (backbuffer->Blt(NULL, src, NULL, DDBLT_WAIT, NULL) != DD_OK) break;
        if (!smokeExpectPixel(backbuffer, 32, 2, 2, 0x00112233, "FlipClipper blit inside")) break;
        if (!smokeExpectPixel(backbuffer, 32, 0, 0, 0x00445566, "FlipClipper blit outside")) break;

        if (smokeColorFill(backbuffer, NULL, 0x00AABBCC) != DD_OK) break;
        if (primary->Flip(NULL, DDFLIP_WAIT) != DD_OK) break;
        if (!smokeExpectPixel(primary, 32, 3, 3, 0x00AABBCC, "FlipClipper flipped inside")) break;
        if (!smokeExpectPixel(primary, 32, 0, 0, 0x00445566, "FlipClipper flipped outside")) break;

        if (backbuffer->SetClipper(NULL) != DD_OK) break;
        if (clipper->Release() != 0) break;
        clipper = NULL;
        backbuffer->Release();
        backbuffer = NULL;
        if (primary->Release() != 0) break;
        primary = NULL;
        if (src->Release() != 0) break;
        src = NULL;
        if (dd7->Release() != 0) break;
        dd7 = NULL;

        exitCode = 0;
    } while (false);

    if (clipper != NULL) clipper->Release();
    if (backbuffer != NULL) backbuffer->Release();
    if (primary != NULL) primary->Release();
    if (src != NULL) src->Release();
    if (dd7 != NULL) dd7->Release();
    DestroyWindow(hWnd);
    UnregisterClassA(windowClassName, hInstance);
    return exitCode;
}

static int testClipListValidation(HMODULE hModule)
{
    if (getenv("CI") != NULL)
    {
        fprintf(stderr, "SKIP ClipListValidation (CI)\n");
        fflush(stderr);
        return 0;
    }

    DirectDrawCreateExProc createEx = reinterpret_cast<DirectDrawCreateExProc>(
        GetProcAddress(hModule, "DirectDrawCreateEx"));
    if (createEx == NULL) return 1;

    const char* const windowClassName = "DxEmuSmokeClipListValidationWindow";
    HINSTANCE hInstance = GetModuleHandleA(NULL);
    WNDCLASSA windowClass = {};
    windowClass.lpfnWndProc = DefWindowProcA;
    windowClass.hInstance = hInstance;
    windowClass.lpszClassName = windowClassName;
    if (RegisterClassA(&windowClass) == 0) return 1;

    HWND hWnd = CreateWindowExA(0, windowClassName, "test", WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 64, 64, NULL, NULL, hInstance, NULL);
    if (hWnd == NULL) { UnregisterClassA(windowClassName, hInstance); return 1; }

    IDirectDraw7* dd7 = NULL;
    IDirectDrawSurface7* dst = NULL;
    IDirectDrawClipper* clipper = NULL;
    int exitCode = 1;

    do
    {
        HRESULT hResult = createEx(NULL, reinterpret_cast<LPVOID*>(&dd7), IID_IDirectDraw7, NULL);
        if (FAILED(hResult) || dd7 == NULL) break;
        dd7->SetCooperativeLevel(hWnd, DDSCL_NORMAL);

        dst = smokeCreateSurface(dd7, 8, 8, 32);
        if (dst == NULL) break;
        if (FAILED(dd7->CreateClipper(0, &clipper, NULL)) || clipper == NULL) break;
        if (dst->SetClipper(clipper) != DD_OK) break;

        struct { RGNDATAHEADER h; RECT r[1]; } data;
        memset(&data, 0, sizeof(data));
        data.h.dwSize = sizeof(RGNDATAHEADER);
        data.h.iType = RDH_RECTANGLES;
        data.h.nCount = 1;
        data.h.nRgnSize = sizeof(RECT);

        data.h.dwSize = sizeof(RGNDATAHEADER) - 1;
        if (clipper->SetClipList(reinterpret_cast<LPRGNDATA>(&data), 0) != DDERR_INVALIDCLIPLIST) break;
        data.h.dwSize = sizeof(RGNDATAHEADER);

        data.h.iType = 0;
        if (clipper->SetClipList(reinterpret_cast<LPRGNDATA>(&data), 0) != DDERR_INVALIDCLIPLIST) break;
        data.h.iType = RDH_RECTANGLES;

        data.h.nCount = 0xFFFFFFFFu;
        data.h.nRgnSize = 0;
        if (clipper->SetClipList(reinterpret_cast<LPRGNDATA>(&data), 0) != DDERR_INVALIDCLIPLIST) break;

        data.h.nCount = 1;
        data.h.nRgnSize = sizeof(RECT) - 1;
        if (clipper->SetClipList(reinterpret_cast<LPRGNDATA>(&data), 0) != DDERR_INVALIDCLIPLIST) break;

        data.h.nRgnSize = sizeof(RECT);
        if (clipper->SetClipList(reinterpret_cast<LPRGNDATA>(&data), 1) != DDERR_INVALIDPARAMS) break;
        if (clipper->SetClipList(NULL, 1) != DDERR_INVALIDPARAMS) break;
        if (clipper->SetClipList(reinterpret_cast<LPRGNDATA>(&data), 0) != DD_OK) break;

        // SetClipList is rejected while the clipper uses a window.
        if (clipper->SetHWnd(0, hWnd) != DD_OK) break;
        if (clipper->SetClipList(reinterpret_cast<LPRGNDATA>(&data), 0) != DDERR_CLIPPERISUSINGHWND) break;
        if (clipper->SetClipList(NULL, 0) != DDERR_CLIPPERISUSINGHWND) break;
        if (clipper->SetHWnd(0, NULL) != DD_OK) break;

        if (dst->SetClipper(NULL) != DD_OK) break;
        if (clipper->Release() != 0) break;
        clipper = NULL;
        if (dst->Release() != 0) break;
        dst = NULL;
        if (dd7->Release() != 0) break;
        dd7 = NULL;

        exitCode = 0;
    } while (false);

    if (clipper != NULL) clipper->Release();
    if (dst != NULL) dst->Release();
    if (dd7 != NULL) dd7->Release();
    DestroyWindow(hWnd);
    UnregisterClassA(windowClassName, hInstance);
    return exitCode;
}

static int testClipperErrorCodes(HMODULE hModule)
{
    if (getenv("CI") != NULL)
    {
        fprintf(stderr, "SKIP ClipperErrorCodes (CI)\n");
        fflush(stderr);
        return 0;
    }

    DirectDrawCreateExProc createEx = reinterpret_cast<DirectDrawCreateExProc>(
        GetProcAddress(hModule, "DirectDrawCreateEx"));
    if (createEx == NULL) return 1;

    const char* const windowClassName = "DxEmuSmokeClipperErrorCodesWindow";
    HINSTANCE hInstance = GetModuleHandleA(NULL);
    WNDCLASSA windowClass = {};
    windowClass.lpfnWndProc = DefWindowProcA;
    windowClass.hInstance = hInstance;
    windowClass.lpszClassName = windowClassName;
    if (RegisterClassA(&windowClass) == 0) return 1;

    HWND hWnd = CreateWindowExA(0, windowClassName, "test", WS_POPUP,
        0, 0, 32, 32, NULL, NULL, hInstance, NULL);
    if (hWnd == NULL) { UnregisterClassA(windowClassName, hInstance); return 1; }
    ShowWindow(hWnd, SW_SHOW);

    IDirectDraw7* dd7 = NULL;
    IDirectDrawClipper* clipper = NULL;
    int exitCode = 1;

    do
    {
        HRESULT hResult = createEx(NULL, reinterpret_cast<LPVOID*>(&dd7), IID_IDirectDraw7, NULL);
        if (FAILED(hResult) || dd7 == NULL) break;
        dd7->SetCooperativeLevel(hWnd, DDSCL_NORMAL);
        ::SetWindowPos(hWnd, HWND_TOPMOST, 240, 200, 0, 0, SWP_NOSIZE | SWP_NOACTIVATE);

        if (FAILED(dd7->CreateClipper(0, &clipper, NULL)) || clipper == NULL) break;

        HWND gotHwnd = NULL;
        if (clipper->GetHWnd(NULL) != DDERR_INVALIDPARAMS) { fprintf(stderr, "FAIL ClipperErrorCodes GetHWnd null\n"); break; }
        if (clipper->GetHWnd(&gotHwnd) != DDERR_NOHWND) { fprintf(stderr, "FAIL ClipperErrorCodes GetHWnd unset\n"); break; }
        if (clipper->SetHWnd(1, hWnd) != DDERR_INVALIDPARAMS) { fprintf(stderr, "FAIL ClipperErrorCodes SetHWnd flags\n"); break; }

        DWORD size = 0;
        if (clipper->GetClipList(NULL, NULL, &size) != DDERR_NOCLIPLIST)
        { fprintf(stderr, "FAIL ClipperErrorCodes GetClipList no list\n"); break; }
        if (clipper->GetClipList(NULL, NULL, NULL) != DDERR_INVALIDPARAMS)
        { fprintf(stderr, "FAIL ClipperErrorCodes GetClipList null size\n"); break; }

        if (clipper->SetHWnd(0, hWnd) != DD_OK) break;
        if (clipper->GetHWnd(&gotHwnd) != DD_OK || gotHwnd != hWnd)
        { fprintf(stderr, "FAIL ClipperErrorCodes GetHWnd\n"); break; }

        size = 0;
        if (clipper->GetClipList(NULL, NULL, &size) != DD_OK || size < sizeof(RGNDATAHEADER) + sizeof(RECT))
        { fprintf(stderr, "FAIL ClipperErrorCodes GetClipList size\n"); break; }

        struct { RGNDATAHEADER header; RECT rects[4]; } clip = {};
        DWORD smallSize = sizeof(RGNDATAHEADER);
        if (clipper->GetClipList(NULL, reinterpret_cast<LPRGNDATA>(&clip), &smallSize) != DDERR_REGIONTOOSMALL)
        { fprintf(stderr, "FAIL ClipperErrorCodes GetClipList small\n"); break; }

        struct { RGNDATAHEADER h; RECT r[1]; } list = {};
        list.h.dwSize = sizeof(RGNDATAHEADER);
        list.h.iType = RDH_RECTANGLES;
        list.h.nCount = 1;
        list.h.nRgnSize = sizeof(RECT);
        list.r[0] = { 0, 0, 8, 8 };
        if (clipper->SetClipList(reinterpret_cast<LPRGNDATA>(&list), 0) != DDERR_CLIPPERISUSINGHWND)
        { fprintf(stderr, "FAIL ClipperErrorCodes SetClipList hwnd\n"); break; }

        if (clipper->SetHWnd(0, NULL) != DD_OK) break;
        if (clipper->GetHWnd(&gotHwnd) != DDERR_NOHWND)
        { fprintf(stderr, "FAIL ClipperErrorCodes GetHWnd after clear\n"); break; }
        if (clipper->SetClipList(reinterpret_cast<LPRGNDATA>(&list), 1) != DDERR_INVALIDPARAMS)
        { fprintf(stderr, "FAIL ClipperErrorCodes SetClipList flags\n"); break; }

        if (clipper->Release() != 0) break;
        clipper = NULL;
        if (dd7->Release() != 0) break;
        dd7 = NULL;

        exitCode = 0;
    } while (false);

    if (clipper != NULL) clipper->Release();
    if (dd7 != NULL) dd7->Release();
    DestroyWindow(hWnd);
    UnregisterClassA(windowClassName, hInstance);
    return exitCode;
}

static int testExclusiveFullscreenWindowClipper(HMODULE hModule)
{
    if (getenv("CI") != NULL)
    {
        fprintf(stderr, "SKIP ExclusiveFullscreenWindowClipper (CI)\n");
        fflush(stderr);
        return 0;
    }

    DirectDrawCreateExProc createEx = reinterpret_cast<DirectDrawCreateExProc>(
        GetProcAddress(hModule, "DirectDrawCreateEx"));
    if (createEx == NULL) return 1;

    const char* const windowClassName = "DxEmuSmokeExclusiveClipperWindow";
    HINSTANCE hInstance = GetModuleHandleA(NULL);
    WNDCLASSA windowClass = {};
    windowClass.lpfnWndProc = DefWindowProcA;
    windowClass.hInstance = hInstance;
    windowClass.lpszClassName = windowClassName;
    if (RegisterClassA(&windowClass) == 0) return 1;

    HWND hWnd = CreateWindowExA(0, windowClassName, "test", WS_POPUP,
        0, 0, 32, 32, NULL, NULL, hInstance, NULL);
    if (hWnd == NULL) { UnregisterClassA(windowClassName, hInstance); return 1; }
    ShowWindow(hWnd, SW_SHOW);

    HWND hChild = CreateWindowExA(0, "STATIC", "", WS_CHILD | WS_VISIBLE,
        8, 8, 16, 16, hWnd, NULL, hInstance, NULL);
    if (hChild == NULL) { DestroyWindow(hWnd); UnregisterClassA(windowClassName, hInstance); return 1; }
    ShowWindow(hChild, SW_SHOW);

    IDirectDraw7* dd7 = NULL;
    IDirectDrawSurface7* primary = NULL;
    IDirectDrawSurface7* src = NULL;
    IDirectDrawClipper* clipper = NULL;
    int exitCode = 1;

    do
    {
        HRESULT hResult = createEx(NULL, reinterpret_cast<LPVOID*>(&dd7), IID_IDirectDraw7, NULL);
        if (FAILED(hResult) || dd7 == NULL) break;
        if (FAILED(dd7->SetCooperativeLevel(hWnd, DDSCL_EXCLUSIVE | DDSCL_FULLSCREEN))) break;

        DDSURFACEDESC2 desc = {};
        desc.dwSize = sizeof(desc);
        desc.dwFlags = DDSD_CAPS | DDSD_WIDTH | DDSD_HEIGHT | DDSD_PIXELFORMAT;
        desc.dwWidth = 32;
        desc.dwHeight = 32;
        desc.ddsCaps.dwCaps = DDSCAPS_PRIMARYSURFACE;
        desc.ddpfPixelFormat.dwSize = sizeof(desc.ddpfPixelFormat);
        desc.ddpfPixelFormat.dwFlags = DDPF_RGB;
        desc.ddpfPixelFormat.dwRGBBitCount = 32;
        desc.ddpfPixelFormat.dwRBitMask = 0x00FF0000;
        desc.ddpfPixelFormat.dwGBitMask = 0x0000FF00;
        desc.ddpfPixelFormat.dwBBitMask = 0x000000FF;
        if (FAILED(dd7->CreateSurface(&desc, &primary, NULL)) || primary == NULL) break;

        src = smokeCreateSurface(dd7, 32, 32, 32);
        if (src == NULL) break;
        if (FAILED(dd7->CreateClipper(0, &clipper, NULL)) || clipper == NULL) break;
        if (clipper->SetHWnd(0, hWnd) != DD_OK) break;
        if (primary->SetClipper(clipper) != DD_OK) break;

        if (!smokeFillSurface(src, 32, 0x00112233)) break;
        if (!smokeFillSurface(primary, 32, 0x00445566)) break;
        if (primary->Blt(NULL, src, NULL, DDBLT_WAIT, NULL) != DD_OK) break;

        // A window clipper must be ignored on the primary surface in exclusive fullscreen mode.
        if (!smokeExpectPixel(primary, 32, 12, 12, 0x00112233, "ExclusiveClipper under child")) break;

        if (primary->SetClipper(NULL) != DD_OK) break;
        if (clipper->Release() != 0) break;
        clipper = NULL;
        if (primary->Release() != 0) break;
        primary = NULL;
        if (src->Release() != 0) break;
        src = NULL;
        if (dd7->Release() != 0) break;
        dd7 = NULL;

        exitCode = 0;
    } while (false);

    if (clipper != NULL) clipper->Release();
    if (primary != NULL) primary->Release();
    if (src != NULL) src->Release();
    if (dd7 != NULL) dd7->Release();
    if (hChild != NULL) DestroyWindow(hChild);
    DestroyWindow(hWnd);
    UnregisterClassA(windowClassName, hInstance);
    return exitCode;
}

static int testEmptyClipper(HMODULE hModule)
{
    if (getenv("CI") != NULL)
    {
        fprintf(stderr, "SKIP EmptyClipper (CI)\n");
        fflush(stderr);
        return 0;
    }

    DirectDrawCreateExProc createEx = reinterpret_cast<DirectDrawCreateExProc>(
        GetProcAddress(hModule, "DirectDrawCreateEx"));
    if (createEx == NULL) return 1;

    const char* const windowClassName = "DxEmuSmokeEmptyClipperWindow";
    HINSTANCE hInstance = GetModuleHandleA(NULL);
    WNDCLASSA windowClass = {};
    windowClass.lpfnWndProc = DefWindowProcA;
    windowClass.hInstance = hInstance;
    windowClass.lpszClassName = windowClassName;
    if (RegisterClassA(&windowClass) == 0) return 1;

    HWND hWnd = CreateWindowExA(0, windowClassName, "test", WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 64, 64, NULL, NULL, hInstance, NULL);
    if (hWnd == NULL) { UnregisterClassA(windowClassName, hInstance); return 1; }

    IDirectDraw7* dd7 = NULL;
    IDirectDrawSurface7* src = NULL;
    IDirectDrawSurface7* dst = NULL;
    IDirectDrawClipper* clipper = NULL;
    HWND hChild = NULL;
    int exitCode = 1;

    do
    {
        HRESULT hResult = createEx(NULL, reinterpret_cast<LPVOID*>(&dd7), IID_IDirectDraw7, NULL);
        if (FAILED(hResult) || dd7 == NULL) break;
        dd7->SetCooperativeLevel(hWnd, DDSCL_NORMAL);

        ShowWindow(hWnd, SW_SHOWNA);
        // A visible child window covers the whole client area, so the clipper region is empty.
        hChild = CreateWindowExA(0, "STATIC", NULL, WS_CHILD | WS_VISIBLE,
            0, 0, 128, 128, hWnd, NULL, hInstance, NULL);
        if (hChild == NULL) break;

        src = smokeCreateSurface(dd7, 8, 8, 32);
        dst = smokeCreateSurface(dd7, 8, 8, 32);
        if (src == NULL || dst == NULL) break;
        if (FAILED(dd7->CreateClipper(0, &clipper, NULL)) || clipper == NULL) break;
        if (clipper->SetHWnd(0, hWnd) != DD_OK) break;
        if (dst->SetClipper(clipper) != DD_OK) break;

        if (!smokeFillSurface(src, 32, 0x00112233)) break;
        if (!smokeFillSurface(dst, 32, 0x00445566)) break;
        if (dst->Blt(NULL, src, NULL, DDBLT_WAIT, NULL) != DD_OK) break;
        if (!smokeExpectPixel(dst, 32, 0, 0, 0x00445566, "EmptyClipper blit first")) break;
        if (!smokeExpectPixel(dst, 32, 7, 7, 0x00445566, "EmptyClipper blit last")) break;
        if (!smokeExpectPixel(dst, 32, 3, 3, 0x00445566, "EmptyClipper blit middle")) break;

        if (smokeColorFill(dst, NULL, 0x00AABBCC) != DD_OK) break;
        if (!smokeExpectPixel(dst, 32, 0, 0, 0x00445566, "EmptyClipper fill first")) break;
        if (!smokeExpectPixel(dst, 32, 7, 7, 0x00445566, "EmptyClipper fill last")) break;
        if (!smokeExpectPixel(dst, 32, 3, 3, 0x00445566, "EmptyClipper fill middle")) break;

        if (dst->SetClipper(NULL) != DD_OK) break;
        if (clipper->Release() != 0) break;
        clipper = NULL;
        if (dst->Release() != 0) break;
        dst = NULL;
        if (src->Release() != 0) break;
        src = NULL;
        if (dd7->Release() != 0) break;
        dd7 = NULL;

        exitCode = 0;
    } while (false);

    if (clipper != NULL) clipper->Release();
    if (dst != NULL) dst->Release();
    if (src != NULL) src->Release();
    if (dd7 != NULL) dd7->Release();
    if (hChild != NULL) DestroyWindow(hChild);
    DestroyWindow(hWnd);
    UnregisterClassA(windowClassName, hInstance);
    return exitCode;
}

static int testClipperFuzz(HMODULE hModule)
{
    if (getenv("CI") != NULL)
    {
        fprintf(stderr, "SKIP ClipperFuzz (CI)\n");
        fflush(stderr);
        return 0;
    }

    DirectDrawCreateExProc createEx = reinterpret_cast<DirectDrawCreateExProc>(
        GetProcAddress(hModule, "DirectDrawCreateEx"));
    if (createEx == NULL) return 1;

    const char* const windowClassName = "DxEmuSmokeClipperFuzzWindow";
    HINSTANCE hInstance = GetModuleHandleA(NULL);
    WNDCLASSA windowClass = {};
    windowClass.lpfnWndProc = DefWindowProcA;
    windowClass.hInstance = hInstance;
    windowClass.lpszClassName = windowClassName;
    if (RegisterClassA(&windowClass) == 0) return 1;

    HWND hWnd = CreateWindowExA(0, windowClassName, "test", WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 64, 64, NULL, NULL, hInstance, NULL);
    if (hWnd == NULL) { UnregisterClassA(windowClassName, hInstance); return 1; }

    IDirectDraw7* dd7 = NULL;
    IDirectDrawSurface7* src = NULL;
    IDirectDrawSurface7* dst = NULL;
    IDirectDrawClipper* clipper = NULL;
    int exitCode = 1;

    do
    {
        HRESULT hResult = createEx(NULL, reinterpret_cast<LPVOID*>(&dd7), IID_IDirectDraw7, NULL);
        if (FAILED(hResult) || dd7 == NULL) break;
        dd7->SetCooperativeLevel(hWnd, DDSCL_NORMAL);

        src = smokeCreateSurface(dd7, 8, 8, 32);
        dst = smokeCreateSurface(dd7, 8, 8, 32);
        if (src == NULL || dst == NULL) break;
        if (FAILED(dd7->CreateClipper(0, &clipper, NULL)) || clipper == NULL) break;
        if (dst->SetClipper(clipper) != DD_OK) break;

        struct { RGNDATAHEADER h; RECT r[8]; } data;
        unsigned rng = 0x12345678u;
        auto next = [&rng]() { rng = rng * 1664525u + 1013904223u; return rng; };

        for (int iteration = 0; iteration < 64; iteration++)
        {
            memset(&data, 0, sizeof(data));
            data.h.dwSize = sizeof(RGNDATAHEADER);
            data.h.iType = RDH_RECTANGLES;
            DWORD count = next() % 9;
            data.h.nCount = count;
            data.h.nRgnSize = count * sizeof(RECT);
            data.h.rcBound.left = 0; data.h.rcBound.top = 0;
            data.h.rcBound.right = 8; data.h.rcBound.bottom = 8;
            for (DWORD i = 0; i < count; i++)
            {
                data.r[i].left = (LONG)(next() % 16) - 4;
                data.r[i].top = (LONG)(next() % 16) - 4;
                data.r[i].right = data.r[i].left + (LONG)(next() % 9);
                data.r[i].bottom = data.r[i].top + (LONG)(next() % 9);
            }
            clipper->SetClipList(reinterpret_cast<LPRGNDATA>(&data), 0);

            if (!smokeFillSurface(src, 32, 0x00112233)) break;
            if (!smokeFillSurface(dst, 32, 0x00445566)) break;
            dst->Blt(NULL, src, NULL, DDBLT_WAIT, NULL);

            DDBLTFX fillFx = {};
            fillFx.dwSize = sizeof(fillFx);
            fillFx.dwFillColor = 0x00AABBCC;
            if (!smokeFillSurface(dst, 32, 0x00445566)) break;
            dst->Blt(NULL, NULL, NULL, DDBLT_COLORFILL | DDBLT_WAIT, &fillFx);
        }

        if (dst->SetClipper(NULL) != DD_OK) break;
        if (clipper->Release() != 0) break;
        clipper = NULL;
        if (dst->Release() != 0) break;
        dst = NULL;
        if (src->Release() != 0) break;
        src = NULL;
        if (dd7->Release() != 0) break;
        dd7 = NULL;

        exitCode = 0;
    } while (false);

    if (clipper != NULL) clipper->Release();
    if (dst != NULL) dst->Release();
    if (src != NULL) src->Release();
    if (dd7 != NULL) dd7->Release();
    DestroyWindow(hWnd);
    UnregisterClassA(windowClassName, hInstance);
    return exitCode;
}

static int testClipListFallback(HMODULE hModule)
{
    if (getenv("CI") != NULL)
    {
        fprintf(stderr, "SKIP ClipListFallback (CI)\n");
        fflush(stderr);
        return 0;
    }

    DirectDrawCreateExProc createEx = reinterpret_cast<DirectDrawCreateExProc>(
        GetProcAddress(hModule, "DirectDrawCreateEx"));
    typedef void (WINAPI *SetClipListHookProc)(BOOL);
    SetClipListHookProc setFailGetClipList = reinterpret_cast<SetClipListHookProc>(
        GetProcAddress(hModule, "DDrawEmuTestSetFailGetClipList"));
    SetClipListHookProc setBadClipListCount = reinterpret_cast<SetClipListHookProc>(
        GetProcAddress(hModule, "DDrawEmuTestSetBadClipListCount"));
    if (createEx == NULL || setFailGetClipList == NULL || setBadClipListCount == NULL) return 1;

    const char* const windowClassName = "DxEmuSmokeClipListFallbackWindow";
    HINSTANCE hInstance = GetModuleHandleA(NULL);
    WNDCLASSA windowClass = {};
    windowClass.lpfnWndProc = DefWindowProcA;
    windowClass.hInstance = hInstance;
    windowClass.lpszClassName = windowClassName;
    if (RegisterClassA(&windowClass) == 0) return 1;

    HWND hWnd = CreateWindowExA(0, windowClassName, "test", WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 64, 64, NULL, NULL, hInstance, NULL);
    if (hWnd == NULL) { UnregisterClassA(windowClassName, hInstance); return 1; }

    IDirectDraw7* dd7 = NULL;
    IDirectDrawSurface7* src = NULL;
    IDirectDrawSurface7* dst = NULL;
    IDirectDrawClipper* clipper = NULL;
    int exitCode = 1;

    do
    {
        HRESULT hResult = createEx(NULL, reinterpret_cast<LPVOID*>(&dd7), IID_IDirectDraw7, NULL);
        if (FAILED(hResult) || dd7 == NULL) break;
        dd7->SetCooperativeLevel(hWnd, DDSCL_NORMAL);

        src = smokeCreateSurface(dd7, 8, 8, 32);
        dst = smokeCreateSurface(dd7, 8, 8, 32);
        if (src == NULL || dst == NULL) break;
        if (FAILED(dd7->CreateClipper(0, &clipper, NULL)) || clipper == NULL) break;
        if (dst->SetClipper(clipper) != DD_OK) break;

        // An explicit empty clip list (nCount == 0) must not change the surface.
        RGNDATAHEADER emptyList = {};
        emptyList.dwSize = sizeof(emptyList);
        emptyList.iType = RDH_RECTANGLES;
        emptyList.nCount = 0;
        if (clipper->SetClipList(reinterpret_cast<LPRGNDATA>(&emptyList), 0) != DD_OK) break;
        if (!smokeFillSurface(src, 32, 0x00112233)) break;
        if (!smokeFillSurface(dst, 32, 0x00445566)) break;
        if (dst->Blt(NULL, src, NULL, DDBLT_WAIT, NULL) != DD_OK) break;
        if (!smokeExpectPixel(dst, 32, 0, 0, 0x00445566, "EmptyClipList blit first")) break;
        if (!smokeExpectPixel(dst, 32, 7, 7, 0x00445566, "EmptyClipList blit last")) break;
        if (!smokeExpectPixel(dst, 32, 3, 3, 0x00445566, "EmptyClipList blit middle")) break;
        if (smokeColorFill(dst, NULL, 0x00AABBCC) != DD_OK) break;
        if (!smokeExpectPixel(dst, 32, 0, 0, 0x00445566, "EmptyClipList fill first")) break;
        if (!smokeExpectPixel(dst, 32, 7, 7, 0x00445566, "EmptyClipList fill last")) break;
        if (!smokeExpectPixel(dst, 32, 3, 3, 0x00445566, "EmptyClipList fill middle")) break;

        // Size 0, a GetClipList error, and an oversized nCount all use the
        // destination fallback.
        RECT destRect = { 1, 1, 4, 4 };
        RECT fillRect = { 2, 2, 5, 5 };
        bool fallbackOk = true;
        for (int mode = 0; mode < 3 && fallbackOk; mode++)
        {
            const char* const name = (mode == 0) ? "NoClipList"
                : (mode == 1) ? "FailGetClipList" : "BadClipListCount";
            if (mode == 0)
            {
                if (clipper->SetClipList(NULL, 0) != DD_OK) { fallbackOk = false; break; }
            }
            else if (mode == 1) setFailGetClipList(TRUE);
            else
            {
                setFailGetClipList(FALSE);
                setBadClipListCount(TRUE);
            }

            auto expect = [&](DWORD x, DWORD y, DWORD expected, const char* what)
            {
                char label[64];
                snprintf(label, sizeof(label), "%s %s", name, what);
                return smokeExpectPixel(dst, 32, x, y, expected, label) != 0;
            };

            if (!smokeFillSurface(src, 32, 0x00112233)) { fallbackOk = false; break; }
            if (!smokeFillSurface(dst, 32, 0x00445566)) { fallbackOk = false; break; }
            if (dst->Blt(&destRect, src, NULL, DDBLT_WAIT, NULL) != DD_OK) { fallbackOk = false; break; }
            if (!expect(1, 1, 0x00112233, "blit inside") ||
                !expect(0, 0, 0x00445566, "blit outside first") ||
                !expect(7, 7, 0x00445566, "blit outside last")) { fallbackOk = false; break; }
            if (!smokeFillSurface(dst, 32, 0x00445566)) { fallbackOk = false; break; }
            if (smokeColorFill(dst, &fillRect, 0x00AABBCC) != DD_OK) { fallbackOk = false; break; }
            if (!expect(2, 2, 0x00AABBCC, "fill inside") ||
                !expect(0, 0, 0x00445566, "fill outside first") ||
                !expect(7, 7, 0x00445566, "fill outside last")) { fallbackOk = false; break; }
        }
        if (!fallbackOk) break;

        if (dst->SetClipper(NULL) != DD_OK) break;
        if (clipper->Release() != 0) break;
        clipper = NULL;
        if (dst->Release() != 0) break;
        dst = NULL;
        if (src->Release() != 0) break;
        src = NULL;
        if (dd7->Release() != 0) break;
        dd7 = NULL;

        exitCode = 0;
    } while (false);

    setFailGetClipList(FALSE);
    setBadClipListCount(FALSE);
    if (clipper != NULL) clipper->Release();
    if (dst != NULL) dst->Release();
    if (src != NULL) src->Release();
    if (dd7 != NULL) dd7->Release();
    DestroyWindow(hWnd);
    UnregisterClassA(windowClassName, hInstance);
    return exitCode;
}

typedef void (WINAPI *SetFailDIBSectionProc)(BOOL);
typedef void (WINAPI *DetachSurfacePixelsProc)(LPDIRECTDRAWSURFACE7);

static int testDIBSectionFailure(HMODULE hModule)
{
    if (getenv("CI") != NULL)
    {
        fprintf(stderr, "SKIP DIBSectionFailure (CI)\n");
        fflush(stderr);
        return 0;
    }

    DirectDrawCreateExProc createEx = reinterpret_cast<DirectDrawCreateExProc>(
        GetProcAddress(hModule, "DirectDrawCreateEx"));
    SetFailDIBSectionProc setFail = reinterpret_cast<SetFailDIBSectionProc>(
        GetProcAddress(hModule, "DDrawEmuTestSetFailDIBSection"));
    DetachSurfacePixelsProc detachPixels = reinterpret_cast<DetachSurfacePixelsProc>(
        GetProcAddress(hModule, "DDrawEmuTestDetachSurfacePixels"));
    if (createEx == NULL || setFail == NULL || detachPixels == NULL) return 1;

    const char* const windowClassName = "DxEmuSmokeDIBSectionFailureWindow";
    HINSTANCE hInstance = GetModuleHandleA(NULL);
    WNDCLASSA windowClass = {};
    windowClass.lpfnWndProc = DefWindowProcA;
    windowClass.hInstance = hInstance;
    windowClass.lpszClassName = windowClassName;
    if (RegisterClassA(&windowClass) == 0) return 1;

    HWND hWnd = CreateWindowExA(0, windowClassName, "test", WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 64, 64, NULL, NULL, hInstance, NULL);
    if (hWnd == NULL) { UnregisterClassA(windowClassName, hInstance); return 1; }

    IDirectDraw7* dd7 = NULL;
    IDirectDrawSurface7* surface = NULL;
    int exitCode = 1;

    do
    {
        HRESULT hResult = createEx(NULL, reinterpret_cast<LPVOID*>(&dd7), IID_IDirectDraw7, NULL);
        if (FAILED(hResult) || dd7 == NULL) break;
        dd7->SetCooperativeLevel(hWnd, DDSCL_NORMAL);

        DDSURFACEDESC2 desc = {};
        desc.dwSize = sizeof(desc);
        desc.dwFlags = DDSD_CAPS | DDSD_WIDTH | DDSD_HEIGHT | DDSD_PIXELFORMAT;
        desc.dwWidth = 16;
        desc.dwHeight = 16;
        desc.ddsCaps.dwCaps = DDSCAPS_OFFSCREENPLAIN;
        desc.ddpfPixelFormat.dwSize = sizeof(desc.ddpfPixelFormat);
        desc.ddpfPixelFormat.dwFlags = DDPF_RGB;
        desc.ddpfPixelFormat.dwRGBBitCount = 32;

        setFail(TRUE);
        hResult = dd7->CreateSurface(&desc, &surface, NULL);
        setFail(FALSE);
        if (hResult != DDERR_OUTOFMEMORY) break;
        if (surface != NULL) break;

        if (FAILED(dd7->CreateSurface(&desc, &surface, NULL)) || surface == NULL) break;

        DDSURFACEDESC2 locked = {};
        locked.dwSize = sizeof(locked);
        if (surface->Lock(NULL, &locked, DDLOCK_WAIT, NULL) != DD_OK) break;
        if (locked.lpSurface == NULL) break;
        if (surface->Unlock(NULL) != DD_OK) break;

        HDC hdc = NULL;
        if (surface->GetDC(&hdc) != DD_OK) break;
        if (hdc == NULL) break;
        if (surface->ReleaseDC(hdc) != DD_OK) break;

        detachPixels(surface);

        locked = {};
        locked.dwSize = sizeof(locked);
        if (surface->Lock(NULL, &locked, DDLOCK_WAIT, NULL) != DDERR_OUTOFMEMORY) break;
        if (locked.lpSurface != NULL) break;

        hdc = reinterpret_cast<HDC>(static_cast<INT_PTR>(1));
        if (surface->GetDC(&hdc) != DDERR_OUTOFMEMORY) break;
        if (hdc != NULL) break;

        if (surface->Release() != 0) break;
        surface = NULL;
        if (dd7->Release() != 0) break;
        dd7 = NULL;

        exitCode = 0;
    } while (false);

    setFail(FALSE);
    if (surface != NULL) surface->Release();
    if (dd7 != NULL) dd7->Release();
    DestroyWindow(hWnd);
    UnregisterClassA(windowClassName, hInstance);
    return exitCode;
}

static int testCreateSurfaceInvalidParams(HMODULE hModule)
{
    if (getenv("CI") != NULL)
    {
        fprintf(stderr, "SKIP CreateSurfaceInvalidParams (CI)\n");
        fflush(stderr);
        return 0;
    }

    DirectDrawCreateExProc createEx = reinterpret_cast<DirectDrawCreateExProc>(
        GetProcAddress(hModule, "DirectDrawCreateEx"));
    if (createEx == NULL) return 1;

    const char* const windowClassName = "DxEmuSmokeCreateSurfaceInvalidParamsWindow";
    HINSTANCE hInstance = GetModuleHandleA(NULL);
    WNDCLASSA windowClass = {};
    windowClass.lpfnWndProc = DefWindowProcA;
    windowClass.hInstance = hInstance;
    windowClass.lpszClassName = windowClassName;
    if (RegisterClassA(&windowClass) == 0) return 1;

    HWND hWnd = CreateWindowExA(0, windowClassName, "test", WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 64, 64, NULL, NULL, hInstance, NULL);
    if (hWnd == NULL) { UnregisterClassA(windowClassName, hInstance); return 1; }

    IDirectDraw7* dd7 = NULL;
    int exitCode = 1;

    do
    {
        HRESULT hResult = createEx(NULL, reinterpret_cast<LPVOID*>(&dd7), IID_IDirectDraw7, NULL);
        if (FAILED(hResult) || dd7 == NULL) break;
        dd7->SetCooperativeLevel(hWnd, DDSCL_NORMAL);

        DDSURFACEDESC2 desc = {};
        desc.dwSize = sizeof(desc);
        desc.dwFlags = DDSD_CAPS | DDSD_WIDTH | DDSD_HEIGHT | DDSD_PIXELFORMAT;
        desc.dwWidth = 8;
        desc.dwHeight = 8;
        desc.ddsCaps.dwCaps = DDSCAPS_OFFSCREENPLAIN;
        desc.ddpfPixelFormat.dwSize = sizeof(desc.ddpfPixelFormat);
        desc.ddpfPixelFormat.dwFlags = DDPF_RGB;
        desc.ddpfPixelFormat.dwRGBBitCount = 32;

        IDirectDrawSurface7* surface = NULL;
        if (dd7->CreateSurface(NULL, &surface, NULL) != DDERR_INVALIDPARAMS) break;
        if (surface != NULL) break;
        if (dd7->CreateSurface(&desc, NULL, NULL) != DDERR_INVALIDPARAMS) break;

        desc.dwSize = 0;
        if (dd7->CreateSurface(&desc, &surface, NULL) != DDERR_INVALIDPARAMS) break;
        if (surface != NULL) break;
        desc.dwSize = sizeof(desc) - 4;
        if (dd7->CreateSurface(&desc, &surface, NULL) != DDERR_INVALIDPARAMS) break;
        if (surface != NULL) break;
        desc.dwSize = sizeof(desc);

        desc.dwWidth = 0;
        if (dd7->CreateSurface(&desc, &surface, NULL) != DDERR_INVALIDPARAMS) break;
        if (surface != NULL) break;
        desc.dwWidth = 8;
        desc.dwHeight = 0;
        if (dd7->CreateSurface(&desc, &surface, NULL) != DDERR_INVALIDPARAMS) break;
        if (surface != NULL) break;
        desc.dwHeight = 8;

        desc.ddpfPixelFormat.dwRGBBitCount = 12;
        if (dd7->CreateSurface(&desc, &surface, NULL) != DDERR_INVALIDPIXELFORMAT) break;
        if (surface != NULL) break;
        desc.ddpfPixelFormat.dwRGBBitCount = 0;
        if (dd7->CreateSurface(&desc, &surface, NULL) != DDERR_INVALIDPIXELFORMAT) break;
        if (surface != NULL) break;
        desc.ddpfPixelFormat.dwRGBBitCount = 32;

        if (dd7->CreateSurface(&desc, &surface, NULL) != DD_OK) break;
        if (surface == NULL) break;
        if (surface->Release() != 0) break;
        surface = NULL;

        if (dd7->Release() != 0) break;
        dd7 = NULL;

        exitCode = 0;
    } while (false);

    if (dd7 != NULL) dd7->Release();
    DestroyWindow(hWnd);
    UnregisterClassA(windowClassName, hInstance);
    return exitCode;
}

static const UINT g_inputTestMessages[] = {
    WM_MOUSEMOVE, WM_LBUTTONDOWN, WM_LBUTTONUP, WM_RBUTTONDOWN, WM_RBUTTONUP,
    WM_MBUTTONDOWN, WM_MBUTTONUP, WM_MOUSEWHEEL, WM_XBUTTONDOWN, WM_XBUTTONUP,
    WM_KEYDOWN, WM_KEYUP, WM_CHAR, WM_SYSKEYDOWN, WM_SYSKEYUP, WM_SYSCHAR,
    WM_SETFOCUS, WM_KILLFOCUS, WM_ACTIVATE, WM_SETCURSOR, WM_INPUT
};
static const int g_inputTestMessageCount =
    static_cast<int>(sizeof(g_inputTestMessages) / sizeof(g_inputTestMessages[0]));
static int g_inputTestCounts[g_inputTestMessageCount];

static int inputTestMessageIndex(UINT uMsg)
{
    for (int i = 0; i < g_inputTestMessageCount; i++)
    {
        if (g_inputTestMessages[i] == uMsg) return i;
    }
    return -1;
}

static LRESULT CALLBACK inputTestWndProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
    const int index = inputTestMessageIndex(uMsg);
    if (index >= 0) g_inputTestCounts[index]++;
    return DefWindowProcA(hWnd, uMsg, wParam, lParam);
}

struct FindOverlayContext
{
    HWND owner;
    HWND overlay;
};

static BOOL CALLBACK findOverlayWindowProc(HWND hWnd, LPARAM lParam)
{
    FindOverlayContext* ctx = reinterpret_cast<FindOverlayContext*>(lParam);
    char className[64] = {};
    if (GetClassNameA(hWnd, className, sizeof(className)) == 0) return TRUE;
    if (strcmp(className, "DxEmuRenderOverlay") != 0) return TRUE;
    if (GetWindow(hWnd, GW_OWNER) != ctx->owner) return TRUE;
    ctx->overlay = hWnd;
    return FALSE;
}

static int createInputTestWindow(DirectDrawCreateExProc createEx,
    const char* className, HCURSOR classCursor, HWND* outWnd,
    IDirectDraw7** outDD7, IDirectDrawSurface7** outSurface)
{
    HINSTANCE hInstance = GetModuleHandleA(NULL);
    WNDCLASSA windowClass = {};
    windowClass.lpfnWndProc = inputTestWndProc;
    windowClass.hInstance = hInstance;
    windowClass.lpszClassName = className;
    windowClass.hCursor = classCursor;
    if (RegisterClassA(&windowClass) == 0) return 1;

    HWND hWnd = CreateWindowExA(0, className, "input", WS_OVERLAPPEDWINDOW,
        20, 20, 240, 160, NULL, NULL, hInstance, NULL);
    if (hWnd == NULL)
    {
        UnregisterClassA(className, hInstance);
        return 1;
    }
    ShowWindow(hWnd, SW_SHOWNOACTIVATE);
    UpdateWindow(hWnd);

    HRESULT hResult = createEx(NULL, reinterpret_cast<LPVOID*>(outDD7), IID_IDirectDraw7, NULL);
    if (FAILED(hResult) || *outDD7 == NULL)
    {
        DestroyWindow(hWnd);
        UnregisterClassA(className, hInstance);
        return 1;
    }
    (*outDD7)->SetCooperativeLevel(hWnd, DDSCL_NORMAL);

    DDSURFACEDESC2 desc = {};
    desc.dwSize = sizeof(desc);
    desc.dwFlags = DDSD_CAPS | DDSD_WIDTH | DDSD_HEIGHT;
    desc.dwWidth = 16;
    desc.dwHeight = 16;
    desc.ddsCaps.dwCaps = DDSCAPS_OFFSCREENPLAIN;
    if (FAILED((*outDD7)->CreateSurface(&desc, outSurface, NULL)) || *outSurface == NULL)
    {
        (*outDD7)->Release();
        *outDD7 = NULL;
        DestroyWindow(hWnd);
        UnregisterClassA(className, hInstance);
        return 1;
    }

    *outWnd = hWnd;
    return 0;
}

static void destroyInputTestWindow(const char* className, HWND hWnd,
    IDirectDrawSurface7* surface, IDirectDraw7* dd7)
{
    if (surface != NULL) surface->Release();
    if (dd7 != NULL) dd7->Release();
    if (hWnd != NULL) DestroyWindow(hWnd);
    UnregisterClassA(className, GetModuleHandleA(NULL));
}

static int testInputForwardingAndCursor(HMODULE hModule)
{
    if (getenv("CI") != NULL)
    {
        fprintf(stderr, "SKIP InputForwardingAndCursor (CI)\n");
        fflush(stderr);
        return 0;
    }

    DirectDrawCreateExProc createEx = reinterpret_cast<DirectDrawCreateExProc>(
        GetProcAddress(hModule, "DirectDrawCreateEx"));
    if (createEx == NULL) return 1;

    int exitCode = 1;

    // Phase 1: default cursor, overlay click-through and message forwarding.
    {
        const char* const windowClassName = "DxEmuSmokeInputWindow";
        HWND hWnd = NULL;
        IDirectDraw7* dd7 = NULL;
        IDirectDrawSurface7* surface = NULL;
        if (createInputTestWindow(createEx, windowClassName, NULL,
            &hWnd, &dd7, &surface) != 0)
            return 1;

        do
        {
            FindOverlayContext ctx = { hWnd, NULL };
            EnumWindows(findOverlayWindowProc, reinterpret_cast<LPARAM>(&ctx));
            if (ctx.overlay == NULL)
            {
                fprintf(stderr, "FAIL input: render overlay window not found\n");
                break;
            }

            const LONG_PTR exStyle = GetWindowLongPtrA(ctx.overlay, GWL_EXSTYLE);
            const LONG_PTR requiredExStyle = WS_EX_TRANSPARENT | WS_EX_NOACTIVATE | WS_EX_LAYERED;
            if ((exStyle & requiredExStyle) != requiredExStyle)
            {
                fprintf(stderr, "FAIL input: overlay exstyle 0x%08lX\n",
                    static_cast<unsigned long>(exStyle));
                break;
            }
            if (GetWindow(ctx.overlay, GW_OWNER) != hWnd)
            {
                fprintf(stderr, "FAIL input: overlay owner\n");
                break;
            }

            RECT clientRect = {};
            GetClientRect(hWnd, &clientRect);
            POINT origin = { 0, 0 };
            ClientToScreen(hWnd, &origin);
            RECT overlayRect = {};
            GetWindowRect(ctx.overlay, &overlayRect);
            if ((overlayRect.left != origin.x) || (overlayRect.top != origin.y) ||
                (overlayRect.right - overlayRect.left != clientRect.right - clientRect.left) ||
                (overlayRect.bottom - overlayRect.top != clientRect.bottom - clientRect.top))
            {
                fprintf(stderr, "FAIL input: overlay geometry\n");
                break;
            }

            // Click-through: the overlay has WS_EX_TRANSPARENT, so a point over
            // it must hit the game window, not the overlay. Raise the game
            // window first so a window from an earlier test cannot cover it.
            SetWindowPos(hWnd, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
            POINT center = { (overlayRect.left + overlayRect.right) / 2,
                (overlayRect.top + overlayRect.bottom) / 2 };
            HWND hitWnd = NULL;
            for (int attempt = 0; attempt < 20; attempt++)
            {
                hitWnd = WindowFromPoint(center);
                if (hitWnd == hWnd) break;
                Sleep(25);
            }
            // Another top-level window may cover the test window on a busy
            // desktop. Only an overlay hit is a failure; a third-party hit
            // means the point cannot be checked here.
            if (hitWnd == ctx.overlay)
            {
                fprintf(stderr, "FAIL input: overlay intercepts mouse hit testing\n");
                break;
            }

            // The test window class has no cursor. The emulator must give it
            // the module arrow cursor, and WM_SETCURSOR must reach the game.
            HCURSOR classCursor = reinterpret_cast<HCURSOR>(GetClassLongPtrA(hWnd, GCL_HCURSOR));
            if (classCursor == NULL)
            {
                fprintf(stderr, "FAIL input: default cursor not set\n");
                break;
            }

            bool forwardOk = true;
            for (int i = 0; i < g_inputTestMessageCount && forwardOk; i++)
            {
                const UINT uMsg = g_inputTestMessages[i];
                WPARAM wParam = 0;
                LPARAM lParam = 0;
                switch (uMsg)
                {
                case WM_MOUSEMOVE:
                case WM_LBUTTONDOWN:
                case WM_LBUTTONUP:
                case WM_RBUTTONDOWN:
                case WM_RBUTTONUP:
                case WM_MBUTTONDOWN:
                case WM_MBUTTONUP:
                case WM_XBUTTONDOWN:
                case WM_XBUTTONUP:
                    lParam = MAKELPARAM(10, 20);
                    break;
                case WM_MOUSEWHEEL:
                    lParam = MAKELPARAM(0, 120);
                    break;
                case WM_KEYDOWN:
                case WM_KEYUP:
                case WM_CHAR:
                case WM_SYSKEYDOWN:
                case WM_SYSKEYUP:
                case WM_SYSCHAR:
                    lParam = 0x001E0001;
                    break;
                case WM_SETCURSOR:
                    wParam = reinterpret_cast<WPARAM>(hWnd);
                    lParam = MAKELPARAM(HTCLIENT, WM_MOUSEMOVE);
                    break;
                default:
                    break;
                }

                const int before = g_inputTestCounts[i];
                SendMessageA(hWnd, uMsg, wParam, lParam);
                if (g_inputTestCounts[i] != before + 1)
                {
                    fprintf(stderr, "FAIL input: message 0x%04X not forwarded\n", uMsg);
                    forwardOk = false;
                }
                if ((uMsg == WM_SETCURSOR) && (GetCursor() != classCursor))
                {
                    fprintf(stderr, "FAIL input: WM_SETCURSOR did not set the class cursor\n");
                    forwardOk = false;
                }
            }
            if (!forwardOk) break;

            exitCode = 0;
        } while (false);

        destroyInputTestWindow(windowClassName, hWnd, surface, dd7);
        if (exitCode != 0) return exitCode;
    }

    // Phase 2: a cursor set by the game's window class must stay unchanged.
    {
        const char* const windowClassName = "DxEmuSmokeInputCursorWindow";
        HCURSOR gameCursor = LoadCursorA(NULL, IDC_ARROW);
        HWND hWnd = NULL;
        IDirectDraw7* dd7 = NULL;
        IDirectDrawSurface7* surface = NULL;
        if (createInputTestWindow(createEx, windowClassName, gameCursor,
            &hWnd, &dd7, &surface) != 0)
            return 1;

        HCURSOR classCursor = reinterpret_cast<HCURSOR>(GetClassLongPtrA(hWnd, GCL_HCURSOR));
        if (classCursor != gameCursor)
            fprintf(stderr, "FAIL input: game window cursor was replaced\n");
        else exitCode = 0;

        destroyInputTestWindow(windowClassName, hWnd, surface, dd7);
    }

    return exitCode;
}

#ifdef DDRAW_PROXY
static int testProxyBltBatch(HMODULE hModule)
{
    DirectDrawCreateExProc createEx = reinterpret_cast<DirectDrawCreateExProc>(
        GetProcAddress(hModule, "DirectDrawCreateEx"));
    if (createEx == NULL) return 1;

    HWND hWnd = GetDesktopWindow();
    if (hWnd == NULL) return 1;

    IDirectDraw7* dd7 = NULL;
    IDirectDrawSurface7* src = NULL;
    IDirectDrawSurface7* dst = NULL;
    int exitCode = 1;

    do
    {
        HRESULT hResult = createEx(NULL, reinterpret_cast<LPVOID*>(&dd7), IID_IDirectDraw7, NULL);
        if (FAILED(hResult) || dd7 == NULL) break;
        dd7->SetCooperativeLevel(hWnd, DDSCL_NORMAL);

        DDSURFACEDESC2 desc = {};
        desc.dwSize = sizeof(desc);
        desc.dwFlags = DDSD_CAPS | DDSD_WIDTH | DDSD_HEIGHT;
        desc.dwWidth = 8; desc.dwHeight = 8;
        desc.ddsCaps.dwCaps = DDSCAPS_OFFSCREENPLAIN;
        HRESULT cr = dd7->CreateSurface(&desc, &src, NULL);
        if (FAILED(cr) || src == NULL) break;
        cr = dd7->CreateSurface(&desc, &dst, NULL);
        if (FAILED(cr) || dst == NULL) break;

        RECT srcRect = { 0, 0, 8, 8 };
        RECT dstRect = { 0, 0, 8, 8 };

        DDBLTFX fx = {};
        fx.dwSize = sizeof(fx);
        DDBLTFX originalFx = fx;

        if (dst->Blt(&dstRect, src, &srcRect, DDBLT_WAIT, &fx) == DDERR_INVALIDPARAMS)
            break;
        if (memcmp(&fx, &originalFx, sizeof(fx)) != 0)
            break;

        DDBLTBATCH batch = {};
        batch.lprDest = &dstRect;
        batch.lpDDSSrc = reinterpret_cast<LPDIRECTDRAWSURFACE>(src);
        batch.lprSrc = &srcRect;
        batch.dwFlags = DDBLT_WAIT;
        batch.lpDDBltFx = &fx;

        LPDIRECTDRAWSURFACE7 srcBefore = reinterpret_cast<LPDIRECTDRAWSURFACE7>(batch.lpDDSSrc);
        LPDDBLTFX fxBef = batch.lpDDBltFx;

        dst->BltBatch(&batch, 1, 0);

        if (reinterpret_cast<LPDIRECTDRAWSURFACE7>(batch.lpDDSSrc) != srcBefore)
            break;
        if (batch.lpDDBltFx != fxBef)
            break;

        if (dst->Release() != 0) break;
        dst = NULL;
        if (src->Release() != 0) break;
        src = NULL;
        if (dd7->Release() != 0) break;
        dd7 = NULL;

        exitCode = 0;
    } while (false);

    if (dst != NULL) dst->Release();
    if (src != NULL) src->Release();
    if (dd7 != NULL) dd7->Release();
    return exitCode;
}
#endif

static int testPalettizedPrimaryPaletteChange(HMODULE hModule)
{
    DirectDrawCreateExProc createEx = reinterpret_cast<DirectDrawCreateExProc>(
        GetProcAddress(hModule, "DirectDrawCreateEx"));
    if (createEx == NULL) return 1;

    const char* const windowClassName = "DxEmuSmokePaletteChangeWindow";
    HINSTANCE hInstance = GetModuleHandleA(NULL);
    WNDCLASSA windowClass = {};
    windowClass.lpfnWndProc = DefWindowProcA;
    windowClass.hInstance = hInstance;
    windowClass.lpszClassName = windowClassName;
    if (RegisterClassA(&windowClass) == 0) return 1;

    HWND hWnd = CreateWindowExA(0, windowClassName, "test", WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 64, 64, NULL, NULL, hInstance, NULL);
    if (hWnd == NULL) { UnregisterClassA(windowClassName, hInstance); return 1; }

    IDirectDraw7* dd7 = NULL;
    IDirectDrawSurface7* primary = NULL;
    IDirectDrawSurface7* src = NULL;
    IDirectDrawSurface7* dst = NULL;
    IDirectDrawPalette* palette = NULL;
    int exitCode = 1;

    do
    {
        HRESULT hResult = createEx(NULL, reinterpret_cast<LPVOID*>(&dd7), IID_IDirectDraw7, NULL);
        if (FAILED(hResult) || dd7 == NULL) break;
        dd7->SetCooperativeLevel(hWnd, DDSCL_NORMAL);

        PALETTEENTRY entries[256];
        memset(entries, 0, sizeof(entries));
        entries[1].peRed = 255;
        if (FAILED(dd7->CreatePalette(DDPCAPS_8BIT | DDPCAPS_INITIALIZE | DDPCAPS_ALLOW256,
            entries, &palette, NULL)) || palette == NULL) break;

        DDSURFACEDESC2 desc = {};
        desc.dwSize = sizeof(desc);
        desc.dwFlags = DDSD_CAPS | DDSD_WIDTH | DDSD_HEIGHT | DDSD_PIXELFORMAT;
        desc.dwWidth = 8;
        desc.dwHeight = 8;
        desc.ddsCaps.dwCaps = DDSCAPS_PRIMARYSURFACE;
        desc.ddpfPixelFormat.dwSize = sizeof(desc.ddpfPixelFormat);
        desc.ddpfPixelFormat.dwFlags = DDPF_RGB | DDPF_PALETTEINDEXED8;
        desc.ddpfPixelFormat.dwRGBBitCount = 8;
        if (FAILED(dd7->CreateSurface(&desc, &primary, NULL)) || primary == NULL) break;
        if (FAILED(primary->SetPalette(palette))) break;

        src = smokeCreateSurface(dd7, 8, 8, 8);
        if (src == NULL) break;
        if (FAILED(src->SetPalette(palette))) break;

        dst = smokeCreateSurface(dd7, 8, 8, 32);
        if (dst == NULL) break;

        if (!smokeFillSurface(src, 8, 1)) break;
        if (!smokeFillSurface(dst, 32, 0)) break;
        if (dst->Blt(NULL, src, NULL, DDBLT_WAIT, NULL) != DD_OK) break;
        if (!smokeExpectPixel(dst, 32, 0, 0, 0x00FF0000, "PaletteChange red before")) break;

        PALETTEENTRY changed = {};
        changed.peGreen = 255;
        if (palette->SetEntries(0, 1, 1, &changed) != DD_OK) break;
        if (!smokeFillSurface(dst, 32, 0)) break;
        if (dst->Blt(NULL, src, NULL, DDBLT_WAIT, NULL) != DD_OK) break;
        if (!smokeExpectPixel(dst, 32, 0, 0, 0x0000FF00, "PaletteChange green after")) break;

        if (primary->Blt(NULL, src, NULL, DDBLT_WAIT, NULL) == DD_OK)
        {
            DDrawEmuTestGetWindowPixelProc getWindowPixel = (DDrawEmuTestGetWindowPixelProc)GetProcAddress(hModule, "DDrawEmuTestGetWindowPixel");
            if (getWindowPixel != NULL)
            {
                DWORD screenPixel = getWindowPixel(hWnd);
                fprintf(stderr, "PaletteChange screen pixel=%08X", (unsigned)screenPixel);
                fputc(10, stderr); fflush(stderr);
            }
        }

        if (dst->Release() != 0) break;
        dst = NULL;
        if (src->Release() != 0) break;
        src = NULL;
        if (primary->Release() != 0) break;
        primary = NULL;
        if (palette->Release() != 0) break;
        palette = NULL;
        if (dd7->Release() != 0) break;
        dd7 = NULL;

        exitCode = 0;
    } while (false);

    if (dst != NULL) dst->Release();
    if (src != NULL) src->Release();
    if (primary != NULL) primary->Release();
    if (palette != NULL) palette->Release();
    if (dd7 != NULL) dd7->Release();
    DestroyWindow(hWnd);
    UnregisterClassA(windowClassName, hInstance);
    return exitCode;
}

int main(int argc, char** argv)
{
    if ((argc >= 2) && (strcmp(argv[1], "--window-cover-helper") == 0))
    {
        return runWindowCoverHelper(argc, argv);
    }

    if (argc < 2)
    {
        return 1;
    }

    char dllPath[MAX_PATH];
    if (!dxemuTestGetFullPath(argv[1], dllPath, sizeof(dllPath)))
    {
        return 1;
    }

    if (!dxemuTestUseTempDirectory("dxemu_smoke_test"))
    {
        return 1;
    }

    HMODULE hModule = LoadLibraryA(dllPath);
    if (hModule == NULL)
    {
        return 1;
    }

    for (size_t i = 0; i < (sizeof(s_requiredExports)/sizeof(s_requiredExports[0])); i++)
    {
        if (GetProcAddress(hModule, s_requiredExports[i]) == NULL)
        {
            return 1;
        }
    }

#ifdef DDRAW_PROXY
    fprintf(stderr, "ProxyBltBatch\n"); fflush(stderr);
    if (testProxyBltBatch(hModule) != 0) { fprintf(stderr, "FAIL ProxyBltBatch\n"); return 1; }
    fprintf(stderr, "PASS: smoke tests passed\n");
    FreeLibrary(hModule);
    return 0;
#endif
    fprintf(stderr, "PaletteSurfaceAttachment\n"); fflush(stderr);
    if (testPaletteSurfaceAttachment(hModule) != 0) { fprintf(stderr, "FAIL PaletteSurfaceAttachment\n"); return 1; }
    fprintf(stderr, "ClipperSurfaceAttachment\n"); fflush(stderr);
    if (testClipperSurfaceAttachment(hModule) != 0) { fprintf(stderr, "FAIL ClipperSurfaceAttachment\n"); return 1; }
    fprintf(stderr, "SurfacePaletteAndClipperAttachment\n"); fflush(stderr);
    if (testSurfacePaletteAndClipperAttachment(hModule) != 0) { fprintf(stderr, "FAIL SurfacePaletteAndClipperAttachment\n"); return 1; }
    fprintf(stderr, "SharedPaletteSurfaces\n"); fflush(stderr);
    if (testSharedPaletteSurfaces(hModule) != 0) { fprintf(stderr, "FAIL SharedPaletteSurfaces\n"); return 1; }
    fprintf(stderr, "SharedPaletteAndClipperSurfaces\n"); fflush(stderr);
    if (testSharedPaletteAndClipperSurfaces(hModule) != 0) { fprintf(stderr, "FAIL SharedPaletteAndClipperSurfaces\n"); return 1; }
    fprintf(stderr, "SharedClipperSurfaces\n"); fflush(stderr);
    if (testSharedClipperSurfaces(hModule) != 0) { fprintf(stderr, "FAIL SharedClipperSurfaces\n"); return 1; }
    fprintf(stderr, "ConcurrentSetPalette\n"); fflush(stderr);
    if (testConcurrentSetPalette(hModule) != 0) { fprintf(stderr, "FAIL ConcurrentSetPalette\n"); return 1; }
    fprintf(stderr, "ConcurrentSetClipper\n"); fflush(stderr);
    if (testConcurrentSetClipper(hModule) != 0) { fprintf(stderr, "FAIL ConcurrentSetClipper\n"); return 1; }
    fprintf(stderr, "ConcurrentSetPaletteAndRelease\n"); fflush(stderr);
    if (testConcurrentSetPaletteAndRelease(hModule) != 0) { fprintf(stderr, "FAIL ConcurrentSetPaletteAndRelease\n"); return 1; }
    fprintf(stderr, "ConcurrentSetClipperAndRelease\n"); fflush(stderr);
    if (testConcurrentSetClipperAndRelease(hModule) != 0) { fprintf(stderr, "FAIL ConcurrentSetClipperAndRelease\n"); return 1; }
    fprintf(stderr, "ExportOrdinals\n"); fflush(stderr);
    if (testExportOrdinals(hModule) != 0) { fprintf(stderr, "FAIL ExportOrdinals\n"); return 1; }
    fprintf(stderr, "DirectDrawEnumerate\n"); fflush(stderr);
    if (testDirectDrawEnumerate(hModule) != 0) { fprintf(stderr, "FAIL DirectDrawEnumerate\n"); return 1; }
    fprintf(stderr, "WindowReuseAcrossDirectDrawInstances\n"); fflush(stderr);
    if (testWindowReuseAcrossDirectDrawInstances(hModule) != 0) { fprintf(stderr, "FAIL WindowReuseAcrossDirectDrawInstances\n"); return 1; }
    fprintf(stderr, "WindowDestroyedBeforeDirectDrawRelease\n"); fflush(stderr);
    if (testWindowDestroyedBeforeDirectDrawRelease(hModule) != 0) { fprintf(stderr, "FAIL WindowDestroyedBeforeDirectDrawRelease\n"); return 1; }
    fprintf(stderr, "DirectDrawReleaseBeforeSurface\n"); fflush(stderr);
    if (testDirectDrawReleaseBeforeSurface(hModule) != 0) { fprintf(stderr, "FAIL DirectDrawReleaseBeforeSurface\n"); return 1; }
    fprintf(stderr, "SurfaceInitializeExisting\n"); fflush(stderr);
    if (testSurfaceInitializeExisting(hModule) != 0) { fprintf(stderr, "FAIL SurfaceInitializeExisting\n"); return 1; }
    fprintf(stderr, "SurfaceWrapperLifecycle\n"); fflush(stderr);
    if (testSurfaceWrapperLifecycle(hModule) != 0) { fprintf(stderr, "FAIL SurfaceWrapperLifecycle\n"); return 1; }
    fprintf(stderr, "PrimarySurfaceBackbuffers\n"); fflush(stderr);
    if (testPrimarySurfaceBackbuffers(hModule) != 0) { fprintf(stderr, "FAIL PrimarySurfaceBackbuffers\n"); return 1; }
    fprintf(stderr, "OldDirectDrawLifecycle\n"); fflush(stderr);
    if (testOldDirectDrawLifecycle(hModule) != 0) { fprintf(stderr, "FAIL OldDirectDrawLifecycle\n"); return 1; }
    fprintf(stderr, "PaletteClipperControlLifecycle\n"); fflush(stderr);
    if (testPaletteClipperControlLifecycle(hModule) != 0) { fprintf(stderr, "FAIL PaletteClipperControlLifecycle\n"); return 1; }
    fprintf(stderr, "SurfaceLockUnlock\n"); fflush(stderr);
    if (testSurfaceLockUnlock(hModule) != 0) { fprintf(stderr, "FAIL SurfaceLockUnlock\n"); return 1; }
    fprintf(stderr, "SurfaceBlit\n"); fflush(stderr);
    if (testSurfaceBlit(hModule) != 0) { fprintf(stderr, "FAIL SurfaceBlit\n"); return 1; }
    fprintf(stderr, "SurfaceSelfBlit\n"); fflush(stderr);
    if (testSurfaceSelfBlit(hModule) != 0) { fprintf(stderr, "FAIL SurfaceSelfBlit\n"); return 1; }
    fprintf(stderr, "SurfaceFlip\n"); fflush(stderr);
    if (testSurfaceFlip(hModule) != 0) { fprintf(stderr, "FAIL SurfaceFlip\n"); return 1; }
    fprintf(stderr, "PrimarySurfaceFlip\n"); fflush(stderr);
    if (testPrimarySurfaceFlip(hModule) != 0) { fprintf(stderr, "FAIL PrimarySurfaceFlip\n"); return 1; }
    fprintf(stderr, "PrimarySurfaceFlipPalettized\n"); fflush(stderr);
    if (testPrimarySurfaceFlipPalettized(hModule) != 0) { fprintf(stderr, "FAIL PrimarySurfaceFlipPalettized\n"); return 1; }
    if (testGetPaletteAddRef(hModule) != 0) return 1;
    if (testStressSharedPaletteClipper(hModule) != 0) return 1;

    fprintf(stderr, "BlitInvalidParams\n"); fflush(stderr);
    if (testBlitInvalidParams(hModule) != 0) { fprintf(stderr, "FAIL BlitInvalidParams\n"); return 1; }
    fprintf(stderr, "BlitPalettizedColors\n"); fflush(stderr);
    if (testBlitPalettizedColors(hModule) != 0) { fprintf(stderr, "FAIL BlitPalettizedColors\n"); return 1; }
    fprintf(stderr, "PalettizedPrimaryPaletteChange\n"); fflush(stderr);
    if (testPalettizedPrimaryPaletteChange(hModule) != 0) { fprintf(stderr, "FAIL PalettizedPrimaryPaletteChange\n"); return 1; }
    fprintf(stderr, "BlitDifferentPalettes\n"); fflush(stderr);
    if (testBlitDifferentPalettes(hModule) != 0) { fprintf(stderr, "FAIL BlitDifferentPalettes\n"); return 1; }
    fprintf(stderr, "Blit32BitAlpha\n"); fflush(stderr);
    if (testBlit32BitAlpha(hModule) != 0) { fprintf(stderr, "FAIL Blit32BitAlpha\n"); return 1; }
    fprintf(stderr, "BlitColorFill\n"); fflush(stderr);
    if (testBlitColorFill(hModule) != 0) { fprintf(stderr, "FAIL BlitColorFill\n"); return 1; }
    fprintf(stderr, "DepthFill\n"); fflush(stderr);
    if (testDepthFill(hModule) != 0) { fprintf(stderr, "FAIL DepthFill\n"); return 1; }
    fprintf(stderr, "SurfacePadding\n"); fflush(stderr);
    if (testSurfacePadding(hModule) != 0) { fprintf(stderr, "FAIL SurfacePadding\n"); return 1; }
    fprintf(stderr, "GetDC\n"); fflush(stderr);
    if (testGetDC(hModule) != 0) { fprintf(stderr, "FAIL GetDC\n"); return 1; }
#ifdef DDRAW_SMOKE_TEST_D3D9
    fprintf(stderr, "D3D9DeviceReset\n"); fflush(stderr);
    if (testD3D9DeviceReset(hModule) != 0) { fprintf(stderr, "FAIL D3D9DeviceReset\n"); return 1; }
    fprintf(stderr, "D3D9FullscreenPresentParams\n"); fflush(stderr);
    if (testD3D9FullscreenPresentParams(hModule) != 0) { fprintf(stderr, "FAIL D3D9FullscreenPresentParams\n"); return 1; }
#endif
    fprintf(stderr, "BlitFormatConversion\n"); fflush(stderr);
    if (testBlitFormatConversion(hModule) != 0) { fprintf(stderr, "FAIL BlitFormatConversion\n"); return 1; }
    fprintf(stderr, "BlitColorKey\n"); fflush(stderr);
    if (testBlitColorKey(hModule) != 0) { fprintf(stderr, "FAIL BlitColorKey\n"); return 1; }
    fprintf(stderr, "BlitRectClipping\n"); fflush(stderr);
    if (testBlitRectClipping(hModule) != 0) { fprintf(stderr, "FAIL BlitRectClipping\n"); return 1; }
    fprintf(stderr, "BltNullRects\n"); fflush(stderr);
    if (testBltNullRects(hModule) != 0) { fprintf(stderr, "FAIL BltNullRects\n"); return 1; }
    fprintf(stderr, "BltOverlapReverse\n"); fflush(stderr);
    if (testBltOverlapReverse(hModule) != 0) { fprintf(stderr, "FAIL BltOverlapReverse\n"); return 1; }
    fprintf(stderr, "BltColorKeyRange\n"); fflush(stderr);
    if (testBltColorKeyRange(hModule) != 0) { fprintf(stderr, "FAIL BltColorKeyRange\n"); return 1; }
    fprintf(stderr, "BlitClipper\n"); fflush(stderr);
    if (testBlitClipper(hModule) != 0) { fprintf(stderr, "FAIL BlitClipper\n"); return 1; }
    fprintf(stderr, "WindowClipperPrimary\n"); fflush(stderr);
    if (testWindowClipperPrimary(hModule) != 0) { fprintf(stderr, "FAIL WindowClipperPrimary\n"); return 1; }
    fprintf(stderr, "WindowClipperOffset\n"); fflush(stderr);
    if (testWindowClipperOffset(hModule) != 0) { fprintf(stderr, "FAIL WindowClipperOffset\n"); return 1; }
    fprintf(stderr, "WindowClipperOccluded\n"); fflush(stderr);
    if (testWindowClipperOccluded(hModule) != 0) { fprintf(stderr, "FAIL WindowClipperOccluded\n"); return 1; }
    fprintf(stderr, "WindowClipperMove\n"); fflush(stderr);
    if (testWindowClipperMove(hModule) != 0) { fprintf(stderr, "FAIL WindowClipperMove\n"); return 1; }
    fprintf(stderr, "EmptyClipper\n"); fflush(stderr);
    if (testEmptyClipper(hModule) != 0) { fprintf(stderr, "FAIL EmptyClipper\n"); return 1; }
    fprintf(stderr, "ClipperFuzz\n"); fflush(stderr);
    if (testClipperFuzz(hModule) != 0) { fprintf(stderr, "FAIL ClipperFuzz\n"); return 1; }
    fprintf(stderr, "FlipClipper\n"); fflush(stderr);
    if (testFlipClipper(hModule) != 0) { fprintf(stderr, "FAIL FlipClipper\n"); return 1; }
    fprintf(stderr, "ClipListValidation\n"); fflush(stderr);
    if (testClipListValidation(hModule) != 0) { fprintf(stderr, "FAIL ClipListValidation\n"); return 1; }
    fprintf(stderr, "ClipperErrorCodes\n"); fflush(stderr);
    if (testClipperErrorCodes(hModule) != 0) { fprintf(stderr, "FAIL ClipperErrorCodes\n"); return 1; }
    fprintf(stderr, "ExclusiveFullscreenWindowClipper\n"); fflush(stderr);
    if (testExclusiveFullscreenWindowClipper(hModule) != 0) { fprintf(stderr, "FAIL ExclusiveFullscreenWindowClipper\n"); return 1; }
    fprintf(stderr, "ClipListFallback\n"); fflush(stderr);
    if (testClipListFallback(hModule) != 0) { fprintf(stderr, "FAIL ClipListFallback\n"); return 1; }
    fprintf(stderr, "DIBSectionFailure\n"); fflush(stderr);
    if (testDIBSectionFailure(hModule) != 0) { fprintf(stderr, "FAIL DIBSectionFailure\n"); return 1; }
    fprintf(stderr, "CreateSurfaceInvalidParams\n"); fflush(stderr);
    if (testCreateSurfaceInvalidParams(hModule) != 0) { fprintf(stderr, "FAIL CreateSurfaceInvalidParams\n"); return 1; }
    fprintf(stderr, "InputForwardingAndCursor\n"); fflush(stderr);
    if (testInputForwardingAndCursor(hModule) != 0) { fprintf(stderr, "FAIL InputForwardingAndCursor\n"); return 1; }
#ifdef DDRAW_PROXY
    fprintf(stderr, "ProxyBltBatch\n"); fflush(stderr);
    if (testProxyBltBatch(hModule) != 0) { fprintf(stderr, "FAIL ProxyBltBatch\n"); return 1; }
#endif
    fprintf(stderr, "PASS: smoke tests passed\n");
    FreeLibrary(hModule);
    return 0;
}