#include <ddraw/iddraw_palette.hpp>
#include <ddraw/iddraw_surface7.hpp>

#include <ddraw/iddraw7.hpp>

//////////////////////////////////////////////////////////////////////////

DDrawImplementPointerTables(LPDIRECTDRAWPALETTE, CDirectDrawPalette, 128);

#if DDRAW_PROXY
CDirectDrawPalette::CDirectDrawPalette(LPDIRECTDRAWPALETTE lpDDPalette)
#else
CDirectDrawPalette::CDirectDrawPalette(CDirectDraw7* directDraw, DWORD dwCaps, LPPALETTEENTRY lpEntries)
#endif // DDRAW_PROXY
{
	DDrawInterfaceConstructorProlog(IDirectDrawPalette);

#if DDRAW_PROXY
	m_iddrawPalette = lpDDPalette;
#else
	m_directDraw = NULL;
	m_primaryAttachmentCount = 0;
	m_dwCaps = dwCaps;
	m_lpEntries = NULL;
	dwEntryCount = 0;

	#if DDRAW_OPENGL
		m_glTextureId = 0;
	#endif // DDRAW_OPENGL

	initializeInternal(reinterpret_cast<LPDIRECTDRAW>(directDraw), 0, lpEntries);
#endif // DDRAW_PROXY
}

CDirectDrawPalette::~CDirectDrawPalette()
{
	DDrawTypeIDestructorProlog(IDirectDrawPalette);

#if DDRAW_PROXY

#else
	delete[] m_lpEntries;
	m_lpEntries = NULL;

	if (m_directDraw != NULL)
	{
#if DDRAW_OPENGL
		m_directDraw->acquireRenderDevice();

		if (m_glTextureId != 0)
			glDeleteTextures(1, &m_glTextureId); DDrawGLCheckError();

		m_directDraw->releaseRenderDevice();
#endif // DDRAW_OPENGL

		if (!m_directDraw->isDestroying())
			m_directDraw->decreaseReference();
		m_directDraw = NULL;
	}

#endif // DDRAW_PROXY
}

