#include <ddraw/iddraw_surface2.hpp>
#include <ddraw/iddraw_surface7.hpp>

//////////////////////////////////////////////////////////////////////////

#if DDRAW_PROXY
CDirectDrawSurface2::CDirectDrawSurface2(LPDIRECTDRAWSURFACE7 lpDDSurface, CDirectDrawSurface7* childObject)
#else
CDirectDrawSurface2::CDirectDrawSurface2(CDirectDraw7* directDraw, LPDDSURFACEDESC2 lpDDSurfaceDesc2, CDirectDrawSurface7* childObject)
#endif // DDRAW_PROXY
{
	m_interfaceType = DxEmu::TypeIDirectDrawSurface2;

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

CDirectDrawSurface2::~CDirectDrawSurface2(Void)
{

}

HRESULT STDCALL CDirectDrawSurface2::QueryInterface(REFIID riid, LPVOID FAR * ppvObj)
{
	DDrawCallRedirect(QueryInterface)(riid, ppvObj);
}

ULONG STDCALL CDirectDrawSurface2::AddRef(Void)
{
	DDrawCallRedirect(AddRef)();
}

ULONG STDCALL CDirectDrawSurface2::Release(Void)
{
	DDrawCallRedirect(Release)();
}

HRESULT STDCALL CDirectDrawSurface2::AddAttachedSurface(LPDIRECTDRAWSURFACE2 a)
{
	DDrawCallRedirect(AddAttachedSurface)(reinterpret_cast<LPDIRECTDRAWSURFACE7>(a));
}

HRESULT STDCALL CDirectDrawSurface2::AddOverlayDirtyRect(LPRECT b)
{
	DDrawCallRedirect(AddOverlayDirtyRect)(b);
}

HRESULT STDCALL CDirectDrawSurface2::Blt(LPRECT a, LPDIRECTDRAWSURFACE2 b, LPRECT c, DWORD d, LPDDBLTFX e)
{
	DDrawCallRedirect(Blt)(a, reinterpret_cast<LPDIRECTDRAWSURFACE7>(b), c, d, e);
}

HRESULT STDCALL CDirectDrawSurface2::BltBatch(LPDDBLTBATCH a, DWORD b, DWORD c)
{
	DDrawCallRedirect(BltBatch)(a, b, c);
}

HRESULT STDCALL CDirectDrawSurface2::BltFast(DWORD a, DWORD b, LPDIRECTDRAWSURFACE2 c, LPRECT d, DWORD e)
{
	DDrawCallRedirect(BltFast)(a, b, reinterpret_cast<LPDIRECTDRAWSURFACE7>(c), d, e);
}

HRESULT STDCALL CDirectDrawSurface2::DeleteAttachedSurface(DWORD a, LPDIRECTDRAWSURFACE2 b)
{
	DDrawCallRedirect(DeleteAttachedSurface)(a, reinterpret_cast<LPDIRECTDRAWSURFACE7>(b));
}

HRESULT STDCALL CDirectDrawSurface2::EnumAttachedSurfaces(LPVOID a, LPDDENUMSURFACESCALLBACK b)
{
	DDrawCallRedirect(EnumAttachedSurfaces)(a, reinterpret_cast<LPDDENUMSURFACESCALLBACK7>(b));
}

HRESULT STDCALL CDirectDrawSurface2::EnumOverlayZOrders(DWORD a, LPVOID b, LPDDENUMSURFACESCALLBACK c)
{
	DDrawCallRedirect(EnumOverlayZOrders)(a, b, reinterpret_cast<LPDDENUMSURFACESCALLBACK7>(c));
}

HRESULT STDCALL CDirectDrawSurface2::Flip(LPDIRECTDRAWSURFACE2 a, DWORD b)
{
	DDrawCallRedirect(Flip)(reinterpret_cast<LPDIRECTDRAWSURFACE7>(a), b);
}

HRESULT STDCALL CDirectDrawSurface2::GetAttachedSurface(LPDDSCAPS a, LPDIRECTDRAWSURFACE2 FAR * b)
{
	DDrawCallRedirect(GetAttachedSurface)(reinterpret_cast<LPDDSCAPS2>(a), reinterpret_cast<LPDIRECTDRAWSURFACE7 FAR *>(b));
}

HRESULT STDCALL CDirectDrawSurface2::GetBltStatus(DWORD a)
{
	DDrawCallRedirect(GetBltStatus)(a);
}

HRESULT STDCALL CDirectDrawSurface2::GetCaps(LPDDSCAPS a)
{
	DDrawCallRedirect(GetCaps)(reinterpret_cast<LPDDSCAPS2>(a));
}

HRESULT STDCALL CDirectDrawSurface2::GetClipper(LPDIRECTDRAWCLIPPER FAR* a)
{
	DDrawCallRedirect(GetClipper)(a);
}

HRESULT STDCALL CDirectDrawSurface2::GetColorKey(DWORD a, LPDDCOLORKEY b)
{
	DDrawCallRedirect(GetColorKey)(a, b);
}

HRESULT STDCALL CDirectDrawSurface2::GetDC(HDC FAR * a)
{
	DDrawCallRedirect(GetDC)(a);
}

HRESULT STDCALL CDirectDrawSurface2::GetFlipStatus(DWORD a)
{
	DDrawCallRedirect(GetFlipStatus)(a);
}

HRESULT STDCALL CDirectDrawSurface2::GetOverlayPosition(LPLONG a, LPLONG b)
{
	DDrawCallRedirect(GetOverlayPosition)(a, b);
}

HRESULT STDCALL CDirectDrawSurface2::GetPalette(LPDIRECTDRAWPALETTE FAR* a)
{
	DDrawCallRedirect(GetPalette)(a);
}

HRESULT STDCALL CDirectDrawSurface2::GetPixelFormat(LPDDPIXELFORMAT a)
{
	DDrawCallRedirect(GetPixelFormat)(a);
}

HRESULT STDCALL CDirectDrawSurface2::GetSurfaceDesc(LPDDSURFACEDESC a)
{
	DDrawCallRedirect(GetSurfaceDesc)(reinterpret_cast<LPDDSURFACEDESC2>(a));
}

HRESULT STDCALL CDirectDrawSurface2::Initialize(LPDIRECTDRAW a, LPDDSURFACEDESC b)
{
	DDrawCallRedirect(Initialize)(a, reinterpret_cast<LPDDSURFACEDESC2>(b));
}

HRESULT STDCALL CDirectDrawSurface2::IsLost(Void)
{
	DDrawCallRedirect(IsLost)();
}

HRESULT STDCALL CDirectDrawSurface2::Lock(LPRECT a, LPDDSURFACEDESC b, DWORD c, HANDLE d)
{
	DDrawCallRedirect(Lock)(a, reinterpret_cast<LPDDSURFACEDESC2>(b), c, d);
}

HRESULT STDCALL CDirectDrawSurface2::ReleaseDC(HDC a)
{
	DDrawCallRedirect(ReleaseDC)(a);
}

HRESULT STDCALL CDirectDrawSurface2::Restore(Void)
{
	DDrawCallRedirect(Restore)();
}

HRESULT STDCALL CDirectDrawSurface2::SetClipper(LPDIRECTDRAWCLIPPER a)
{
	DDrawCallRedirect(SetClipper)(a);
}

HRESULT STDCALL CDirectDrawSurface2::SetColorKey(DWORD a, LPDDCOLORKEY b)
{
	DDrawCallRedirect(SetColorKey)(a, b);
}

HRESULT STDCALL CDirectDrawSurface2::SetOverlayPosition(LONG a, LONG b)
{
	DDrawCallRedirect(SetOverlayPosition)(a, b);
}

HRESULT STDCALL CDirectDrawSurface2::SetPalette(LPDIRECTDRAWPALETTE a)
{
	DDrawCallRedirect(SetPalette)(a);
}

HRESULT STDCALL CDirectDrawSurface2::Unlock(LPVOID a)
{
	DDrawCallRedirect(Unlock)(reinterpret_cast<LPRECT>(a));
}

HRESULT STDCALL CDirectDrawSurface2::UpdateOverlay(LPRECT a, LPDIRECTDRAWSURFACE2 b, LPRECT c, DWORD d, LPDDOVERLAYFX e)
{
	DDrawCallRedirect(UpdateOverlay)(a, reinterpret_cast<LPDIRECTDRAWSURFACE7>(b), c, d, e);
}

HRESULT STDCALL CDirectDrawSurface2::UpdateOverlayDisplay(DWORD a)
{
	DDrawCallRedirect(UpdateOverlayDisplay)(a);
}

HRESULT STDCALL CDirectDrawSurface2::UpdateOverlayZOrder(DWORD a, LPDIRECTDRAWSURFACE2 b)
{
	DDrawCallRedirect(UpdateOverlayZOrder)(a, reinterpret_cast<LPDIRECTDRAWSURFACE7>(b));
}

HRESULT STDCALL CDirectDrawSurface2::GetDDInterface(LPVOID FAR * a)
{
	DDrawCallRedirect(GetDDInterface)(a);
}

HRESULT STDCALL CDirectDrawSurface2::PageLock(DWORD a)
{
	DDrawCallRedirect(PageLock)(a);
}

HRESULT STDCALL CDirectDrawSurface2::PageUnlock(DWORD a)
{
	DDrawCallRedirect(PageUnlock)(a);
}