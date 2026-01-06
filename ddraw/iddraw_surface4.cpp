#include <ddraw/iddraw_surface4.hpp>
#include <ddraw/iddraw_surface7.hpp>

//////////////////////////////////////////////////////////////////////////

#if DDRAW_PROXY
CDirectDrawSurface4::CDirectDrawSurface4(LPDIRECTDRAWSURFACE7 lpDDSurface, CDirectDrawSurface7* childObject)
#else
CDirectDrawSurface4::CDirectDrawSurface4(CDirectDraw7* directDraw, LPDDSURFACEDESC2 lpDDSurfaceDesc2, CDirectDrawSurface7* childObject)
#endif // DDRAW_PROXY
{
	m_interfaceType = DxEmu::TypeIDirectDrawSurface4;

	if (childObject == NULL)
	{
	#if DDRAW_PROXY
			m_childObject = new CDirectDrawSurface7(lpDDSurface, this);
	#else
			m_childObject = new CDirectDrawSurface7(directDraw, lpDDSurfaceDesc2, this);
	#endif // DDRAW_PROXY
	}
	else
	{
		m_childObject = childObject;
		m_childObject->increaseCallCounter();
	}
}

CDirectDrawSurface4::~CDirectDrawSurface4(Void)
{

}

HRESULT STDCALL CDirectDrawSurface4::QueryInterface(REFIID riid, LPVOID FAR * ppvObj)
{
	DDrawCallRedirect(QueryInterface)(riid, ppvObj);
}

ULONG STDCALL CDirectDrawSurface4::AddRef(Void)
{
	DDrawCallRedirect(AddRef)();
}

ULONG STDCALL CDirectDrawSurface4::Release(Void)
{
	DDrawCallRedirect(Release)();
}

HRESULT STDCALL CDirectDrawSurface4::AddAttachedSurface(LPDIRECTDRAWSURFACE4 a)
{
	DDrawCallRedirect(AddAttachedSurface)(reinterpret_cast<LPDIRECTDRAWSURFACE7>(a));
}

HRESULT STDCALL CDirectDrawSurface4::AddOverlayDirtyRect(LPRECT b)
{
	DDrawCallRedirect(AddOverlayDirtyRect)(b);
}

HRESULT STDCALL CDirectDrawSurface4::Blt(LPRECT a, LPDIRECTDRAWSURFACE4 b, LPRECT c, DWORD d, LPDDBLTFX e)
{
	DDrawCallRedirect(Blt)(a, reinterpret_cast<LPDIRECTDRAWSURFACE7>(b), c, d, e);
}

HRESULT STDCALL CDirectDrawSurface4::BltBatch(LPDDBLTBATCH a, DWORD b, DWORD c)
{
	DDrawCallRedirect(BltBatch)(a, b, c);
}

HRESULT STDCALL CDirectDrawSurface4::BltFast(DWORD a, DWORD b, LPDIRECTDRAWSURFACE4 c, LPRECT d, DWORD e)
{
	DDrawCallRedirect(BltFast)(a, b, reinterpret_cast<LPDIRECTDRAWSURFACE7>(c), d, e);
}

HRESULT STDCALL CDirectDrawSurface4::DeleteAttachedSurface(DWORD a, LPDIRECTDRAWSURFACE4 b)
{
	DDrawCallRedirect(DeleteAttachedSurface)(a, reinterpret_cast<LPDIRECTDRAWSURFACE7>(b));
}

HRESULT STDCALL CDirectDrawSurface4::EnumAttachedSurfaces(LPVOID a, LPDDENUMSURFACESCALLBACK2 b)
{
	DDrawCallRedirect(EnumAttachedSurfaces)(a, reinterpret_cast<LPDDENUMSURFACESCALLBACK7>(b));
}

HRESULT STDCALL CDirectDrawSurface4::EnumOverlayZOrders(DWORD a, LPVOID b, LPDDENUMSURFACESCALLBACK2 c)
{
	DDrawCallRedirect(EnumOverlayZOrders)(a, b, reinterpret_cast<LPDDENUMSURFACESCALLBACK7>(c));
}

HRESULT STDCALL CDirectDrawSurface4::Flip(LPDIRECTDRAWSURFACE4 a, DWORD b)
{
	DDrawCallRedirect(Flip)(reinterpret_cast<LPDIRECTDRAWSURFACE7>(a), b);
}

HRESULT STDCALL CDirectDrawSurface4::GetAttachedSurface(LPDDSCAPS2 a, LPDIRECTDRAWSURFACE4 FAR * b)
{
	DDrawCallRedirect(GetAttachedSurface)(reinterpret_cast<LPDDSCAPS2>(a), reinterpret_cast<LPDIRECTDRAWSURFACE7 FAR *>(b));
}

HRESULT STDCALL CDirectDrawSurface4::GetBltStatus(DWORD a)
{
	DDrawCallRedirect(GetBltStatus)(a);
}

HRESULT STDCALL CDirectDrawSurface4::GetCaps(LPDDSCAPS2 a)
{
	DDrawCallRedirect(GetCaps)(reinterpret_cast<LPDDSCAPS2>(a));
}

HRESULT STDCALL CDirectDrawSurface4::GetClipper(LPDIRECTDRAWCLIPPER FAR* a)
{
	DDrawCallRedirect(GetClipper)(a);
}

HRESULT STDCALL CDirectDrawSurface4::GetColorKey(DWORD a, LPDDCOLORKEY b)
{
	DDrawCallRedirect(GetColorKey)(a, b);
}

