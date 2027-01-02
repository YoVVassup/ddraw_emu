#pragma once

#include <ddraw/iddraw_base.hpp>
#include <dxemu/dxemu_interface_wrapper.hpp>

// http://msdn.microsoft.com/en-us/library/windows/desktop/gg426132%28v=vs.85%29.aspx

class CDirectDraw7;

class CDirectDrawClipper : DDrawIntefaceInheritance2(DirectDrawClipper)
{
public:
#if DDRAW_PROXY
	CDirectDrawClipper(LPDIRECTDRAWCLIPPER lpDDClipper);
#else
	CDirectDrawClipper(CDirectDraw7* directDraw);
#endif // DDRAW_PROXY

	virtual ~CDirectDrawClipper(Void);

	/*** IUnknown methods ***/
	HRESULT STDCALL QueryInterface(REFIID riid, LPVOID FAR * ppvObj);
	ULONG STDCALL AddRef(Void);
	ULONG STDCALL Release(Void);

	/*** IDirectDrawClipper methods ***/
	HRESULT STDCALL GetClipList(LPRECT lpRect, LPRGNDATA lpClipList, LPDWORD lpdwSize);
	HRESULT STDCALL GetHWnd(HWND FAR *lphWnd);
	HRESULT STDCALL Initialize(LPDIRECTDRAW lpDD, DWORD dwFlags);
	HRESULT STDCALL IsClipListChanged(BOOL FAR *lpbChanged);
	HRESULT STDCALL SetClipList(LPRGNDATA lpClipList, DWORD dwFlags);
	HRESULT STDCALL SetHWnd(DWORD dwFlags, HWND hWnd);

	//////////////////////////////////////////////////////////////////////////

#if DDRAW_PROXY
	LPDIRECTDRAWCLIPPER FAR getOriginalInterface() {return m_iddrawClipper;}
#endif // DDRAW_PROXY

	HRESULT initializeInternal(LPDIRECTDRAW lpDD, DWORD dwFlags);

#if !DDRAW_PROXY
	Bool isWindowClipper() const { return (m_hWnd != NULL) && (m_lpClipList == NULL); }
#endif // !DDRAW_PROXY

	DDrawDeclarePointerTables(LPDIRECTDRAWCLIPPER);

private:
#if DDRAW_PROXY
	LPDIRECTDRAWCLIPPER FAR m_iddrawClipper;
#else
	HWND m_hWnd;
	LPRGNDATA m_lpClipList;
	DWORD m_dwClipListSize;
	BOOL m_bChanged;
	WINDOWPLACEMENT m_windowPlacement;
	BOOL m_bWindowPlacementValid;
	HRGN m_hLastWindowClipRgn;
#endif // DDRAW_PROXY
};