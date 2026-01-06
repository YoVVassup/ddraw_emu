#include <ddraw/iddraw_color_control.hpp>
#include <ddraw/iddraw_surface7.hpp>

//////////////////////////////////////////////////////////////////////////

DDrawImplementPointerTables(LPDIRECTDRAWCOLORCONTROL, CDirectDrawColorControl, 128);

#if DDRAW_PROXY
CDirectDrawColorControl::CDirectDrawColorControl(LPDIRECTDRAWCOLORCONTROL lpDDColorControl, CDDrawBaseClass* parentObject)
#else
CDirectDrawColorControl::CDirectDrawColorControl(CDirectDraw7* directDraw, CDDrawBaseClass* parentObject)
#endif // DDRAW_PROXY
{
	DDrawInterfaceConstructorProlog(IDirectDrawColorControl);

#if DDRAW_PROXY
	m_iddrawGammaControl = lpDDColorControl;
#else
	m_directDraw = NULL;
	m_surface = NULL;

	initializeInternal(reinterpret_cast<LPDIRECTDRAW>(directDraw));
#endif // DDRAW_PROXY
}

CDirectDrawColorControl::~CDirectDrawColorControl()
{
	DDrawTypeIDestructorProlog(IDirectDrawColorControl);

#if DDRAW_PROXY

#else

#endif // DDRAW_PROXY
}

HRESULT CDirectDrawColorControl::initializeInternal(LPDIRECTDRAW lpDD/*, DWORD dwFlags*/)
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

HRESULT STDCALL CDirectDrawColorControl::QueryInterface(REFIID riid, LPVOID FAR * ppvObj)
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

ULONG STDCALL CDirectDrawColorControl::AddRef(Void)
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

ULONG STDCALL CDirectDrawColorControl::Release(Void)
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

HRESULT STDCALL CDirectDrawColorControl::GetColorControls(LPDDCOLORCONTROL lpColorControl)
{
	DDrawMethodProlog(lpColorControl);

	HRESULT hResult;

#if DDRAW_PROXY
	hResult = DDrawCallMethod(GetColorControls)(lpColorControl);
#else

	if (lpColorControl != NULL)
	{
		// TODO:
		hResult = DDERR_UNSUPPORTED;
	} else hResult = DDERR_INVALIDPARAMS;

#endif // DDRAW_PROXY

	DDrawMethodEpilog(hResult);
}

HRESULT STDCALL CDirectDrawColorControl::SetColorControls(LPDDCOLORCONTROL lpColorControl)
{
	DDrawMethodProlog(lpColorControl);

	HRESULT hResult;

#if DDRAW_PROXY
	hResult = DDrawCallMethod(SetColorControls)(lpColorControl);
#else

	if (lpColorControl != NULL)
	{
		// TODO:
		hResult = DDERR_UNSUPPORTED;
	} else hResult = DDERR_INVALIDPARAMS;

#endif // DDRAW_PROXY

	DDrawMethodEpilog(hResult);
}
