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

extern "C" {
DWORD WINAPI GetOLEThunkData(DWORD index);
DWORD WINAPI SetAppCompatData(DWORD index, DWORD data);
DWORD WINAPI CompleteCreateSysmemSurface(DWORD arg1);
HRESULT WINAPI DDGetAttachedSurfaceLcl(DWORD arg1, DWORD arg2, DWORD arg3);
DWORD WINAPI DDInternalLock(DWORD arg1, DWORD arg2);
DWORD WINAPI DDInternalUnlock(DWORD arg1);
HRESULT WINAPI DSoundHelp(DWORD arg1, DWORD arg2, DWORD arg3);
HRESULT WINAPI GetDDSurfaceLocal(DWORD arg1, DWORD arg2, DWORD arg3);
HRESULT WINAPI GetSurfaceFromDC(DWORD arg1, DWORD arg2, DWORD arg3);
HRESULT WINAPI RegisterSpecialCase(DWORD arg1, DWORD arg2, DWORD arg3, DWORD arg4);
}

Void InitInstance(HANDLE hModule);
Void ExitInstance(Void);

#if DDRAW_PROXY
Void InitializeDirectDrawLibrary(Void);
#else

#endif // DDRAW_PROXY