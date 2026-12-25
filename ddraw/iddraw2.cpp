#include <ddraw/iddraw2.hpp>
#include <ddraw/iddraw7.hpp>

//////////////////////////////////////////////////////////////////////////

#if DDRAW_PROXY
CDirectDraw2::CDirectDraw2(LPDIRECTDRAW7 lpDirectDraw, CDirectDraw7* childObject)
#else
CDirectDraw2::CDirectDraw2(CDirectDraw7* childObject)
#endif // DDRAW_PROXY
{
	m_interfaceType = DxEmu::TypeIDirectDraw2;

	if (childObject == NULL)
	{
	#if DDRAW_PROXY
		m_childObject = new CDirectDraw7(lpDirectDraw, this);
	#else
		m_childObject = new CDirectDraw7(this);
	#endif // DDRAW_PROXY
	}
	else
	{
		m_childObject = childObject;
	}
}

CDirectDraw2::~CDirectDraw2(Void)
{

}

HRESULT STDCALL CDirectDraw2::QueryInterface(REFIID riid, LPVOID FAR * ppvObj)
{
	DDrawCallRedirect(QueryInterface)(riid, ppvObj);
}

ULONG STDCALL CDirectDraw2::AddRef(Void)
{
	DDrawCallRedirect(AddRef)();
}

ULONG STDCALL CDirectDraw2::Release(Void)
{
	if (m_childObject == NULL)
	{
		return 0;
	}
	ULONG r = m_childObject->Release();
	if (r == 0)
		m_childObject = NULL;
	return r;
}

HRESULT STDCALL CDirectDraw2::Compact(Void)
{
	DDrawCallRedirect(Compact)();
}

HRESULT STDCALL CDirectDraw2::CreateClipper(DWORD a, LPDIRECTDRAWCLIPPER FAR* b, IUnknown FAR * c)
{
	DDrawCallRedirect(CreateClipper)(a, b, c);
}

HRESULT STDCALL CDirectDraw2::CreatePalette(DWORD a, LPPALETTEENTRY b, LPDIRECTDRAWPALETTE FAR* c, IUnknown FAR * d)
{
	DDrawCallRedirect(CreatePalette)(a, b, c, d);
}

HRESULT STDCALL CDirectDraw2::CreateSurface(LPDDSURFACEDESC a, LPDIRECTDRAWSURFACE FAR * b, IUnknown FAR * c)
{
	DDrawCallRedirect(CreateSurface)(reinterpret_cast<LPDDSURFACEDESC2>(a), reinterpret_cast<LPDIRECTDRAWSURFACE7 FAR *>(b), c);
}

HRESULT STDCALL CDirectDraw2::DuplicateSurface(LPDIRECTDRAWSURFACE a, LPDIRECTDRAWSURFACE FAR * b)
{
	DDrawCallRedirect(DuplicateSurface)(reinterpret_cast<LPDIRECTDRAWSURFACE7>(a), reinterpret_cast<LPDIRECTDRAWSURFACE7 FAR *>(b));
}

HRESULT STDCALL CDirectDraw2::EnumDisplayModes(DWORD a, LPDDSURFACEDESC b, LPVOID c, LPDDENUMMODESCALLBACK d)
{
	DDrawCallRedirect(EnumDisplayModes)(a, reinterpret_cast<LPDDSURFACEDESC2>(b), c, reinterpret_cast<LPDDENUMMODESCALLBACK2>(d));
}

HRESULT STDCALL CDirectDraw2::EnumSurfaces(DWORD a, LPDDSURFACEDESC b, LPVOID c, LPDDENUMSURFACESCALLBACK d)
{
	DDrawCallRedirect(EnumSurfaces)(a, reinterpret_cast<LPDDSURFACEDESC2>(b), c, reinterpret_cast<LPDDENUMSURFACESCALLBACK7>(d));
}

HRESULT STDCALL CDirectDraw2::FlipToGDISurface(Void)
{
	DDrawCallRedirect(FlipToGDISurface)();
}

HRESULT STDCALL CDirectDraw2::GetCaps(LPDDCAPS a, LPDDCAPS b)
{
	DDrawCallRedirect(GetCaps)(a, b);
}

HRESULT STDCALL CDirectDraw2::GetDisplayMode(LPDDSURFACEDESC a)
{
	DDrawCallRedirect(GetDisplayMode)(reinterpret_cast<LPDDSURFACEDESC2>(a));
}

HRESULT STDCALL CDirectDraw2::GetFourCCCodes(LPDWORD a, LPDWORD b)
{
	DDrawCallRedirect(GetFourCCCodes)(a, b);
}

HRESULT STDCALL CDirectDraw2::GetGDISurface(LPDIRECTDRAWSURFACE FAR * a)
{
	DDrawCallRedirect(GetGDISurface)(reinterpret_cast<LPDIRECTDRAWSURFACE7 FAR *>(a));
}

HRESULT STDCALL CDirectDraw2::GetMonitorFrequency(LPDWORD a)
{
	DDrawCallRedirect(GetMonitorFrequency)(a);
}

HRESULT STDCALL CDirectDraw2::GetScanLine(LPDWORD a)
{
	DDrawCallRedirect(GetScanLine)(a);
}

HRESULT STDCALL CDirectDraw2::GetVerticalBlankStatus(LPBOOL a)
{
	DDrawCallRedirect(GetVerticalBlankStatus)(a);
}

HRESULT STDCALL CDirectDraw2::Initialize(GUID FAR * a)
{
	DDrawCallRedirect(Initialize)(a);
}

HRESULT STDCALL CDirectDraw2::RestoreDisplayMode(Void)
{
	DDrawCallRedirect(RestoreDisplayMode)();
}

HRESULT STDCALL CDirectDraw2::SetCooperativeLevel(HWND a, DWORD b)
{
	DDrawCallRedirect(SetCooperativeLevel)(a, b);
}

HRESULT STDCALL CDirectDraw2::SetDisplayMode(DWORD a, DWORD b, DWORD c, DWORD d, DWORD e)
{
	DDrawCallRedirect(SetDisplayMode)(a, b, c, d, e);
}

HRESULT STDCALL CDirectDraw2::WaitForVerticalBlank(DWORD a, HANDLE b)
{
	DDrawCallRedirect(WaitForVerticalBlank)(a, b);
}

HRESULT STDCALL CDirectDraw2::GetAvailableVidMem(LPDDSCAPS a, LPDWORD b, LPDWORD c)
{
	DDrawCallRedirect(GetAvailableVidMem)(reinterpret_cast<LPDDSCAPS2>(a), b, c);
}