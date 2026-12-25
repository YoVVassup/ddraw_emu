#pragma once

#include <ddraw/ddraw_common.hpp>

HRESULT WINAPI DirectDrawCreate(GUID FAR *lpGUID, LPDIRECTDRAW FAR *lplpDD, IUnknown FAR *pUnkOuter);
HRESULT WINAPI DirectDrawCreateEx(GUID FAR *lpGUID, LPVOID  *lplpDD, REFIID  iid,IUnknown FAR *pUnkOuter);
HRESULT WINAPI DirectDrawCreateClipper(DWORD dwFlags, LPDIRECTDRAWCLIPPER FAR *lplpDDClipper, IUnknown FAR *pUnkOuter);

HRESULT WINAPI DirectDrawEnumerateW(LPDDENUMCALLBACKW lpCallback, LPVOID lpContext);
HRESULT WINAPI DirectDrawEnumerateA(LPDDENUMCALLBACKA lpCallback, LPVOID lpContext);
HRESULT WINAPI DirectDrawEnumerateExW(LPDDENUMCALLBACKEXW lpCallback, LPVOID lpContext, DWORD dwFlags);
HRESULT WINAPI DirectDrawEnumerateExA(LPDDENUMCALLBACKEXA lpCallback, LPVOID lpContext, DWORD dwFlags);

extern "C" {
VOID WINAPI AcquireDDThreadLock(Void);
VOID WINAPI ReleaseDDThreadLock(Void);
DWORD WINAPI D3DParseUnknownCommand(LPVOID lpCmd, LPVOID *lpRetCmd);
}
HRESULT WINAPI DllCanUnloadNow(Void);
HRESULT WINAPI DllGetClassObject (const CLSID &rclsid, const IID &riid, Void **ppv);


/*
HRESULT WINAPI GetSurfaceFromDC(LPDIRECTDRAW FAR *lpDD, HDC hDC, LPDIRECTDRAWSURFACE* lpDDS);
HRESULT WINAPI CheckFullscreen();
HRESULT WINAPI CompleteCreateSysmemSurface
HRESULT WINAPI DDGetAttachedSurfaceLcl
HRESULT WINAPI DDInternalLock
HRESULT WINAPI DDInternalUnlock
HRESULT WINAPI DSoundHelp
HRESULT WINAPI GetDDSurfaceLocal
HRESULT WINAPI GetOLEThunkData
HRESULT WINAPI RegisterSpecialCase
*/

Void InitInstance(HANDLE hModule);
Void ExitInstance(Void);

#if DDRAW_PROXY
Void InitializeDirectDrawLibrary(Void);
#else

#endif // DDRAW_PROXY