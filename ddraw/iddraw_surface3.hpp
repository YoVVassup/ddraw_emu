#pragma once

#include <ddraw/iddraw_base.hpp>

//////////////////////////////////////////////////////////////////////////

class CDirectDraw7;
class CDirectDrawSurface7;

class CDirectDrawSurface3 : DDrawIntefaceInheritance(DirectDrawSurface3)
{
public:
#if DDRAW_PROXY
	CDirectDrawSurface3(LPDIRECTDRAWSURFACE7 lpDDSurface, CDirectDrawSurface7* childObject = NULL);
#else
	CDirectDrawSurface3(CDirectDraw7* directDraw, LPDDSURFACEDESC2 lpDDSurfaceDesc2, CDirectDrawSurface7* childObject = NULL);
#endif // DDRAW_PROXY

	virtual ~CDirectDrawSurface3(Void);

	//////////////////////////////////////////////////////////////////////////
	
	/*** IUnknown methods ***/
	HRESULT STDCALL QueryInterface(REFIID riid, LPVOID FAR * ppvObj);
	ULONG STDCALL AddRef(Void);
	ULONG STDCALL Release(Void);

	/*** IDirectDrawSurface methods ***/
	HRESULT STDCALL AddAttachedSurface(LPDIRECTDRAWSURFACE3 a);
	HRESULT STDCALL AddOverlayDirtyRect(LPRECT b);
	HRESULT STDCALL Blt(LPRECT a, LPDIRECTDRAWSURFACE3 b, LPRECT c, DWORD d, LPDDBLTFX e);
	HRESULT STDCALL BltBatch(LPDDBLTBATCH a, DWORD b, DWORD c);
	HRESULT STDCALL BltFast(DWORD a, DWORD b, LPDIRECTDRAWSURFACE3 c, LPRECT d, DWORD e);
	HRESULT STDCALL DeleteAttachedSurface(DWORD a, LPDIRECTDRAWSURFACE3 b);
	HRESULT STDCALL EnumAttachedSurfaces(LPVOID a, LPDDENUMSURFACESCALLBACK b);
	HRESULT STDCALL EnumOverlayZOrders(DWORD a, LPVOID b, LPDDENUMSURFACESCALLBACK c);
	HRESULT STDCALL Flip(LPDIRECTDRAWSURFACE3 a, DWORD b);
	HRESULT STDCALL GetAttachedSurface(LPDDSCAPS a, LPDIRECTDRAWSURFACE3 FAR * b);
	HRESULT STDCALL GetBltStatus(DWORD a);
	HRESULT STDCALL GetCaps(LPDDSCAPS a);
	HRESULT STDCALL GetClipper(LPDIRECTDRAWCLIPPER FAR* a);
	HRESULT STDCALL GetColorKey(DWORD a, LPDDCOLORKEY b);
	HRESULT STDCALL GetDC(HDC FAR * a);
	HRESULT STDCALL GetFlipStatus(DWORD a);
	HRESULT STDCALL GetOverlayPosition(LPLONG a, LPLONG b);
	HRESULT STDCALL GetPalette(LPDIRECTDRAWPALETTE FAR* a);
	HRESULT STDCALL GetPixelFormat(LPDDPIXELFORMAT a);
	HRESULT STDCALL GetSurfaceDesc(LPDDSURFACEDESC a);
	HRESULT STDCALL Initialize(LPDIRECTDRAW a, LPDDSURFACEDESC b);
	HRESULT STDCALL IsLost(Void);
	HRESULT STDCALL Lock(LPRECT a, LPDDSURFACEDESC b, DWORD c, HANDLE d);
	HRESULT STDCALL ReleaseDC(HDC a);
	HRESULT STDCALL Restore(Void);
	HRESULT STDCALL SetClipper(LPDIRECTDRAWCLIPPER a);
	HRESULT STDCALL SetColorKey(DWORD a, LPDDCOLORKEY b);
	HRESULT STDCALL SetOverlayPosition(LONG a, LONG b);
	HRESULT STDCALL SetPalette(LPDIRECTDRAWPALETTE a);
	HRESULT STDCALL Unlock(LPVOID a);
	HRESULT STDCALL UpdateOverlay(LPRECT a, LPDIRECTDRAWSURFACE3 b, LPRECT c, DWORD d, LPDDOVERLAYFX e);
	HRESULT STDCALL UpdateOverlayDisplay(DWORD a);
	HRESULT STDCALL UpdateOverlayZOrder(DWORD a, LPDIRECTDRAWSURFACE3 b);

	/*** Added in the v2 interface ***/
	HRESULT STDCALL GetDDInterface(LPVOID FAR * a);
	HRESULT STDCALL PageLock(DWORD a);
	HRESULT STDCALL PageUnlock(DWORD a);

	/*** Added in the V3 interface ***/
	HRESULT STDCALL SetSurfaceDesc(LPDDSURFACEDESC a, DWORD b);

	//////////////////////////////////////////////////////////////////////////

	CDirectDrawSurface7* getChildObject() const {return m_childObject;}

private:
	CDirectDrawSurface7* m_childObject;
};