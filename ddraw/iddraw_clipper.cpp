#include <ddraw/iddraw_clipper.hpp>
#include <ddraw/iddraw_surface7.hpp>

#include <ddraw/iddraw7.hpp>

#include <cstdlib>
#include <cstring>

//////////////////////////////////////////////////////////////////////////

DDrawImplementPointerTables(LPDIRECTDRAWCLIPPER, CDirectDrawClipper, 128);

#if DDRAW_PROXY
CDirectDrawClipper::CDirectDrawClipper(LPDIRECTDRAWCLIPPER lpDDClipper)
#else
CDirectDrawClipper::CDirectDrawClipper(CDirectDraw7* directDraw)
#endif // DDRAW_PROXY
{
	DDrawInterfaceConstructorProlog(IDirectDrawClipper);

#if DDRAW_PROXY
	m_iddrawClipper = lpDDClipper;
#else
	m_hWnd = NULL;
	m_lpClipList = NULL;
	m_dwClipListSize = 0;
	m_bChanged = FALSE;

	initializeInternal(reinterpret_cast<LPDIRECTDRAW>(directDraw), 0);
#endif // DDRAW_PROXY
}

CDirectDrawClipper::~CDirectDrawClipper()
{
	DDrawTypeIDestructorProlog(IDirectDrawClipper);

#if DDRAW_PROXY

#else
	if (m_lpClipList != NULL)
	{
		std::free(m_lpClipList);
		m_lpClipList = NULL;
	}
#endif // DDRAW_PROXY
}

