#include <ddraw/iddraw_clipper.hpp>
#include <ddraw/iddraw_surface7.hpp>

#include <ddraw/iddraw7.hpp>

//////////////////////////////////////////////////////////////////////////

DDrawImplementPointerTables(LPDIRECTDRAWCLIPPER, CDirectDrawClipper, 128);

#if DDRAW_PROXY
CDirectDrawClipper::CDirectDrawClipper(LPDIRECTDRAWCLIPPER lpDDClipper, CDDrawBaseClass* parentObject)
#else
CDirectDrawClipper::CDirectDrawClipper(CDirectDraw7* directDraw, CDDrawBaseClass* parentObject)
#endif // DDRAW_PROXY
{
	DDrawInterfaceConstructorProlog(IDirectDrawClipper);

#if DDRAW_PROXY
	m_iddrawClipper = lpDDClipper;
#else
	m_directDraw = NULL;
	m_surface = NULL;
	m_hWnd = NULL;

	initializeInternal(reinterpret_cast<LPDIRECTDRAW>(directDraw), 0);
#endif // DDRAW_PROXY
}

CDirectDrawClipper::~CDirectDrawClipper()
{
	DDrawTypeIDestructorProlog(IDirectDrawClipper);

#if DDRAW_PROXY

#else
	
#endif // DDRAW_PROXY
}

HRESULT CDirectDrawClipper::initializeInternal(LPDIRECTDRAW lpDD, DWORD dwFlags)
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

HRESULT STDCALL CDirectDrawClipper::QueryInterface(REFIID riid, LPVOID FAR * ppvObj)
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

ULONG STDCALL CDirectDrawClipper::AddRef(Void)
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

ULONG STDCALL CDirectDrawClipper::Release(Void)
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

HRESULT STDCALL CDirectDrawClipper::GetClipList(LPRECT lpRect, LPRGNDATA lpClipList, LPDWORD lpdwSize)
{
	DDrawMethodProlog(lpRect, lpClipList, lpdwSize);

	DDrawDebugLogObject(lpRect);

	HRESULT hResult;

#if DDRAW_PROXY
	hResult = DDrawCallMethod(GetClipList)(lpRect, lpClipList, lpdwSize);
#else
	hResult = DDERR_UNSUPPORTED;
#endif // DDRAW_PROXY

	DDrawMethodEpilog(hResult);
}

HRESULT STDCALL CDirectDrawClipper::GetHWnd(HWND FAR *lphWnd)
{
	DDrawMethodProlog(lphWnd);
	
	HRESULT hResult;

#if DDRAW_PROXY
	hResult = DDrawCallMethod(GetHWnd)(lphWnd);
#else
	if (lphWnd != NULL)
	{
		*lphWnd = m_hWnd;

		hResult = DD_OK;
	} else hResult = DDERR_INVALIDPARAMS;

#endif // DDRAW_PROXY

	DDrawMethodEpilog(hResult);
}

HRESULT STDCALL CDirectDrawClipper::Initialize(LPDIRECTDRAW lpDD, DWORD dwFlags)
{
	DDrawMethodProlog(lpDD, dwFlags);

	DDrawDebugLogObject(lpDD);

	HRESULT hResult;

#if DDRAW_PROXY
	hResult = DDrawCallMethod(Initialize)(lpDD, dwFlags);
#else
	CDirectDraw7* directDraw = CDirectDraw7::interfaceCast(reinterpret_cast<LPDIRECTDRAW7>(lpDD));
	hResult = initializeInternal(reinterpret_cast<LPDIRECTDRAW>(directDraw), dwFlags);
#endif // DDRAW_PROXY

	DDrawMethodEpilog(hResult);
}

HRESULT STDCALL CDirectDrawClipper::IsClipListChanged(BOOL FAR *lpbChanged)
{
	DDrawMethodProlog(lpbChanged);

	HRESULT hResult;

#if DDRAW_PROXY
	hResult = DDrawCallMethod(IsClipListChanged)(lpbChanged);
#else
	hResult = DDERR_UNSUPPORTED;
#endif // DDRAW_PROXY

	DDrawMethodEpilog(hResult);
}

HRESULT STDCALL CDirectDrawClipper::SetClipList(LPRGNDATA lpClipList, DWORD dwFlags)
{
	DDrawMethodProlog(lpClipList, dwFlags);

	HRESULT hResult;

#if DDRAW_PROXY
	hResult = DDrawCallMethod(SetClipList)(lpClipList, dwFlags);
#else
	hResult = DDERR_UNSUPPORTED;
#endif // DDRAW_PROXY

	DDrawMethodEpilog(hResult);
}

HRESULT STDCALL CDirectDrawClipper::SetHWnd(DWORD dwFlags, HWND hWnd)
{
	DDrawMethodProlog(dwFlags, hWnd);

	DDrawDebugLogObject(hWnd);

	HRESULT hResult;

#if DDRAW_PROXY
	hResult = DDrawCallMethod(SetHWnd)(dwFlags, hWnd);
#else
	m_hWnd = hWnd;
	hResult = DD_OK;
#endif // DDRAW_PROXY

	DDrawMethodEpilog(hResult);
}