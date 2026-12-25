#include <ddraw/iddraw4.hpp>
#include <ddraw/iddraw7.hpp>

//////////////////////////////////////////////////////////////////////////

#if DDRAW_PROXY
CDirectDraw4::CDirectDraw4(LPDIRECTDRAW7 lpDirectDraw, CDirectDraw7* childObject)
#else
CDirectDraw4::CDirectDraw4(CDirectDraw7* childObject)
#endif // DDRAW_PROXY
{
	m_interfaceType = DxEmu::TypeIDirectDraw4;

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

CDirectDraw4::~CDirectDraw4(Void)
{

}

HRESULT STDCALL CDirectDraw4::QueryInterface(REFIID riid, LPVOID FAR * ppvObj)
{
	DDrawCallRedirect(QueryInterface)(riid, ppvObj);
}

ULONG STDCALL CDirectDraw4::AddRef(Void)
{
	DDrawCallRedirect(AddRef)();
}

ULONG STDCALL CDirectDraw4::Release(Void)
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

HRESULT STDCALL CDirectDraw4::Compact(Void)
{
	DDrawCallRedirect(Compact)();
}

HRESULT STDCALL CDirectDraw4::CreateClipper(DWORD a, LPDIRECTDRAWCLIPPER FAR* b, IUnknown FAR * c)
{
	DDrawCallRedirect(CreateClipper)(a, b, c);
}

HRESULT STDCALL CDirectDraw4::CreatePalette(DWORD a, LPPALETTEENTRY b, LPDIRECTDRAWPALETTE FAR* c, IUnknown FAR * d)
{
	DDrawCallRedirect(CreatePalette)(a, b, c, d);
}

HRESULT STDCALL CDirectDraw4::CreateSurface(LPDDSURFACEDESC2 a, LPDIRECTDRAWSURFACE4 FAR * b, IUnknown FAR * c)
{
	DDrawCallRedirect(CreateSurface)(a, reinterpret_cast<LPDIRECTDRAWSURFACE7 FAR *>(b), c);
}

HRESULT STDCALL CDirectDraw4::DuplicateSurface(LPDIRECTDRAWSURFACE4 a, LPDIRECTDRAWSURFACE4 FAR * b)
{
	DDrawCallRedirect(DuplicateSurface)(reinterpret_cast<LPDIRECTDRAWSURFACE7>(a), reinterpret_cast<LPDIRECTDRAWSURFACE7 FAR *>(b));
}

HRESULT STDCALL CDirectDraw4::EnumDisplayModes(DWORD a, LPDDSURFACEDESC2 b, LPVOID c, LPDDENUMMODESCALLBACK2 d)
{
	DDrawCallRedirect(EnumDisplayModes)(a, b, c, d);
}

HRESULT STDCALL CDirectDraw4::EnumSurfaces(DWORD a, LPDDSURFACEDESC2 b, LPVOID c, LPDDENUMSURFACESCALLBACK2 d)
{
	DDrawCallRedirect(EnumSurfaces)(a, b, c, reinterpret_cast<LPDDENUMSURFACESCALLBACK7>(d));
}

HRESULT STDCALL CDirectDraw4::FlipToGDISurface(Void)
{
	DDrawCallRedirect(FlipToGDISurface)();
}

HRESULT STDCALL CDirectDraw4::GetCaps(LPDDCAPS a, LPDDCAPS b)
{
	DDrawCallRedirect(GetCaps)(a, b);
}

HRESULT STDCALL CDirectDraw4::GetDisplayMode(LPDDSURFACEDESC2 a)
{
	DDrawCallRedirect(GetDisplayMode)(a);
}

HRESULT STDCALL CDirectDraw4::GetFourCCCodes(LPDWORD a, LPDWORD b)
{
	DDrawCallRedirect(GetFourCCCodes)(a, b);
}

HRESULT STDCALL CDirectDraw4::GetGDISurface(LPDIRECTDRAWSURFACE4 FAR * a)
{
	DDrawCallRedirect(GetGDISurface)(reinterpret_cast<LPDIRECTDRAWSURFACE7 FAR *>(a));
}

HRESULT STDCALL CDirectDraw4::GetMonitorFrequency(LPDWORD a)
{
	DDrawCallRedirect(GetMonitorFrequency)(a);
}

HRESULT STDCALL CDirectDraw4::GetScanLine(LPDWORD a)
{
	DDrawCallRedirect(GetScanLine)(a);
}

HRESULT STDCALL CDirectDraw4::GetVerticalBlankStatus(LPBOOL a)
{
	DDrawCallRedirect(GetVerticalBlankStatus)(a);
}

HRESULT STDCALL CDirectDraw4::Initialize(GUID FAR * a)
{
	DDrawCallRedirect(Initialize)(a);
}

HRESULT STDCALL CDirectDraw4::RestoreDisplayMode(Void)
{
	DDrawCallRedirect(RestoreDisplayMode)();
}

HRESULT STDCALL CDirectDraw4::SetCooperativeLevel(HWND a, DWORD b)
{
	DDrawCallRedirect(SetCooperativeLevel)(a, b);
}

HRESULT STDCALL CDirectDraw4::SetDisplayMode(DWORD a, DWORD b, DWORD c, DWORD d, DWORD e)
{
	DDrawCallRedirect(SetDisplayMode)(a, b, c, d, e);
}

HRESULT STDCALL CDirectDraw4::WaitForVerticalBlank(DWORD a, HANDLE b)
{
	DDrawCallRedirect(WaitForVerticalBlank)(a, b);
}

HRESULT STDCALL CDirectDraw4::GetAvailableVidMem(LPDDSCAPS2 a, LPDWORD b, LPDWORD c)
{
	DDrawCallRedirect(GetAvailableVidMem)(a, b, c);
}

HRESULT STDCALL CDirectDraw4::GetSurfaceFromDC(HDC a, LPDIRECTDRAWSURFACE4 * b)
{
	DDrawCallRedirect(GetSurfaceFromDC)(a, reinterpret_cast<LPDIRECTDRAWSURFACE7 *>(b));
}

HRESULT STDCALL CDirectDraw4::RestoreAllSurfaces(Void)
{
	DDrawCallRedirect(RestoreAllSurfaces)();
}

HRESULT STDCALL CDirectDraw4::TestCooperativeLevel(Void)
{
	DDrawCallRedirect(TestCooperativeLevel)();
}

HRESULT STDCALL CDirectDraw4::GetDeviceIdentifier(LPDDDEVICEIDENTIFIER a, DWORD b)
{
	DDrawCallRedirect(GetDeviceIdentifier)(reinterpret_cast<LPDDDEVICEIDENTIFIER2>(a), b);
}