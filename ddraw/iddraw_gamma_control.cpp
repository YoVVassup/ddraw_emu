#include <ddraw/iddraw_gamma_control.hpp>
#include <ddraw/iddraw_surface7.hpp>

//////////////////////////////////////////////////////////////////////////

DDrawImplementPointerTables(LPDIRECTDRAWGAMMACONTROL, CDirectDrawGammaControl, 128);

#if DDRAW_PROXY
CDirectDrawGammaControl::CDirectDrawGammaControl(LPDIRECTDRAWGAMMACONTROL lpDDGammaControl, CDDrawBaseClass* parentObject)
#else
CDirectDrawGammaControl::CDirectDrawGammaControl(CDirectDraw7* directDraw, CDDrawBaseClass* parentObject)
#endif // DDRAW_PROXY
{
	DDrawInterfaceConstructorProlog(IDirectDrawGammaControl);

#if DDRAW_PROXY
	m_iddrawGammaControl = lpDDGammaControl;
#else
	m_directDraw = NULL;
	m_surface = NULL;

	initializeInternal(reinterpret_cast<LPDIRECTDRAW>(directDraw));
#endif // DDRAW_PROXY
}

CDirectDrawGammaControl::~CDirectDrawGammaControl()
{
	DDrawTypeIDestructorProlog(IDirectDrawGammaControl);

#if DDRAW_PROXY

#else

#endif // DDRAW_PROXY
}

HRESULT CDirectDrawGammaControl::initializeInternal(LPDIRECTDRAW lpDD/*, DWORD dwFlags*/)
{
	HRESULT hResult;

#if DDRAW_PROXY
	hResult = DDERR_UNSUPPORTED;
#else
	m_directDraw = reinterpret_cast<CDirectDraw7*>(lpDD);
	hResult = DD_OK;
#endif // DDRAW_PROXY

	return hResult;
}

HRESULT STDCALL CDirectDrawGammaControl::QueryInterface(REFIID riid, LPVOID FAR * ppvObj)
{
	DDrawMethodProlog(riid, ppvObj);

	HRESULT hResult;

#if DDRAW_PROXY
	hResult = DDrawCallMethod(QueryInterface)(riid, ppvObj);
#else
	hResult = DDERR_UNSUPPORTED;
#endif // DDRAW_PROXY

	DDrawMethodEpilog(hResult);
}

ULONG STDCALL CDirectDrawGammaControl::AddRef(Void)
{
	DDrawMethodProlog(0);

	ULONG lResult;

#if DDRAW_PROXY
	lResult = DDrawCallMethod(AddRef)();
#else
	lResult = increaseReference();
#endif // DDRAW_PROXY

	DDrawMethodEpilog(lResult);
}

ULONG STDCALL CDirectDrawGammaControl::Release(Void)
{
	DDrawMethodProlog(0);

	ULONG lResult;

#if DDRAW_PROXY
	lResult = DDrawCallMethod(Release)();
#else
	lResult = decreaseReference();
#endif // DDRAW_PROXY

	DDrawMethodEpilog(lResult);
}

HRESULT STDCALL CDirectDrawGammaControl::GetGammaRamp(DWORD dwFlags, LPDDGAMMARAMP lpRampData)
{
	DDrawMethodProlog(dwFlags, lpRampData);

	HRESULT hResult;

#if DDRAW_PROXY
	hResult = DDrawCallMethod(GetGammaRamp)(dwFlags, lpRampData);
#else

	if (lpRampData != NULL)
	{
		HWND hWnd = ::GetDesktopWindow();
		HDC hDC = ::GetDC(hWnd);

		BOOL bResult = ::GetDeviceGammaRamp(hDC, lpRampData);

		::ReleaseDC(hWnd, hDC);

		if (bResult == FALSE)
			DDrawErrorLog("Unable to get gamma ramp!");

		hResult = (bResult != FALSE) ? DD_OK : DDERR_EXCEPTION;
	} else hResult = DDERR_INVALIDPARAMS;

#endif // DDRAW_PROXY

	DDrawMethodEpilog(hResult);
}

HRESULT STDCALL CDirectDrawGammaControl::SetGammaRamp(DWORD dwFlags, LPDDGAMMARAMP lpRampData)
{
	DDrawMethodProlog(dwFlags, lpRampData);

	HRESULT hResult;

#if DDRAW_PROXY
	hResult = DDrawCallMethod(SetGammaRamp)(dwFlags, lpRampData);
#else

	if (lpRampData != NULL)
	{
		HWND hWnd = ::GetDesktopWindow();
		HDC hDC = ::GetDC(hWnd);

		BOOL bResult = ::SetDeviceGammaRamp(hDC, lpRampData);

		::ReleaseDC(hWnd, hDC);

		if (bResult == FALSE)
			DDrawErrorLog("Unable to set gamma ramp!");

		hResult = (bResult != FALSE) ? DD_OK : DDERR_EXCEPTION;
	} else hResult = DDERR_INVALIDPARAMS;

#endif // DDRAW_PROXY

	DDrawMethodEpilog(hResult);
}