HRESULT CDirectDrawPalette::initializeInternal(LPDIRECTDRAW lpDD, DWORD dwFlags, LPPALETTEENTRY lpDDColorTable)
{
	HRESULT hResult;

#if DDRAW_PROXY
	hResult = DDERR_UNSUPPORTED;
#else

	if (m_directDraw != NULL)
	{
		if (!m_directDraw->isDestroying())
			m_directDraw->decreaseReference();
		m_directDraw = NULL;
	}

	if (lpDD != NULL)
	{
		m_directDraw = reinterpret_cast<CDirectDraw7*>(lpDD);
		m_directDraw->increaseReference();

		assert((m_dwCaps & DDPCAPS_8BITENTRIES) != DDPCAPS_8BITENTRIES);
		assert((m_dwCaps & DDPCAPS_8BIT) == DDPCAPS_8BIT);

		if ((m_dwCaps & DDPCAPS_8BIT) == DDPCAPS_8BIT)
			dwEntryCount = 256;
		else if ((m_dwCaps & DDPCAPS_4BIT) == DDPCAPS_4BIT)
			dwEntryCount = 16;
		else if ((m_dwCaps & DDPCAPS_2BIT) == DDPCAPS_2BIT)
			dwEntryCount = 4;
		else if ((m_dwCaps & DDPCAPS_1BIT) == DDPCAPS_1BIT)
			dwEntryCount = 2;
		else dwEntryCount = 0;

		assert(dwEntryCount != 0);

		m_lpEntries = new PALETTEENTRY[dwEntryCount];

		if ((m_dwCaps & DDPCAPS_INITIALIZE) == DDPCAPS_INITIALIZE)
		{
			Utils::copyMemory(m_lpEntries, lpDDColorTable, (dwEntryCount * sizeof(PALETTEENTRY)));

			if ((m_dwCaps & DDPCAPS_ALLOW256) != DDPCAPS_ALLOW256)
			{
				// http://www.yaldex.com/games-programming/0672323699_ch06lev1sec5.html

				// black
				LPPALETTEENTRY pFirstEntry = m_lpEntries;
				pFirstEntry->peRed = 0;
				pFirstEntry->peGreen = 0;
				pFirstEntry->peBlue = 0;

				// white
				LPPALETTEENTRY pLastEntry = m_lpEntries + (dwEntryCount - 1);
				pLastEntry->peRed = 255;
				pLastEntry->peGreen = 255;
				pLastEntry->peBlue = 255;
			}
		}
		else
		{
			//Utils::eraseMemory(m_lpEntries, (dwEntryCount * sizeof(PALETTEENTRY)));

			for (Int32u i = 0; i < 256; i++)
			{
				LPPALETTEENTRY lpEntry = &m_lpEntries[i];
				lpEntry->peRed = BYTE(((i >> 5) & 0x07) * 255 / 7);
				lpEntry->peGreen = BYTE(((i >> 2) & 0x07) * 255 / 7);
				lpEntry->peBlue = BYTE(((i >> 0) & 0x03) * 255 / 3);
				lpEntry->peFlags = BYTE(0);
			}
		}

		m_directDraw->initializeWindow();
#if DDRAW_OPENGL
		m_directDraw->acquireRenderDevice();

		//*glEnable(GL_TEXTURE_2D); DDrawGLCheckError();
		glGenTextures(1, &m_glTextureId); DDrawGLCheckError();
		assert(m_glTextureId != 0);

		glBindTexture(GL_TEXTURE_2D, m_glTextureId); DDrawGLCheckError();

		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST); DDrawGLCheckError();
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST); DDrawGLCheckError();

		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); DDrawGLCheckError();
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE); DDrawGLCheckError();

		GLvoid* textureData = NULL;
		unsigned char* rgbData = NULL;
		if ((m_dwCaps & DDPCAPS_INITIALIZE) == DDPCAPS_INITIALIZE)
		{
			glPixelStorei(GL_UNPACK_ALIGNMENT, 1); DDrawGLCheckError();

			rgbData = new unsigned char[dwEntryCount * 3];
			for (Int32u i = 0; i < dwEntryCount; i++)
			{
				rgbData[i * 3 + 0] = m_lpEntries[i].peRed;
				rgbData[i * 3 + 1] = m_lpEntries[i].peGreen;
				rgbData[i * 3 + 2] = m_lpEntries[i].peBlue;
			}
			textureData = rgbData;
		}

		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, dwEntryCount, 1, 0, GL_RGB, GL_UNSIGNED_BYTE, textureData); DDrawGLCheckError();

		delete[] rgbData;

		glBindTexture(GL_TEXTURE_2D, 0); DDrawGLCheckError();

		m_directDraw->releaseRenderDevice();
#endif // DDRAW_OPENGL

		hResult = DD_OK;
	} else hResult = DDERR_INVALIDPARAMS;

#endif // DDRAW_PROXY

	return hResult;
}

HRESULT STDCALL CDirectDrawPalette::QueryInterface(REFIID riid, LPVOID FAR * ppvObj)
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

ULONG STDCALL CDirectDrawPalette::AddRef(Void)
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

ULONG STDCALL CDirectDrawPalette::Release(Void)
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

HRESULT STDCALL CDirectDrawPalette::GetCaps(LPDWORD lpdwCaps)
{
	DDrawMethodProlog(lpdwCaps);

	HRESULT hResult;

#if DDRAW_PROXY
	hResult = DDrawCallMethod(GetCaps)(lpdwCaps);
#else
	if (lpdwCaps != NULL)
	{
		*lpdwCaps = m_dwCaps;

		if (InterlockedExchangeAdd(&m_primaryAttachmentCount, 0) != 0)
			*lpdwCaps |= DDPCAPS_PRIMARYSURFACE;

		*lpdwCaps |= DDPCAPS_VSYNC;

		hResult = DD_OK;
	} else hResult = DDERR_INVALIDPARAMS;

#endif // DDRAW_PROXY

	DDrawMethodEpilog(hResult);
}

HRESULT STDCALL CDirectDrawPalette::GetEntries(DWORD dwFlags, DWORD dwBase, DWORD dwNumEntries, LPPALETTEENTRY lpEntries)
{
	DDrawMethodProlog(dwFlags, dwBase, dwNumEntries, lpEntries);
	
	HRESULT hResult;

#if DDRAW_PROXY
	hResult = DDrawCallMethod(GetEntries)(dwFlags, dwBase, dwNumEntries, lpEntries);
#else

	if ((lpEntries != NULL) && (dwBase < dwEntryCount) && ((dwBase + dwNumEntries) <= dwEntryCount))
	{
		DDrawDebugLog("Loading palette entries...");

		Utils::copyMemory(lpEntries, (m_lpEntries + dwBase), (sizeof(PALETTEENTRY) * dwNumEntries));
		hResult = DD_OK;
	} else hResult = DDERR_INVALIDPARAMS;

#endif // DDRAW_PROXY

	DDrawMethodEpilog(hResult);
}

