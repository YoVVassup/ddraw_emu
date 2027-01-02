#include <ddraw/iddraw_clipper.hpp>
#include <ddraw/iddraw_surface7.hpp>

#include <ddraw/iddraw7.hpp>

#include <cstdlib>
#include <cstring>

//////////////////////////////////////////////////////////////////////////

DDrawImplementPointerTables(LPDIRECTDRAWCLIPPER, CDirectDrawClipper, 128);

static void setLastWindowClipRegion(HRGN& hTarget, HRGN hSource);

#if !DDRAW_PROXY
static volatile LONG g_failGetClipList = 0;
static volatile LONG g_badClipListCount = 0;

extern "C" void STDCALL DDrawEmuTestSetFailGetClipList(BOOL enable)
{
	g_failGetClipList = enable ? 1 : 0;
}

extern "C" void STDCALL DDrawEmuTestSetBadClipListCount(BOOL enable)
{
	g_badClipListCount = enable ? 1 : 0;
}
#else
extern "C" void STDCALL DDrawEmuTestSetFailGetClipList(BOOL enable)
{
	(void)enable;
}

extern "C" void STDCALL DDrawEmuTestSetBadClipListCount(BOOL enable)
{
	(void)enable;
}
#endif // !DDRAW_PROXY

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
	std::memset(&m_windowPlacement, 0, sizeof(m_windowPlacement));
	m_bWindowPlacementValid = FALSE;
	m_hLastWindowClipRgn = NULL;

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
	setLastWindowClipRegion(m_hLastWindowClipRgn, NULL);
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

static void subtractWindowFromRegion(HRGN hRgn, HWND hWnd)
{
	RECT rcWindow = {0};
	if (!::GetWindowRect(hWnd, &rcWindow))
		return;

	HRGN hWindowRgn = ::CreateRectRgn(rcWindow.left, rcWindow.top, rcWindow.right, rcWindow.bottom);
	if (hWindowRgn != NULL)
	{
		::CombineRgn(hRgn, hRgn, hWindowRgn, RGN_DIFF);
		::DeleteObject(hWindowRgn);
	}
}

struct TopLevelClipContext
{
	HWND hRoot;
	HRGN hRgn;
};

static void subtractTopLevelWindowFromRegion(HWND hWnd, TopLevelClipContext* context)
{
	if (!::IsWindowVisible(hWnd) || ::IsIconic(hWnd))
		return;

	// Transparent windows do not obscure lower windows. This skips our own
	// render overlay, which is layered and has WS_EX_TRANSPARENT.
	const LONG_PTR exStyle = ::GetWindowLongPtrA(hWnd, GWL_EXSTYLE);
	if ((exStyle & WS_EX_TRANSPARENT) != 0)
		return;

	RECT rcWindow = {0};
	if (!::GetWindowRect(hWnd, &rcWindow))
		return;

	HRGN hWindowRgn = ::CreateRectRgn(0, 0, 0, 0);
	if (hWindowRgn == NULL)
		return;

	if (::GetWindowRgn(hWnd, hWindowRgn) != ERROR)
	{
		::OffsetRgn(hWindowRgn, rcWindow.left, rcWindow.top);
	}
	else
	{
		::SetRectRgn(hWindowRgn, rcWindow.left, rcWindow.top, rcWindow.right, rcWindow.bottom);
	}

	::CombineRgn(context->hRgn, context->hRgn, hWindowRgn, RGN_DIFF);
	::DeleteObject(hWindowRgn);
}

static HRGN createWindowClipRegion(HWND hWnd)
{
	RECT rcClient = {0};
	::GetClientRect(hWnd, &rcClient);
	POINT ptClient = {0, 0};
	::ClientToScreen(hWnd, &ptClient);
	::OffsetRect(&rcClient, ptClient.x, ptClient.y);

	HRGN hRgn = ::CreateRectRgn(rcClient.left, rcClient.top, rcClient.right, rcClient.bottom);
	if (hRgn == NULL)
		return NULL;

	// Clip to the virtual screen, like DDrawCompat and real DirectDraw.
	const int virtualLeft = ::GetSystemMetrics(SM_XVIRTUALSCREEN);
	const int virtualTop = ::GetSystemMetrics(SM_YVIRTUALSCREEN);
	const int virtualWidth = ::GetSystemMetrics(SM_CXVIRTUALSCREEN);
	const int virtualHeight = ::GetSystemMetrics(SM_CYVIRTUALSCREEN);
	HRGN hScreenRgn = ::CreateRectRgn(virtualLeft, virtualTop,
		virtualLeft + virtualWidth, virtualTop + virtualHeight);
	if (hScreenRgn != NULL)
	{
		::CombineRgn(hRgn, hRgn, hScreenRgn, RGN_AND);
		::DeleteObject(hScreenRgn);
	}

	// Exclude opaque top-level windows in front of the clipper window.
	TopLevelClipContext context;
	context.hRoot = ::GetAncestor(hWnd, GA_ROOT);
	context.hRgn = hRgn;
	if (context.hRoot != NULL)
	{
		for (HWND hEnum = ::GetTopWindow(NULL);
			(hEnum != NULL) && (hEnum != context.hRoot);
			hEnum = ::GetWindow(hEnum, GW_HWNDNEXT))
		{
			subtractTopLevelWindowFromRegion(hEnum, &context);
		}
	}

	return hRgn;
}

