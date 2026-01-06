#include <ddraw/iddraw_surface3.hpp>
#include <ddraw/iddraw_surface7.hpp>

//////////////////////////////////////////////////////////////////////////

#if DDRAW_PROXY
CDirectDrawSurface3::CDirectDrawSurface3(LPDIRECTDRAWSURFACE7 lpDDSurface, CDirectDrawSurface7* childObject)
#else
CDirectDrawSurface3::CDirectDrawSurface3(CDirectDraw7* directDraw, LPDDSURFACEDESC2 lpDDSurfaceDesc2, CDirectDrawSurface7* childObject)
#endif // DDRAW_PROXY
{
	m_interfaceType = DxEmu::TypeIDirectDrawSurface3;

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

CDirectDrawSurface3::~CDirectDrawSurface3(Void)
{

}

HRESULT STDCALL CDirectDrawSurface3::QueryInterface(REFIID riid, LPVOID FAR * ppvObj)
{
	DDrawCallRedirect(QueryInterface)(riid, ppvObj);
}

ULONG STDCALL CDirectDrawSurface3::AddRef(Void)
{
	DDrawCallRedirect(AddRef)();
}

ULONG STDCALL CDirectDrawSurface3::Release(Void)
{
	DDrawCallRedirect(Release)();
}

HRESULT STDCALL CDirectDrawSurface3::AddAttachedSurface(LPDIRECTDRAWSURFACE3 a)
{
	DDrawCallRedirect(AddAttachedSurface)(reinterpret_cast<LPDIRECTDRAWSURFACE7>(a));
}

HRESULT STDCALL CDirectDrawSurface3::AddOverlayDirtyRect(LPRECT b)
{
	DDrawCallRedirect(AddOverlayDirtyRect)(b);
}

HRESULT STDCALL CDirectDrawSurface3::Blt(LPRECT a, LPDIRECTDRAWSURFACE3 b, LPRECT c, DWORD d, LPDDBLTFX e)
{
	DDrawCallRedirect(Blt)(a, reinterpret_cast<LPDIRECTDRAWSURFACE7>(b), c, d, e);
}

HRESULT STDCALL CDirectDrawSurface3::BltBatch(LPDDBLTBATCH a, DWORD b, DWORD c)
{
	DDrawCallRedirect(BltBatch)(a, b, c);
}

HRESULT STDCALL CDirectDrawSurface3::BltFast(DWORD a, DWORD b, LPDIRECTDRAWSURFACE3 c, LPRECT d, DWORD e)
{
	DDrawCallRedirect(BltFast)(a, b, reinterpret_cast<LPDIRECTDRAWSURFACE7>(c), d, e);
}

HRESULT STDCALL CDirectDrawSurface3::DeleteAttachedSurface(DWORD a, LPDIRECTDRAWSURFACE3 b)
{
	DDrawCallRedirect(DeleteAttachedSurface)(a, reinterpret_cast<LPDIRECTDRAWSURFACE7>(b));
}

HRESULT STDCALL CDirectDrawSurface3::EnumAttachedSurfaces(LPVOID a, LPDDENUMSURFACESCALLBACK b)
{
	DDrawCallRedirect(EnumAttachedSurfaces)(a, reinterpret_cast<LPDDENUMSURFACESCALLBACK7>(b));
}

HRESULT STDCALL CDirectDrawSurface3::EnumOverlayZOrders(DWORD a, LPVOID b, LPDDENUMSURFACESCALLBACK c)
{
	DDrawCallRedirect(EnumOverlayZOrders)(a, b, reinterpret_cast<LPDDENUMSURFACESCALLBACK7>(c));
}

HRESULT STDCALL CDirectDrawSurface3::Flip(LPDIRECTDRAWSURFACE3 a, DWORD b)
{
	DDrawCallRedirect(Flip)(reinterpret_cast<LPDIRECTDRAWSURFACE7>(a), b);
}

HRESULT STDCALL CDirectDrawSurface3::GetAttachedSurface(LPDDSCAPS a, LPDIRECTDRAWSURFACE3 FAR * b)
{
	DDrawCallRedirect(GetAttachedSurface)(reinterpret_cast<LPDDSCAPS2>(a), reinterpret_cast<LPDIRECTDRAWSURFACE7 FAR *>(b));
}

HRESULT STDCALL CDirectDrawSurface3::GetBltStatus(DWORD a)
{
	DDrawCallRedirect(GetBltStatus)(a);
}

HRESULT STDCALL CDirectDrawSurface3::GetCaps(LPDDSCAPS a)
{
	DDrawCallRedirect(GetCaps)(reinterpret_cast<LPDDSCAPS2>(a));
}

HRESULT STDCALL CDirectDrawSurface3::GetClipper(LPDIRECTDRAWCLIPPER FAR* a)
{
	DDrawCallRedirect(GetClipper)(a);
}

HRESULT STDCALL CDirectDrawSurface3::GetColorKey(DWORD a, LPDDCOLORKEY b)
{
	DDrawCallRedirect(GetColorKey)(a, b);
}

HRESULT STDCALL CDirectDrawSurface3::GetDC(HDC FAR * a)
{
	DDrawCallRedirect(GetDC)(a);
}

HRESULT STDCALL CDirectDrawSurface3::GetFlipStatus(DWORD a)
{
	DDrawCallRedirect(GetFlipStatus)(a);
}

HRESULT STDCALL CDirectDrawSurface3::GetOverlayPosition(LPLONG a, LPLONG b)
{
	DDrawCallRedirect(GetOverlayPosition)(a, b);
}

HRESULT STDCALL CDirectDrawSurface3::GetPalette(LPDIRECTDRAWPALETTE FAR* a)
{
	DDrawCallRedirect(GetPalette)(a);
}

HRESULT STDCALL CDirectDrawSurface3::GetPixelFormat(LPDDPIXELFORMAT a)
{
	DDrawCallRedirect(GetPixelFormat)(a);
}

HRESULT STDCALL CDirectDrawSurface3::GetSurfaceDesc(LPDDSURFACEDESC a)
{
	DDrawCallRedirect(GetSurfaceDesc)(reinterpret_cast<LPDDSURFACEDESC2>(a));
}

HRESULT STDCALL CDirectDrawSurface3::Initialize(LPDIRECTDRAW a, LPDDSURFACEDESC b)
{
	DDrawCallRedirect(Initialize)(a, reinterpret_cast<LPDDSURFACEDESC2>(b));
}

HRESULT STDCALL CDirectDrawSurface3::IsLost(Void)
{
	DDrawCallRedirect(IsLost)();
}

HRESULT STDCALL CDirectDrawSurface3::Lock(LPRECT a, LPDDSURFACEDESC b, DWORD c, HANDLE d)
{
	DDrawCallRedirect(Lock)(a, reinterpret_cast<LPDDSURFACEDESC2>(b), c, d);
}

HRESULT STDCALL CDirectDrawSurface3::ReleaseDC(HDC a)
{
	DDrawCallRedirect(ReleaseDC)(a);
}

HRESULT STDCALL CDirectDrawSurface3::Restore(Void)
{
	DDrawCallRedirect(Restore)();
}

HRESULT STDCALL CDirectDrawSurface3::SetClipper(LPDIRECTDRAWCLIPPER a)
{
	DDrawCallRedirect(SetClipper)(a);
}

HRESULT STDCALL CDirectDrawSurface3::SetColorKey(DWORD a, LPDDCOLORKEY b)
{
	DDrawCallRedirect(SetColorKey)(a, b);
}

HRESULT STDCALL CDirectDrawSurface3::SetOverlayPosition(LONG a, LONG b)
{
	DDrawCallRedirect(SetOverlayPosition)(a, b);
}

HRESULT STDCALL CDirectDrawSurface3::SetPalette(LPDIRECTDRAWPALETTE a)
{
	DDrawCallRedirect(SetPalette)(a);
}

HRESULT STDCALL CDirectDrawSurface3::Unlock(LPVOID a)
{
	DDrawCallRedirect(Unlock)(reinterpret_cast<LPRECT>(a));
}

HRESULT STDCALL CDirectDrawSurface3::UpdateOverlay(LPRECT a, LPDIRECTDRAWSURFACE3 b, LPRECT c, DWORD d, LPDDOVERLAYFX e)
{
	DDrawCallRedirect(UpdateOverlay)(a, reinterpret_cast<LPDIRECTDRAWSURFACE7>(b), c, d, e);
}

HRESULT STDCALL CDirectDrawSurface3::UpdateOverlayDisplay(DWORD a)
{
	DDrawCallRedirect(UpdateOverlayDisplay)(a);
}

HRESULT STDCALL CDirectDrawSurface3::UpdateOverlayZOrder(DWORD a, LPDIRECTDRAWSURFACE3 b)
{
	DDrawCallRedirect(UpdateOverlayZOrder)(a, reinterpret_cast<LPDIRECTDRAWSURFACE7>(b));
}

HRESULT STDCALL CDirectDrawSurface3::GetDDInterface(LPVOID FAR * a)
{
	DDrawCallRedirect(GetDDInterface)(a);
}

HRESULT STDCALL CDirectDrawSurface3::PageLock(DWORD a)
{
	DDrawCallRedirect(PageLock)(a);
}

HRESULT STDCALL CDirectDrawSurface3::PageUnlock(DWORD a)
{
	DDrawCallRedirect(PageUnlock)(a);
}

HRESULT STDCALL CDirectDrawSurface3::SetSurfaceDesc(LPDDSURFACEDESC a, DWORD b)
{
	DDrawCallRedirect(SetSurfaceDesc)(reinterpret_cast<LPDDSURFACEDESC2>(a), b);
}