HRESULT STDCALL CDirectDrawPalette::Initialize(LPDIRECTDRAW lpDD, DWORD dwFlags, LPPALETTEENTRY lpDDColorTable)
{
	DDrawMethodProlog(lpDD, dwFlags, lpDDColorTable);

	DDrawDebugLogObject(lpDD);

	HRESULT hResult;

#if DDRAW_PROXY
	hResult = DDrawCallMethod(Initialize)(lpDD, dwFlags, lpDDColorTable);
#else
	CDirectDraw7* directDraw = CDirectDraw7::interfaceCast(reinterpret_cast<LPDIRECTDRAW7>(lpDD));
	hResult = initializeInternal(reinterpret_cast<LPDIRECTDRAW>(directDraw), dwFlags, lpDDColorTable);
#endif // DDRAW_PROXY

	DDrawMethodEpilog(hResult);
}

HRESULT STDCALL CDirectDrawPalette::SetEntries(DWORD dwFlags, DWORD dwStartingEntry, DWORD dwCount, LPPALETTEENTRY lpEntries)
{
	DDrawMethodProlog(dwFlags, dwStartingEntry, dwCount, lpEntries);

	HRESULT hResult;

#if DDRAW_PROXY
	hResult = DDrawCallMethod(SetEntries)(dwFlags, dwStartingEntry, dwCount, lpEntries);
#else

	if ((lpEntries != NULL) && (dwStartingEntry < dwEntryCount) && ((dwStartingEntry + dwCount) <= dwEntryCount))
	{
		if (m_directDraw == NULL)
			hResult = DDERR_SURFACELOST;
		else
		{
			DDrawDebugLog("Saving palette entries...");

			Utils::copyMemory((m_lpEntries + dwStartingEntry), lpEntries, (sizeof(PALETTEENTRY) * dwCount));

			m_directDraw->acquireRenderDevice();

#if DDRAW_OPENGL
			assert(m_glTextureId != 0);
			glBindTexture(GL_TEXTURE_2D, m_glTextureId); DDrawGLCheckError();
			glPixelStorei(GL_UNPACK_ALIGNMENT, 1); DDrawGLCheckError();

			// Batch the changed range instead of re-uploading all entries.
			unsigned char* rgbData = new unsigned char[dwCount * 3];
			for (DWORD i = 0; i < dwCount; i++)
			{
				rgbData[i * 3 + 0] = m_lpEntries[dwStartingEntry + i].peRed;
				rgbData[i * 3 + 1] = m_lpEntries[dwStartingEntry + i].peGreen;
				rgbData[i * 3 + 2] = m_lpEntries[dwStartingEntry + i].peBlue;
			}
			glTexSubImage2D(GL_TEXTURE_2D, 0, dwStartingEntry, 0, dwCount, 1, GL_RGB, GL_UNSIGNED_BYTE, rgbData); DDrawGLCheckError();
			delete[] rgbData;

			glBindTexture(GL_TEXTURE_2D, 0); DDrawGLCheckError();
#endif // DDRAW_OPENGL
			m_directDraw->releaseRenderDevice();

			// D3D9 stores expanded pixels, so surfaces using this palette must be refreshed.
			// GL stores indices and only needs the palette texture update above.
			m_directDraw->markSurfacesUsingPalette(this);

			// Defer presentation: the next Flip, Blt, or renderFrame call will
			// show the updated palette, so animation loops do not present per entry.
			if (m_primaryAttachmentCount > 0)
				m_directDraw->requestRedraw();

			hResult = DD_OK;
		}
	} else hResult = DDERR_INVALIDPARAMS;

#endif // DDRAW_PROXY

	DDrawMethodEpilog(hResult);
}

#if !DDRAW_PROXY
void CDirectDrawPalette::addAttachment(BOOL primary)
{
	if (primary)
		InterlockedIncrement(&m_primaryAttachmentCount);
	increaseReference();
}

void CDirectDrawPalette::removeAttachment(BOOL primary)
{
	if (primary)
		InterlockedDecrement(&m_primaryAttachmentCount);
	decreaseReference();
}
#endif // !DDRAW_PROXY