static HRGN createWindowClipListRegion(HWND hWnd)
{
	HRGN hRgn = createWindowClipRegion(hWnd);
	if (hRgn == NULL)
		return NULL;

	// DirectDraw clips to the visible part of the window client area (in screen
	// coordinates), excluding visible child windows.
	HWND hChild = ::GetWindow(hWnd, GW_CHILD);
	while (hChild != NULL)
	{
		if (::IsWindowVisible(hChild))
			subtractWindowFromRegion(hRgn, hChild);
		hChild = ::GetWindow(hChild, GW_HWNDNEXT);
	}
	return hRgn;
}

static void setLastWindowClipRegion(HRGN& hTarget, HRGN hSource)
{
	if (hTarget != NULL)
		::DeleteObject(hTarget);
	hTarget = NULL;

	if (hSource == NULL)
		return;

	HRGN hCopy = ::CreateRectRgn(0, 0, 0, 0);
	if (hCopy == NULL)
		return;
	if (::CombineRgn(hCopy, hSource, NULL, RGN_COPY) == ERROR)
	{
		::DeleteObject(hCopy);
		return;
	}
	hTarget = hCopy;
}

static BOOL getWindowPlacement(HWND hWnd, WINDOWPLACEMENT* placement)
{
	std::memset(placement, 0, sizeof(WINDOWPLACEMENT));
	placement->length = sizeof(WINDOWPLACEMENT);
	return (hWnd != NULL) && (::GetWindowPlacement(hWnd, placement) != FALSE);
}