HRESULT STDCALL CDirectDrawSurface4::GetDC(HDC FAR * a)
{
	DDrawCallRedirect(GetDC)(a);
}

HRESULT STDCALL CDirectDrawSurface4::GetFlipStatus(DWORD a)
{
	DDrawCallRedirect(GetFlipStatus)(a);
}

HRESULT STDCALL CDirectDrawSurface4::GetOverlayPosition(LPLONG a, LPLONG b)
{
	DDrawCallRedirect(GetOverlayPosition)(a, b);
}

HRESULT STDCALL CDirectDrawSurface4::GetPalette(LPDIRECTDRAWPALETTE FAR* a)
{
	DDrawCallRedirect(GetPalette)(a);
}

HRESULT STDCALL CDirectDrawSurface4::GetPixelFormat(LPDDPIXELFORMAT a)
{
	DDrawCallRedirect(GetPixelFormat)(a);
}

HRESULT STDCALL CDirectDrawSurface4::GetSurfaceDesc(LPDDSURFACEDESC2 a)
{
	DDrawCallRedirect(GetSurfaceDesc)(a);
}

HRESULT STDCALL CDirectDrawSurface4::Initialize(LPDIRECTDRAW a, LPDDSURFACEDESC2 b)
{
	DDrawCallRedirect(Initialize)(a, b);
}

HRESULT STDCALL CDirectDrawSurface4::IsLost(Void)
{
	DDrawCallRedirect(IsLost)();
}

HRESULT STDCALL CDirectDrawSurface4::Lock(LPRECT a, LPDDSURFACEDESC2 b, DWORD c, HANDLE d)
{
	DDrawCallRedirect(Lock)(a, b, c, d);
}

HRESULT STDCALL CDirectDrawSurface4::ReleaseDC(HDC a)
{
	DDrawCallRedirect(ReleaseDC)(a);
}

HRESULT STDCALL CDirectDrawSurface4::Restore(Void)
{
	DDrawCallRedirect(Restore)();
}

HRESULT STDCALL CDirectDrawSurface4::SetClipper(LPDIRECTDRAWCLIPPER a)
{
	DDrawCallRedirect(SetClipper)(a);
}

HRESULT STDCALL CDirectDrawSurface4::SetColorKey(DWORD a, LPDDCOLORKEY b)
{
	DDrawCallRedirect(SetColorKey)(a, b);
}

HRESULT STDCALL CDirectDrawSurface4::SetOverlayPosition(LONG a, LONG b)
{
	DDrawCallRedirect(SetOverlayPosition)(a, b);
}

HRESULT STDCALL CDirectDrawSurface4::SetPalette(LPDIRECTDRAWPALETTE a)
{
	DDrawCallRedirect(SetPalette)(a);
}

HRESULT STDCALL CDirectDrawSurface4::Unlock(LPRECT a)
{
	DDrawCallRedirect(Unlock)(a);
}

HRESULT STDCALL CDirectDrawSurface4::UpdateOverlay(LPRECT a, LPDIRECTDRAWSURFACE4 b, LPRECT c, DWORD d, LPDDOVERLAYFX e)
{
	DDrawCallRedirect(UpdateOverlay)(a, reinterpret_cast<LPDIRECTDRAWSURFACE7>(b), c, d, e);
}

HRESULT STDCALL CDirectDrawSurface4::UpdateOverlayDisplay(DWORD a)
{
	DDrawCallRedirect(UpdateOverlayDisplay)(a);
}

HRESULT STDCALL CDirectDrawSurface4::UpdateOverlayZOrder(DWORD a, LPDIRECTDRAWSURFACE4 b)
{
	DDrawCallRedirect(UpdateOverlayZOrder)(a, reinterpret_cast<LPDIRECTDRAWSURFACE7>(b));
}

HRESULT STDCALL CDirectDrawSurface4::GetDDInterface(LPVOID FAR * a)
{
	DDrawCallRedirect(GetDDInterface)(a);
}

HRESULT STDCALL CDirectDrawSurface4::PageLock(DWORD a)
{
	DDrawCallRedirect(PageLock)(a);
}

HRESULT STDCALL CDirectDrawSurface4::PageUnlock(DWORD a)
{
	DDrawCallRedirect(PageUnlock)(a);
}

HRESULT STDCALL CDirectDrawSurface4::SetSurfaceDesc(LPDDSURFACEDESC2 a, DWORD b)
{
	DDrawCallRedirect(SetSurfaceDesc)(a, b);
}

HRESULT STDCALL CDirectDrawSurface4::SetPrivateData(REFGUID a, LPVOID b, DWORD c, DWORD d)
{
	DDrawCallRedirect(SetPrivateData)(a, b, c, d);
}

HRESULT STDCALL CDirectDrawSurface4::GetPrivateData(REFGUID a, LPVOID b, LPDWORD c)
{
	DDrawCallRedirect(GetPrivateData)(a, b, c);
}

HRESULT STDCALL CDirectDrawSurface4::FreePrivateData(REFGUID a)
{
	DDrawCallRedirect(FreePrivateData)(a);
}

HRESULT STDCALL CDirectDrawSurface4::GetUniquenessValue(LPDWORD a)
{
	DDrawCallRedirect(GetUniquenessValue)(a);
}

HRESULT STDCALL CDirectDrawSurface4::ChangeUniquenessValue(Void)
{
	DDrawCallRedirect(ChangeUniquenessValue)();
}