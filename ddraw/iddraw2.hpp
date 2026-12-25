#pragma once

#include <ddraw/iddraw_base.hpp>

// http://msdn.microsoft.com/en-us/library/windows/desktop/gg426132%28v=vs.85%29.aspx

//////////////////////////////////////////////////////////////////////////

class CDirectDraw7;

class CDirectDraw2 : DDrawIntefaceInheritance(DirectDraw2)
{
public:
#if DDRAW_PROXY
	CDirectDraw2(LPDIRECTDRAW7 lpDirectDraw, CDirectDraw7* childObject = NULL);
#else
	CDirectDraw2(CDirectDraw7* childObject = NULL);
#endif // DDRAW_PROXY

	virtual ~CDirectDraw2(Void);

	//////////////////////////////////////////////////////////////////////////

	/*** IUnknown methods ***/
	HRESULT STDCALL QueryInterface(REFIID riid, LPVOID FAR * ppvObj);
	ULONG STDCALL AddRef(Void);
	ULONG STDCALL Release(Void);

	/*** IDirectDraw methods ***/
	HRESULT STDCALL Compact(Void);
	HRESULT STDCALL CreateClipper(DWORD a, LPDIRECTDRAWCLIPPER FAR* b, IUnknown FAR * c);
	HRESULT STDCALL CreatePalette(DWORD a, LPPALETTEENTRY b, LPDIRECTDRAWPALETTE FAR* c, IUnknown FAR * d);
	HRESULT STDCALL CreateSurface(LPDDSURFACEDESC a, LPDIRECTDRAWSURFACE FAR * b, IUnknown FAR * c);
	HRESULT STDCALL DuplicateSurface(LPDIRECTDRAWSURFACE a, LPDIRECTDRAWSURFACE FAR * b);
	HRESULT STDCALL EnumDisplayModes(DWORD a, LPDDSURFACEDESC b, LPVOID c, LPDDENUMMODESCALLBACK d);
	HRESULT STDCALL EnumSurfaces(DWORD a, LPDDSURFACEDESC b, LPVOID c, LPDDENUMSURFACESCALLBACK d);
	HRESULT STDCALL FlipToGDISurface(Void);
	HRESULT STDCALL GetCaps(LPDDCAPS a, LPDDCAPS b);
	HRESULT STDCALL GetDisplayMode(LPDDSURFACEDESC a);
	HRESULT STDCALL GetFourCCCodes(LPDWORD a, LPDWORD b);
	HRESULT STDCALL GetGDISurface(LPDIRECTDRAWSURFACE FAR * a);
	HRESULT STDCALL GetMonitorFrequency(LPDWORD a);
	HRESULT STDCALL GetScanLine(LPDWORD a);
	HRESULT STDCALL GetVerticalBlankStatus(LPBOOL a);
	HRESULT STDCALL Initialize(GUID FAR * a);
	HRESULT STDCALL RestoreDisplayMode(Void);
	HRESULT STDCALL SetCooperativeLevel(HWND a, DWORD b);
	HRESULT STDCALL SetDisplayMode(DWORD a, DWORD b, DWORD c, DWORD d, DWORD e);
	HRESULT STDCALL WaitForVerticalBlank(DWORD a, HANDLE b);

	/*** Added in the v2 interface ***/
	HRESULT STDCALL GetAvailableVidMem(LPDDSCAPS a, LPDWORD b, LPDWORD c);

	//////////////////////////////////////////////////////////////////////////

	CDirectDraw7* getChildObject() const {return m_childObject;}

	void onDirectDrawDestroyed() { m_childObject = NULL; }

private:
	CDirectDraw7* m_childObject;

};