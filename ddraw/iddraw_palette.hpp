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
	CDirectDrawPalette(LPDIRECTDRAWPALETTE lpDDPalette);
#else
	CDirectDrawPalette(CDirectDraw7* directDraw, DWORD dwCaps, LPPALETTEENTRY lpEntries);
#endif // DDRAW_PROXY

	virtual ~CDirectDrawPalette(Void);

	/*** IUnknown methods ***/
	HRESULT STDCALL QueryInterface(REFIID riid, LPVOID FAR * ppvObj);
	ULONG STDCALL AddRef(Void);
	ULONG STDCALL Release(Void);

	/*** IDirectDrawPalette methods ***/
	HRESULT STDCALL GetCaps(LPDWORD lpdwCaps);
	HRESULT STDCALL GetEntries(DWORD dwFlags, DWORD dwBase, DWORD dwNumEntries, LPPALETTEENTRY lpEntries);

	// Accessors for the D3D9 render path.
#if !DDRAW_PROXY
	LPPALETTEENTRY getEntriesPointer() const { return m_lpEntries; }
	DWORD getEntryCount() const { return dwEntryCount; }
#endif // !DDRAW_PROXY
	HRESULT STDCALL Initialize(LPDIRECTDRAW lpDD, DWORD dwFlags, LPPALETTEENTRY lpDDColorTable);
	HRESULT STDCALL SetEntries(DWORD dwFlags, DWORD dwStartingEntry, DWORD dwCount, LPPALETTEENTRY lpEntries);

	//////////////////////////////////////////////////////////////////////////

#if DDRAW_PROXY
	LPDIRECTDRAWPALETTE FAR getOriginalInterface() {return m_iddrawPalette;}
#endif // DDRAW_PROXY

	HRESULT initializeInternal(LPDIRECTDRAW lpDD, DWORD dwFlags, LPPALETTEENTRY lpDDColorTable);

	DDrawDeclarePointerTables(LPDIRECTDRAWPALETTE);

private:
#if DDRAW_PROXY
	LPDIRECTDRAWPALETTE FAR m_iddrawPalette;
#else
	CDirectDraw7* m_directDraw;
	volatile LONG m_primaryAttachmentCount;

	void addAttachment(BOOL primary);
	void removeAttachment(BOOL primary);

	DWORD m_dwCaps;
	LPPALETTEENTRY m_lpEntries;
	DWORD dwEntryCount;

	#if DDRAW_OPENGL
		GLuint m_glTextureId;
	#endif // DDRAW_OPENGL

#endif // DDRAW_PROXY

	friend class CDirectDrawSurface7;
};