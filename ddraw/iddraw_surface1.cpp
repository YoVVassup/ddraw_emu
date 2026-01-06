#include <ddraw/iddraw_surface1.hpp>
#include <ddraw/iddraw_surface7.hpp>

//////////////////////////////////////////////////////////////////////////

#if DDRAW_PROXY
CDirectDrawSurface1::CDirectDrawSurface1(LPDIRECTDRAWSURFACE7 lpDDSurface, CDirectDrawSurface7* childObject)
#else
CDirectDrawSurface1::CDirectDrawSurface1(CDirectDraw7* directDraw, LPDDSURFACEDESC2 lpDDSurfaceDesc2, CDirectDrawSurface7* childObject)
#endif // DDRAW_PROXY
{
	m_interfaceType = DxEmu::TypeIDirectDrawSurface1;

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

CDirectDrawSurface1::~CDirectDrawSurface1(Void)
{

}

HRESULT STDCALL CDirectDrawSurface1::QueryInterface(REFIID riid, LPVOID FAR * ppvObj)
{
	DDrawCallRedirect(QueryInterface)(riid, ppvObj);
}

ULONG STDCALL CDirectDrawSurface1::AddRef(Void)
{
	DDrawCallRedirect(AddRef)();
}

ULONG STDCALL CDirectDrawSurface1::Release(Void)
{
	DDrawCallRedirect(Release)();
}

HRESULT STDCALL CDirectDrawSurface1::AddAttachedSurface(LPDIRECTDRAWSURFACE a)
{
	DDrawCallRedirect(AddAttachedSurface)(reinterpret_cast<LPDIRECTDRAWSURFACE7>(a));
}

HRESULT STDCALL CDirectDrawSurface1::AddOverlayDirtyRect(LPRECT b)
{
	DDrawCallRedirect(AddOverlayDirtyRect)(b);
}

HRESULT STDCALL CDirectDrawSurface1::Blt(LPRECT a, LPDIRECTDRAWSURFACE b, LPRECT c, DWORD d, LPDDBLTFX e)
{
	DDrawCallRedirect(Blt)(a, reinterpret_cast<LPDIRECTDRAWSURFACE7>(b), c, d, e);
}

HRESULT STDCALL CDirectDrawSurface1::BltBatch(LPDDBLTBATCH a, DWORD b, DWORD c)
{
	DDrawCallRedirect(BltBatch)(a, b, c);
}

HRESULT STDCALL CDirectDrawSurface1::BltFast(DWORD a, DWORD b, LPDIRECTDRAWSURFACE c, LPRECT d, DWORD e)
{
	DDrawCallRedirect(BltFast)(a, b, reinterpret_cast<LPDIRECTDRAWSURFACE7>(c), d, e);
}

HRESULT STDCALL CDirectDrawSurface1::DeleteAttachedSurface(DWORD a, LPDIRECTDRAWSURFACE b)
{
	DDrawCallRedirect(DeleteAttachedSurface)(a, reinterpret_cast<LPDIRECTDRAWSURFACE7>(b));
}

HRESULT STDCALL CDirectDrawSurface1::EnumAttachedSurfaces(LPVOID a, LPDDENUMSURFACESCALLBACK b)
{
	DDrawCallRedirect(EnumAttachedSurfaces)(a, reinterpret_cast<LPDDENUMSURFACESCALLBACK7>(b));
}

HRESULT STDCALL CDirectDrawSurface1::EnumOverlayZOrders(DWORD a, LPVOID b, LPDDENUMSURFACESCALLBACK c)
{
	DDrawCallRedirect(EnumOverlayZOrders)(a, b, reinterpret_cast<LPDDENUMSURFACESCALLBACK7>(c));
}

HRESULT STDCALL CDirectDrawSurface1::Flip(LPDIRECTDRAWSURFACE a, DWORD b)
{
	DDrawCallRedirect(Flip)(reinterpret_cast<LPDIRECTDRAWSURFACE7>(a), b);
}

HRESULT STDCALL CDirectDrawSurface1::GetAttachedSurface(LPDDSCAPS a, LPDIRECTDRAWSURFACE FAR * b)
{
	DDrawCallRedirect(GetAttachedSurface)(reinterpret_cast<LPDDSCAPS2>(a), reinterpret_cast<LPDIRECTDRAWSURFACE7 FAR *>(b));
}

HRESULT STDCALL CDirectDrawSurface1::GetBltStatus(DWORD a)
{
	DDrawCallRedirect(GetBltStatus)(a);
}

HRESULT STDCALL CDirectDrawSurface1::GetCaps(LPDDSCAPS a)
{
	DDrawCallRedirect(GetCaps)(reinterpret_cast<LPDDSCAPS2>(a));
}

HRESULT STDCALL CDirectDrawSurface1::GetClipper(LPDIRECTDRAWCLIPPER FAR* a)
{
	DDrawCallRedirect(GetClipper)(a);
}

HRESULT STDCALL CDirectDrawSurface1::GetColorKey(DWORD a, LPDDCOLORKEY b)
{
	DDrawCallRedirect(GetColorKey)(a, b);
}

HRESULT STDCALL CDirectDrawSurface1::GetDC(HDC FAR * a)
{
	DDrawCallRedirect(GetDC)(a);
}

HRESULT STDCALL CDirectDrawSurface1::GetFlipStatus(DWORD a)
{
	DDrawCallRedirect(GetFlipStatus)(a);
}

HRESULT STDCALL CDirectDrawSurface1::GetOverlayPosition(LPLONG a, LPLONG b)
{
	DDrawCallRedirect(GetOverlayPosition)(a, b);
}

HRESULT STDCALL CDirectDrawSurface1::GetPalette(LPDIRECTDRAWPALETTE FAR* a)
{
	DDrawCallRedirect(GetPalette)(a);
}

HRESULT STDCALL CDirectDrawSurface1::GetPixelFormat(LPDDPIXELFORMAT a)
{
	DDrawCallRedirect(GetPixelFormat)(a);
}

HRESULT STDCALL CDirectDrawSurface1::GetSurfaceDesc(LPDDSURFACEDESC a)
{
	DDrawCallRedirect(GetSurfaceDesc)(reinterpret_cast<LPDDSURFACEDESC2>(a));
}

HRESULT STDCALL CDirectDrawSurface1::Initialize(LPDIRECTDRAW a, LPDDSURFACEDESC b)
{
	DDrawCallRedirect(Initialize)(a, reinterpret_cast<LPDDSURFACEDESC2>(b));
}

HRESULT STDCALL CDirectDrawSurface1::IsLost(Void)
{
	DDrawCallRedirect(IsLost)();
}

HRESULT STDCALL CDirectDrawSurface1::Lock(LPRECT a, LPDDSURFACEDESC b, DWORD c, HANDLE d)
{
	DDrawCallRedirect(Lock)(a, reinterpret_cast<LPDDSURFACEDESC2>(b), c, d);
}

HRESULT STDCALL CDirectDrawSurface1::ReleaseDC(HDC a)
{
	DDrawCallRedirect(ReleaseDC)(a);
}

HRESULT STDCALL CDirectDrawSurface1::Restore(Void)
{
	DDrawCallRedirect(Restore)();
}

HRESULT STDCALL CDirectDrawSurface1::SetClipper(LPDIRECTDRAWCLIPPER a)
{
	DDrawCallRedirect(SetClipper)(a);
}

HRESULT STDCALL CDirectDrawSurface1::SetColorKey(DWORD a, LPDDCOLORKEY b)
{
	DDrawCallRedirect(SetColorKey)(a, b);
}

HRESULT STDCALL CDirectDrawSurface1::SetOverlayPosition(LONG a, LONG b)
{
	DDrawCallRedirect(SetOverlayPosition)(a, b);
}

HRESULT STDCALL CDirectDrawSurface1::SetPalette(LPDIRECTDRAWPALETTE a)
{
	DDrawCallRedirect(SetPalette)(a);
}

HRESULT STDCALL CDirectDrawSurface1::Unlock(LPVOID a)
{
	DDrawCallRedirect(Unlock)(reinterpret_cast<LPRECT>(a));
}

HRESULT STDCALL CDirectDrawSurface1::UpdateOverlay(LPRECT a, LPDIRECTDRAWSURFACE b, LPRECT c, DWORD d, LPDDOVERLAYFX e)
{
	DDrawCallRedirect(UpdateOverlay)(a, reinterpret_cast<LPDIRECTDRAWSURFACE7>(b), c, d, e);
}

HRESULT STDCALL CDirectDrawSurface1::UpdateOverlayDisplay(DWORD a)
{
	DDrawCallRedirect(UpdateOverlayDisplay)(a);
}

HRESULT STDCALL CDirectDrawSurface1::UpdateOverlayZOrder(DWORD a, LPDIRECTDRAWSURFACE b)
{
	DDrawCallRedirect(UpdateOverlayZOrder)(a, reinterpret_cast<LPDIRECTDRAWSURFACE7>(b));
}