HRESULT STDCALL CDirectDrawClipper::GetClipList(LPRECT lpRect, LPRGNDATA lpClipList, LPDWORD lpdwSize)
{
	DDrawMethodProlog(lpRect, lpClipList, lpdwSize);

	DDrawDebugLogObject(lpRect);

	HRESULT hResult = DD_OK;

#if !DDRAW_PROXY
	if (g_failGetClipList)
	{
		hResult = DDERR_GENERIC;
		DDrawMethodEpilog(hResult);
		return hResult;
	}
#endif // !DDRAW_PROXY

#if DDRAW_PROXY
	hResult = DDrawCallMethod(GetClipList)(lpRect, lpClipList, lpdwSize);
#else
	DWORD dwRequiredSize = 0;
	HRGN hRgn = NULL;

	if (m_lpClipList != NULL)
	{
		dwRequiredSize = m_dwClipListSize;
	}
	else if (m_hWnd != NULL)
	{
		hRgn = createWindowClipListRegion(m_hWnd);

		// An empty region is returned as a clip list with a single empty rectangle:
		// DirectDraw does not accept a clip list with 0 rectangles, and the empty
		// rectangle clips away the whole blit. The buffer must hold the header and
		// one rectangle (sizeof(RGNDATA) is smaller).
		dwRequiredSize = (hRgn != NULL) ? ::GetRegionData(hRgn, 0, NULL) : 0;
		if (dwRequiredSize < (sizeof(RGNDATAHEADER) + sizeof(RECT)))
			dwRequiredSize = sizeof(RGNDATAHEADER) + sizeof(RECT);
	}

	if (lpdwSize == NULL)
	{
		hResult = DDERR_INVALIDPARAMS;
	}
	else if ((m_lpClipList == NULL) && (m_hWnd == NULL))
	{
		hResult = DDERR_NOCLIPLIST;
	}
	else if (lpClipList == NULL)
	{
		*lpdwSize = dwRequiredSize;
		hResult = DD_OK;
	}
	else if (*lpdwSize < dwRequiredSize)
	{
		*lpdwSize = dwRequiredSize;
		hResult = DDERR_REGIONTOOSMALL;
	}
	else
	{
		if (m_lpClipList != NULL)
		{
			std::memcpy(lpClipList, m_lpClipList, m_dwClipListSize);
		}
		else if (m_hWnd != NULL)
		{
			std::memset(lpClipList, 0, dwRequiredSize);
			if (hRgn != NULL)
				::GetRegionData(hRgn, dwRequiredSize, lpClipList);
			if (lpClipList->rdh.nCount == 0)
			{
				lpClipList->rdh.dwSize = sizeof(RGNDATAHEADER);
				lpClipList->rdh.iType = RDH_RECTANGLES;
				lpClipList->rdh.nCount = 1;
				lpClipList->rdh.nRgnSize = 0;
				::SetRectEmpty(&lpClipList->rdh.rcBound);
				RECT* pRects = reinterpret_cast<RECT*>(lpClipList->Buffer);
				::SetRectEmpty(&pRects[0]);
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
			{
				::SetRectEmpty(&lpClipList->rdh.rcBound);
				if ((m_lpClipList == NULL) && (m_hWnd != NULL))
				{
					::SetRectEmpty(&pRects[0]);
					lpClipList->rdh.nCount = 1;
				}
			}
		}

		if ((m_hWnd != NULL) && (m_lpClipList == NULL))
		{
			setLastWindowClipRegion(m_hLastWindowClipRgn, hRgn);

			WINDOWPLACEMENT placement;
			if (getWindowPlacement(m_hWnd, &placement))
			{
				m_windowPlacement = placement;
				m_bWindowPlacementValid = TRUE;
			}
		}

		m_bChanged = FALSE;
		*lpdwSize = dwRequiredSize;
		hResult = DD_OK;
	}

	if (hRgn != NULL)
		::DeleteObject(hRgn);

	if (SUCCEEDED(hResult) && lpClipList != NULL && g_badClipListCount)
		lpClipList->rdh.nCount = 0xFFFFFFFFu;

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
	if (lphWnd == NULL)
	{
		hResult = DDERR_INVALIDPARAMS;
	}
	else if (m_hWnd == NULL)
	{
		hResult = DDERR_NOHWND;
	}
	else
	{
		*lphWnd = m_hWnd;
		hResult = DD_OK;
	}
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
		if ((m_hWnd != NULL) && (m_lpClipList == NULL))
		{
			if (m_bWindowPlacementValid)
			{
				WINDOWPLACEMENT placement;
				if (getWindowPlacement(m_hWnd, &placement) &&
					(std::memcmp(&placement, &m_windowPlacement, sizeof(WINDOWPLACEMENT)) != 0))
				{
					m_windowPlacement = placement;
					m_bChanged = TRUE;
				}
			}

			HRGN hRgn = createWindowClipListRegion(m_hWnd);
			if (hRgn != NULL)
			{
				const BOOL regionChanged = (m_hLastWindowClipRgn == NULL) ||
					(::EqualRgn(m_hLastWindowClipRgn, hRgn) == FALSE);
				if (regionChanged)
				{
					m_bChanged = TRUE;
					setLastWindowClipRegion(m_hLastWindowClipRgn, hRgn);
				}
				::DeleteObject(hRgn);
			}
		}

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
	if (dwFlags != 0)
	{
		hResult = DDERR_INVALIDPARAMS;
	}
	else if (m_hWnd != NULL)
	{
		hResult = DDERR_CLIPPERISUSINGHWND;
	}
	else if (lpClipList == NULL)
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
		const DWORD dwMaxRects = (0xFFFFFFFFu - sizeof(RGNDATAHEADER)) / sizeof(RECT);
		if ((lpClipList->rdh.dwSize != sizeof(RGNDATAHEADER)) ||
			(lpClipList->rdh.iType != RDH_RECTANGLES) ||
			(lpClipList->rdh.nCount > dwMaxRects) ||
			(lpClipList->rdh.nRgnSize != lpClipList->rdh.nCount * sizeof(RECT)))
		{
			hResult = DDERR_INVALIDCLIPLIST;
			DDrawMethodEpilog(hResult);
			return hResult;
		}

		DWORD dwSize = sizeof(RGNDATAHEADER) + lpClipList->rdh.nCount * sizeof(RECT);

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
	if (dwFlags != 0)
	{
		hResult = DDERR_INVALIDPARAMS;
	}
	else
	{
		m_hWnd = hWnd;
		m_bChanged = TRUE;
		m_bWindowPlacementValid = getWindowPlacement(hWnd, &m_windowPlacement) ? TRUE : FALSE;
		setLastWindowClipRegion(m_hLastWindowClipRgn, NULL);

		// If a clip list was previously set explicitly, keep it; otherwise generate
		// a single-rectangle list from the window on demand in GetClipList.
		if (m_lpClipList != NULL)
		{
			std::free(m_lpClipList);
			m_lpClipList = NULL;
			m_dwClipListSize = 0;
		}

		hResult = DD_OK;
	}
#endif // DDRAW_PROXY

	DDrawMethodEpilog(hResult);
}
