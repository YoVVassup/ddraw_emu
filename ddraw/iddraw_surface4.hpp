#pragma once

#include <ddraw/iddraw_base.hpp>

//////////////////////////////////////////////////////////////////////////

class CDirectDraw7;
class CDirectDrawSurface7;

class CDirectDrawSurface4 : DDrawIntefaceInheritance(DirectDrawSurface4)
{
public:
#if DDRAW_PROXY
	CDirectDrawSurface4(LPDIRECTDRAWSURFACE7 lpDDSurface, CDirectDrawSurface7* childObject = NULL);
#else
	CDirectDrawSurface4(CDirectDraw7* directDraw, LPDDSURFACEDESC2 lpDDSurfaceDesc2, CDirectDrawSurface7* childObject = NULL);
#endif // DDRAW_PROXY

	virtual ~CDirectDrawSurface4(Void);

	//////////////////////////////////////////////////////////////////////////
	
	/*** IUnknown methods ***/
	HRESULT STDCALL QueryInterface(REFIID riid, LPVOID FAR * ppvObj);
	ULONG STDCALL AddRef(Void);
	ULONG STDCALL Release(Void);

	/*** IDirectDrawSurface methods ***/
	HRESULT STDCALL AddAttachedSurface(LPDIRECTDRAWSURFACE4 a);
	HRESULT STDCALL AddOverlayDirtyRect(LPRECT b);
	HRESULT STDCALL Blt(LPRECT a, LPDIRECTDRAWSURFACE4 b, LPRECT c, DWORD d, LPDDBLTFX e);
	HRESULT STDCALL BltBatch(LPDDBLTBATCH a, DWORD b, DWORD c);
	HRESULT STDCALL BltFast(DWORD a, DWORD b, LPDIRECTDRAWSURFACE4 c, LPRECT d, DWORD e);
	HRESULT STDCALL DeleteAttachedSurface(DWORD a, LPDIRECTDRAWSURFACE4 b);
	HRESULT STDCALL EnumAttachedSurfaces(LPVOID a, LPDDENUMSURFACESCALLBACK2 b);
	HRESULT STDCALL EnumOverlayZOrders(DWORD a, LPVOID b, LPDDENUMSURFACESCALLBACK2 c);
	HRESULT STDCALL Flip(LPDIRECTDRAWSURFACE4 a, DWORD b);
	HRESULT STDCALL GetAttachedSurface(LPDDSCAPS2 a, LPDIRECTDRAWSURFACE4 FAR * b);
	HRESULT STDCALL GetBltStatus(DWORD a);
	HRESULT STDCALL GetCaps(LPDDSCAPS2 a);
	HRESULT STDCALL GetClipper(LPDIRECTDRAWCLIPPER FAR* a);
	HRESULT STDCALL GetColorKey(DWORD a, LPDDCOLORKEY b);
	HRESULT STDCALL GetDC(HDC FAR * a);
	HRESULT STDCALL GetFlipStatus(DWORD a);
	HRESULT STDCALL GetOverlayPosition(LPLONG a, LPLONG b);
	HRESULT STDCALL GetPalette(LPDIRECTDRAWPALETTE FAR* a);
	HRESULT STDCALL GetPixelFormat(LPDDPIXELFORMAT a);
	HRESULT STDCALL GetSurfaceDesc(LPDDSURFACEDESC2 a);
	HRESULT STDCALL Initialize(LPDIRECTDRAW a, LPDDSURFACEDESC2 b);
	HRESULT STDCALL IsLost(Void);
	HRESULT STDCALL Lock(LPRECT a, LPDDSURFACEDESC2 b, DWORD c, HANDLE d);
	HRESULT STDCALL ReleaseDC(HDC a);
	HRESULT STDCALL Restore(Void);
	HRESULT STDCALL SetClipper(LPDIRECTDRAWCLIPPER a);
	HRESULT STDCALL SetColorKey(DWORD a, LPDDCOLORKEY b);
	HRESULT STDCALL SetOverlayPosition(LONG a, LONG b);
	HRESULT STDCALL SetPalette(LPDIRECTDRAWPALETTE a);
	HRESULT STDCALL Unlock(LPRECT a);
	HRESULT STDCALL UpdateOverlay(LPRECT a, LPDIRECTDRAWSURFACE4 b, LPRECT c, DWORD d, LPDDOVERLAYFX e);
	HRESULT STDCALL UpdateOverlayDisplay(DWORD a);
	HRESULT STDCALL UpdateOverlayZOrder(DWORD a, LPDIRECTDRAWSURFACE4 b);

	/*** Added in the v2 interface ***/
	HRESULT STDCALL GetDDInterface(LPVOID FAR * a);
	HRESULT STDCALL PageLock(DWORD a);
	HRESULT STDCALL PageUnlock(DWORD a);

	/*** Added in the v3 interface ***/
	HRESULT STDCALL SetSurfaceDesc(LPDDSURFACEDESC2 a, DWORD b);

	/*** Added in the v4 interface ***/
	HRESULT STDCALL SetPrivateData(REFGUID a, LPVOID b, DWORD c, DWORD d);
	HRESULT STDCALL GetPrivateData(REFGUID a, LPVOID b, LPDWORD c);
	HRESULT STDCALL FreePrivateData(REFGUID a);
	HRESULT STDCALL GetUniquenessValue(LPDWORD a);
	HRESULT STDCALL ChangeUniquenessValue(Void);

	//////////////////////////////////////////////////////////////////////////

	CDirectDrawSurface7* getChildObject() const {return m_childObject;}

private:
	CDirectDrawSurface7* m_childObject;
};