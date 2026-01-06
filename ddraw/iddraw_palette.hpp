#pragma once

#include <ddraw/iddraw_base.hpp>
#include <dxemu/dxemu_interface_wrapper.hpp>

// http://msdn.microsoft.com/en-us/library/windows/desktop/gg426132%28v=vs.85%29.aspx

class CDirectDraw7;
class CDirectDrawSurface7;

class CDirectDrawPalette : DDrawIntefaceInheritance2(DirectDrawPalette)
{
public:
#if DDRAW_PROXY
	CDirectDrawPalette(LPDIRECTDRAWPALETTE lpDDPalette, CDDrawBaseClass* parentObject = NULL);
#else
	CDirectDrawPalette(CDirectDraw7* directDraw, DWORD dwCaps, LPPALETTEENTRY lpEntries, CDDrawBaseClass* parentObject = NULL);
#endif // DDRAW_PROXY

	virtual ~CDirectDrawPalette(Void);

	/*** IUnknown methods ***/
	HRESULT STDCALL QueryInterface(REFIID riid, LPVOID FAR * ppvObj);
	ULONG STDCALL AddRef(Void);
	ULONG STDCALL Release(Void);

	/*** IDirectDrawPalette methods ***/
	HRESULT STDCALL GetCaps(LPDWORD lpdwCaps);
	HRESULT STDCALL GetEntries(DWORD dwFlags, DWORD dwBase, DWORD dwNumEntries, LPPALETTEENTRY lpEntries);
	HRESULT STDCALL Initialize(LPDIRECTDRAW lpDD, DWORD dwFlags, LPPALETTEENTRY lpDDColorTable);
	HRESULT STDCALL SetEntries(DWORD dwFlags, DWORD dwStartingEntry, DWORD dwCount, LPPALETTEENTRY lpEntries);

	//////////////////////////////////////////////////////////////////////////

#if DDRAW_PROXY
	LPDIRECTDRAWPALETTE FAR getOriginalInterface() {return m_iddrawPalette;}
#endif // DDRAW_PROXY

	HRESULT initializeInternal(LPDIRECTDRAW lpDD, DWORD dwFlags, LPPALETTEENTRY lpDDColorTable);
	CDirectDrawPalette* FAR getInterfacePointer() {return this;} // there are no parents!

	DDrawDeclarePointerTables(LPDIRECTDRAWPALETTE);

private:
#if DDRAW_PROXY
	LPDIRECTDRAWPALETTE FAR m_iddrawPalette;
#else
	CDirectDraw7* m_directDraw;
	CDirectDrawSurface7* m_surface;

	DWORD m_dwCaps;
	LPPALETTEENTRY m_lpEntries;
	DWORD dwEntryCount;

	#if DDRAW_OPENGL
		GLuint m_glTextureId;
	#endif // DDRAW_OPENGL

#endif // DDRAW_PROXY

	CDDrawBaseClass* m_parentObject;
	/*volatile*/ Void* m_sourceAddress;

	friend class CDirectDrawSurface7;
};