HRESULT CDirectDrawClipper::initializeInternal(LPDIRECTDRAW lpDD, DWORD dwFlags)
{
	HRESULT hResult;

#if DDRAW_PROXY
	hResult = DDERR_UNSUPPORTED;
#else
	(void)lpDD;
	(void)dwFlags;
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

	HRESULT hResult = DD_OK;

#if DDRAW_PROXY
	hResult = DDrawCallMethod(GetClipList)(lpRect, lpClipList, lpdwSize);
#else
	// Precompute the required size for the hWnd case (region data).
	DWORD dwHWndSize = 0;
	HRGN hRgnPre = NULL;
	if (m_lpClipList == NULL && m_hWnd != NULL)
	{
		RECT rcWindow;
		::GetClientRect(m_hWnd, &rcWindow);
		POINT ptOrigin = {0, 0};
		::ClientToScreen(m_hWnd, &ptOrigin);
		RECT rcScreen = rcWindow;
		::OffsetRect(&rcScreen, ptOrigin.x, ptOrigin.y);

		hRgnPre = ::CreateRectRgn(rcScreen.left, rcScreen.top, rcScreen.right, rcScreen.bottom);

		HWND hChild = ::GetWindow(m_hWnd, GW_CHILD);
		while (hChild != NULL)
		{
			if (::IsWindowVisible(hChild))
			{
				RECT rcChild;
				::GetWindowRect(hChild, &rcChild);
				RECT rcIntersect;
				if (::IntersectRect(&rcIntersect, &rcChild, &rcScreen))
				{
					HRGN hChildRgn = ::CreateRectRgn(rcIntersect.left, rcIntersect.top,
						rcIntersect.right, rcIntersect.bottom);
					::CombineRgn(hRgnPre, hRgnPre, hChildRgn, RGN_DIFF);
					::DeleteObject(hChildRgn);
				}
			}
			hChild = ::GetWindow(hChild, GW_HWNDNEXT);
		}

		dwHWndSize = ::GetRegionData(hRgnPre, 0, NULL);
	}

	DWORD dwRequiredSize = 0;
	if (m_lpClipList != NULL)
		dwRequiredSize = m_dwClipListSize;
	else if (m_hWnd != NULL)
		dwRequiredSize = dwHWndSize;

	if (lpdwSize == NULL)
	{
		hResult = DDERR_INVALIDPARAMS;
	}
	else if (lpClipList == NULL)
	{
		*lpdwSize = dwRequiredSize;
		if (hRgnPre != NULL) ::DeleteObject(hRgnPre);
		hResult = DD_OK;
	}
	else if (*lpdwSize < dwRequiredSize)
	{
		*lpdwSize = dwRequiredSize;
		if (hRgnPre != NULL) ::DeleteObject(hRgnPre);
		hResult = DDERR_INVALIDPARAMS;
	}
	else
	{
		if (m_lpClipList != NULL)
		{
			std::memcpy(lpClipList, m_lpClipList, m_dwClipListSize);
		}
		else if (m_hWnd != NULL)
		{
			if (hRgnPre != NULL && dwHWndSize > 0 && dwHWndSize <= *lpdwSize)
				::GetRegionData(hRgnPre, dwHWndSize, lpClipList);
			else if (dwHWndSize == 0)
			{
				lpClipList->rdh.dwSize = sizeof(RGNDATAHEADER);
				lpClipList->rdh.iType = RDH_RECTANGLES;
				lpClipList->rdh.nCount = 0;
				lpClipList->rdh.nRgnSize = 0;
				::SetRectEmpty(&lpClipList->rdh.rcBound);
			}
			else
			{
				*lpdwSize = dwHWndSize;
				hResult = DDERR_INVALIDPARAMS;
			}
		}
		else
		{
			lpClipList->rdh.dwSize = sizeof(RGNDATAHEADER);
			lpClipList->rdh.iType = RDH_RECTANGLES;
			lpClipList->rdh.nCount = 0;
			lpClipList->rdh.nRgnSize = 0;
			::SetRectEmpty(&lpClipList->rdh.rcBound);
		}

		if (hRgnPre != NULL) ::DeleteObject(hRgnPre);

		// Intersect with lpRect if provided.
		if (lpRect != NULL && lpClipList->rdh.nCount > 0)
		{
			RECT* pRects = reinterpret_cast<RECT*>(lpClipList->Buffer);
			DWORD dwNewCount = 0;
			for (DWORD i = 0; i < lpClipList->rdh.nCount; i++)
			{
				RECT rcIntersect;
				if (::IntersectRect(&rcIntersect, &pRects[i], lpRect))
					pRects[dwNewCount++] = rcIntersect;
			}
			lpClipList->rdh.nCount = dwNewCount;
			if (dwNewCount > 0)
			{
				RECT rcBound = pRects[0];
				for (DWORD i = 1; i < dwNewCount; i++)
					::UnionRect(&rcBound, &rcBound, &pRects[i]);
				lpClipList->rdh.rcBound = rcBound;
			}
			else
				::SetRectEmpty(&lpClipList->rdh.rcBound);
		}

		m_bChanged = FALSE;
		if (hResult != DDERR_INVALIDPARAMS)
		{
			*lpdwSize = dwRequiredSize;
			hResult = DD_OK;
		}
	}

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
	if (lpbChanged != NULL)
	{
		*lpbChanged = m_bChanged ? TRUE : FALSE;
		m_bChanged = FALSE;
		hResult = DD_OK;
	} else hResult = DDERR_INVALIDPARAMS;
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
	if (lpClipList == NULL)
	{
		if (m_lpClipList != NULL)
		{
			std::free(m_lpClipList);
			m_lpClipList = NULL;
		}
		m_dwClipListSize = 0;
		m_bChanged = TRUE;
		hResult = DD_OK;
	}
	else
	{
		DWORD dwSize = lpClipList->rdh.dwSize + lpClipList->rdh.nCount * sizeof(RECT);

		if (m_lpClipList != NULL)
		{
			std::free(m_lpClipList);
			m_lpClipList = NULL;
		}

		m_lpClipList = (LPRGNDATA)std::malloc(dwSize);
		if (m_lpClipList == NULL)
		{
			hResult = DDERR_OUTOFMEMORY;
		}
		else
		{
			std::memcpy(m_lpClipList, lpClipList, dwSize);
			m_dwClipListSize = dwSize;
			m_bChanged = TRUE;
			hResult = DD_OK;
		}
	}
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
	m_bChanged = TRUE;

	// If a clip list was previously set explicitly, keep it; otherwise generate
	// a single-rectangle list from the window on demand in GetClipList.
	if (m_lpClipList != NULL)
	{
		std::free(m_lpClipList);
		m_lpClipList = NULL;
		m_dwClipListSize = 0;
	}

	hResult = DD_OK;
#endif // DDRAW_PROXY

	DDrawMethodEpilog(hResult);
}
