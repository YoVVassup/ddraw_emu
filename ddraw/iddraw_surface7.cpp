#include <ddraw/iddraw_surface7.hpp>

#include <cstdlib>

#include <ddraw/iddraw7.hpp>

#include <ddraw/iddraw_surface1.hpp>
#include <ddraw/iddraw_surface2.hpp>
#include <ddraw/iddraw_surface3.hpp>
#include <ddraw/iddraw_surface4.hpp>

#include <ddraw/iddraw_clipper.hpp>
#include <ddraw/iddraw_palette.hpp>
#include <ddraw/iddraw_color_control.hpp>
#include <ddraw/iddraw_gamma_control.hpp>

#include <ddraw/ddraw_shader.hpp>

#include <resource.h>

//////////////////////////////////////////////////////////////////////////

DDrawImplementPointerTables(LPDIRECTDRAWSURFACE7, CDirectDrawSurface7, 128);

namespace
{
	// Holds the clipper's rectangles, or one fallback rectangle on error.
	struct ClipRectList
	{
		LPRGNDATA lpData;
		RECT defaultRect;
		RECT* lpRects;
		DWORD dwCount;

		ClipRectList() : lpData(NULL), lpRects(NULL), dwCount(1)
		{
		}

		~ClipRectList()
		{
			if (lpData != NULL)
				std::free(lpData);
		}

		// An empty list skips drawing. Other failures use the fallback
		// rectangle (fail-open), like the GL path.
		void init(CDirectDrawClipper* clipper, const RECT& fallbackRect,
			INT offsetX = 0, INT offsetY = 0)
		{
			defaultRect = fallbackRect;
			lpRects = &defaultRect;
			if (clipper == NULL)
				return;

			DWORD clipSize = 0;
			if (FAILED(clipper->GetClipList(NULL, NULL, &clipSize)) || (clipSize < sizeof(RGNDATAHEADER)))
				return;

			lpData = (LPRGNDATA)std::malloc(clipSize);
			if (lpData == NULL)
				return;

			DWORD size = clipSize;
			if (FAILED(clipper->GetClipList(NULL, lpData, &size)))
			{
				std::free(lpData);
				lpData = NULL;
				return;
			}

			const DWORD dwMaxRects = (clipSize - sizeof(RGNDATAHEADER)) / sizeof(RECT);
			if (lpData->rdh.nCount > dwMaxRects)
			{
				std::free(lpData);
				lpData = NULL;
				return;
			}

			dwCount = lpData->rdh.nCount;
			lpRects = (RECT*)lpData->Buffer;
			for (DWORD i = 0; i < dwCount; i++)
				::OffsetRect(&lpRects[i], offsetX, offsetY);
		}

	private:
		ClipRectList(const ClipRectList&);
		ClipRectList& operator=(const ClipRectList&);
	};
}

#if !DDRAW_PROXY
static volatile LONG g_failDIBSection = 0;

extern "C" void STDCALL DDrawEmuTestSetFailDIBSection(BOOL enable)
{
	g_failDIBSection = enable ? 1 : 0;
}

extern "C" void STDCALL DDrawEmuTestDetachSurfacePixels(LPDIRECTDRAWSURFACE7 lpSurface)
{
	CDirectDrawSurface7* surface = CDirectDrawSurface7::interfaceCast(lpSurface);
	if (surface != NULL)
		surface->DDrawEmuTestDetachPixels();
}
#else
extern "C" void STDCALL DDrawEmuTestSetFailDIBSection(BOOL enable)
{
	(void)enable;
}

extern "C" void STDCALL DDrawEmuTestDetachSurfacePixels(LPDIRECTDRAWSURFACE7 lpSurface)
{
	(void)lpSurface;
}
#endif // !DDRAW_PROXY

static void logSurfaceInfo(const char* label, CDirectDrawSurface7* surface)
{
#if DDRAW_PROXY
	(void)label;
	(void)surface;
#else
	if ((surface == NULL) || !DxEmu::isDebugEnabled()) return;
	DxEmu::debugLog("DirectDraw", "\t%s[%s; this=0x%p; %ux%u; %u bpp; raw=0x%p]",
		label, surface->getInstanceName(), static_cast<void*>(surface),
		surface->getWidth(), surface->getHeight(), surface->getBpp(), surface->getPixels());
#endif
}

#if DDRAW_PROXY
CDirectDrawSurface7::CDirectDrawSurface7(LPDIRECTDRAWSURFACE7 lpDDSurface, CDDrawBaseClass* parentObject)
#else
CDirectDrawSurface7::CDirectDrawSurface7(CDirectDraw7* directDraw, LPDDSURFACEDESC2 lpDDSurfaceDesc2, CDDrawBaseClass* parentObject)
#endif // DDRAW_PROXY
{
	DDrawInterfaceConstructorProlog(IDirectDrawSurface7);
	
#if DDRAW_PROXY
	m_iddrawSurface7 = lpDDSurface;
	m_parentObject = parentObject;
#else
	m_directDraw = NULL;
	m_palette = NULL;
	m_clipper = NULL;
	m_wrapperSurface1 = NULL;
	m_wrapperSurface2 = NULL;
	m_wrapperSurface3 = NULL;
	m_wrapperSurface4 = NULL;
	m_backbuffer = NULL;
	m_backbufferPrevious = NULL;
	m_beingDestroyed = FALSE;
	m_flippingChain = this;

	Utils::eraseMemory(&m_listEntry, sizeof(m_listEntry));

	Utils::eraseMemory(&m_accessLock, sizeof(m_accessLock));
	InitMutex(&m_accessLock.csLockGuard);

	Utils::eraseMemory(&m_framebuffer, sizeof(m_framebuffer));

	Utils::eraseMemory(&m_ddSurfaceDesc2, sizeof(m_ddSurfaceDesc2));
	m_dwUniquenessValue = 0;
	m_dwLastUniquenessValue = 0;

	m_dwPriority = 0;
	m_dwMaxLOD = 0;

	Utils::eraseMemory(&m_lockInfo, sizeof(m_lockInfo));
	m_privateData = NULL;

	m_parentObject = parentObject;

	acquireAccess();
	m_initResult = initializeInternal(reinterpret_cast<LPDIRECTDRAW>(directDraw), lpDDSurfaceDesc2);
	releaseAccess();

#endif // DDRAW_PROXY
}

CDirectDrawSurface7::~CDirectDrawSurface7(Void)
{
#if !DDRAW_PROXY
	m_beingDestroyed = TRUE;
	if (m_directDraw != NULL)
		m_directDraw->increaseReference();
#endif // !DDRAW_PROXY

	DDrawTypeIDestructorProlog(IDirectDrawSurface7);

#if DDRAW_PROXY
	
#else

	if (!m_directDraw->isDestroying())
		m_directDraw->removeSurfaceFromList(this);
	
	LockMutex(&m_accessLock.csLockGuard);

	if (m_palette != NULL)
		m_palette->removeAttachment(hasCaps(DDSCAPS_PRIMARYSURFACE));

	if (m_clipper != NULL)
		m_clipper->decreaseReference();

	Framebuffer* framebuffer = &m_framebuffer;

	if (framebuffer->hDC != NULL)
	{
		if (framebuffer->hOriginalBitmap != NULL)
		{
			::SelectObject(framebuffer->hDC, framebuffer->hOriginalBitmap);
			framebuffer->hOriginalBitmap = NULL;
		}
		if (framebuffer->hBitmap != NULL)
		{
			::DeleteObject(framebuffer->hBitmap);
			framebuffer->hBitmap = NULL;
		}
		::DeleteDC(framebuffer->hDC);
		framebuffer->hDC = NULL;
	}

#if DDRAW_OPENGL

		m_directDraw->acquireRenderDevice();

		if (framebuffer->glTextureId != 0)
			glDeleteTextures(1, &framebuffer->glTextureId); DDrawGLCheckError();

		if (framebuffer->glRenderbufferId != 0)
			glDeleteRenderbuffersEXT(1, &framebuffer->glRenderbufferId); DDrawGLCheckError();

		if (framebuffer->glFramebufferId != 0)
			glDeleteFramebuffersEXT(1, &framebuffer->glFramebufferId); DDrawGLCheckError();

	#if DDRAW_GL_USE_PIXEL_BUFFER
		if (framebuffer->glPixelbufferId != 0)
			glDeleteBuffers(1, &framebuffer->glPixelbufferId);
	#endif // DDRAW_GL_USE_PIXEL_BUFFER

		m_directDraw->releaseRenderDevice();

	#elif DDRAW_DIRECT3D

		destroyD3D9Resources();

	#endif // DDRAW_OPENGL

	if (hasCaps(DDSCAPS_PRIMARYSURFACE) && !m_directDraw->isDestroying())
	{
		CDirectDrawSurface7* backbuffer = m_backbuffer;
		while (backbuffer != NULL)
		{
			CDirectDrawSurface7* next = backbuffer->m_backbuffer;
			backbuffer->m_backbuffer = NULL;
			backbuffer->m_backbufferPrevious = NULL;
			backbuffer->decreaseReference();
			backbuffer = next;
		}
		m_backbuffer = NULL;
	}

	if (m_backbufferPrevious != NULL)
	{
		m_backbufferPrevious->m_backbuffer = m_backbuffer;

		// Keep the successor's back-pointer consistent: when this surface is
		// destroyed before the following backbuffer, the successor must point
		// to this surface's predecessor instead of to freed memory.
		if (m_backbuffer != NULL)
			m_backbuffer->m_backbufferPrevious = m_backbufferPrevious;

		CDirectDrawSurface7* root = m_backbufferPrevious;
		while (root->m_backbufferPrevious != NULL)
			root = root->m_backbufferPrevious;
		if (root->m_backbuffer == this)
			root->m_backbuffer = m_backbuffer;

		m_backbufferPrevious = NULL;
	}
	m_backbuffer = NULL;

	PrivateData* privateData = m_privateData;
	while (privateData != NULL)
	{
		if ((privateData->dwFlags & DDSPD_IUNKNOWNPOINTER) == DDSPD_IUNKNOWNPOINTER)
		{
			LPUNKNOWN lpUnknown = reinterpret_cast<LPUNKNOWN>(privateData->lpData);
			if (lpUnknown != NULL)
			{
				DDrawDebugLog("Releasing interface 0x%p", lpUnknown);
				lpUnknown->Release();
			}
		}
		else
		{
			delete[] privateData->lpData;
		}

		PrivateData* nextEntry = privateData->nextEntry;
		delete privateData;

		privateData = nextEntry;
	}

	UnlockMutex(&m_accessLock.csLockGuard);
	DeleteMutex(&m_accessLock.csLockGuard);

	if (m_directDraw != NULL && !m_directDraw->isDestroying())
	{
		m_directDraw->decreaseReference();
		m_directDraw->decreaseReference();
		m_directDraw = NULL;
	}
	else if (m_directDraw != NULL && m_directDraw->isDestroying())
	{
		m_directDraw = NULL;
	}

#endif // DDRAW_PROXY
}

HRESULT CDirectDrawSurface7::initializeInternal(LPDIRECTDRAW lpDD, LPDDSURFACEDESC2 lpDDSurfaceDesc2)
{
	HRESULT hResult;

#if DDRAW_PROXY

#else

	const DxEmu::ApplicationInfo& applicationInfo = DxEmu::ApplicationInfo::getInstance();
	const DxEmu::Config& config = applicationInfo.config;

	if ((lpDD != NULL) && (lpDDSurfaceDesc2 != NULL))
	{
		m_directDraw = reinterpret_cast<CDirectDraw7*>(lpDD);
		if (m_directDraw != NULL)
		{
			DDrawDebugLog("Surface ctor inc DD ref this=%p dd=%p", this, m_directDraw);
			m_directDraw->increaseReference();
		}
		m_ddSurfaceDesc2 = *lpDDSurfaceDesc2;

		if ((m_ddSurfaceDesc2.dwFlags & (DDSD_WIDTH | DDSD_HEIGHT)) != (DDSD_WIDTH | DDSD_HEIGHT))
		{
			m_ddSurfaceDesc2.dwFlags |= (DDSD_WIDTH | DDSD_HEIGHT);

			m_ddSurfaceDesc2.dwWidth = m_directDraw->m_window.backbuffer.dwWidth;
			m_ddSurfaceDesc2.dwHeight = m_directDraw->m_window.backbuffer.dwHeight;
		}

		if ((m_ddSurfaceDesc2.dwFlags & DDSD_PIXELFORMAT) != DDSD_PIXELFORMAT)
		{
			m_ddSurfaceDesc2.dwFlags |= DDSD_PIXELFORMAT;

			if ((m_ddSurfaceDesc2.ddsCaps.dwCaps & DDSCAPS_PRIMARYSURFACE) == DDSCAPS_PRIMARYSURFACE)
			{
				DDrawDebugLog("Using main display's pixel format...");
				m_ddSurfaceDesc2.ddpfPixelFormat = m_directDraw->m_display.ddCurrentPixelFormat;
			}
			else
			{
				if (m_directDraw->m_primarySurface != NULL)
				{
					DDrawDebugLog("Using primary surface's pixel format...");
					m_ddSurfaceDesc2.ddpfPixelFormat = m_directDraw->m_primarySurface->m_ddSurfaceDesc2.ddpfPixelFormat;
				}
				else
				{
					DDrawDebugLog("Warning: Primary surface doesn't exists! Using main display's pixel format instead...");
					m_ddSurfaceDesc2.ddpfPixelFormat = m_directDraw->m_display.ddCurrentPixelFormat;
				}
			}
		} else DDrawDebugLog("Using application-defined pixel format...");

		if ((m_ddSurfaceDesc2.dwFlags & DDSD_PITCH) != DDSD_PITCH)
		{
			m_ddSurfaceDesc2.dwFlags |= DDSD_PITCH;
			m_ddSurfaceDesc2.lPitch = CalculatePitch(m_ddSurfaceDesc2.dwWidth, m_ddSurfaceDesc2.ddpfPixelFormat.dwRGBBitCount);
		
#if DDRAW_DEBUG
			const DWORD dwPitch = (m_ddSurfaceDesc2.dwWidth * (m_ddSurfaceDesc2.ddpfPixelFormat.dwRGBBitCount / 8));
			if ((dwPitch % DirectDraw::ScanlineAlignment) != 0)
				DDrawDebugLog("Scanline padding: %d Bytes", (DirectDraw::ScanlineAlignment - (dwPitch % DirectDraw::ScanlineAlignment)));
#endif // DDRAW_DEBUG
		}

		if ((m_ddSurfaceDesc2.dwFlags & DDSD_CAPS) != DDSD_CAPS)
		{
			DDrawDebugLog("Warning: No DDSCaps specified!");
			m_ddSurfaceDesc2.dwFlags |= DDSD_CAPS;
			Utils::eraseMemory(&m_ddSurfaceDesc2.ddsCaps, sizeof(m_ddSurfaceDesc2.ddsCaps));
		}

		// Creating Client Memory Surfaces: http://msdn.microsoft.com/en-us/library/aa911213.aspx
		if ((m_ddSurfaceDesc2.dwFlags & DDSD_LPSURFACE) == DDSD_LPSURFACE)
			DDrawErrorLog("Trying to create client memory surface!"); // TODO:
	
		m_ddSurfaceDesc2.ddsCaps.dwCaps &= ~(DDSCAPS_NONLOCALVIDMEM);

		if ((m_ddSurfaceDesc2.ddsCaps.dwCaps & DDSCAPS_SYSTEMMEMORY) != DDSCAPS_SYSTEMMEMORY)
			m_ddSurfaceDesc2.ddsCaps.dwCaps |= (DDSCAPS_VIDEOMEMORY | DDSCAPS_LOCALVIDMEM);

		if ((m_ddSurfaceDesc2.ddsCaps.dwCaps & DDSCAPS_PRIMARYSURFACE) == DDSCAPS_PRIMARYSURFACE)
		{
			m_ddSurfaceDesc2.ddsCaps.dwCaps |= (DDSCAPS_VISIBLE | DDSCAPS_FRONTBUFFER);
		}
		else if ((m_ddSurfaceDesc2.ddsCaps.dwCaps & DDSCAPS_FRONTBUFFER) == DDSCAPS_FRONTBUFFER)
		{
			m_ddSurfaceDesc2.ddsCaps.dwCaps |= (DDSCAPS_VISIBLE);
		}
		else if ((m_ddSurfaceDesc2.ddsCaps.dwCaps & DDSCAPS_BACKBUFFER) == DDSCAPS_BACKBUFFER)
		{
			
		}
		else if ((m_ddSurfaceDesc2.ddsCaps.dwCaps & DDSCAPS_OFFSCREENPLAIN) == DDSCAPS_OFFSCREENPLAIN)
		{
			
		}
		else if ((m_ddSurfaceDesc2.ddsCaps.dwCaps & DDSCAPS_OVERLAY) == DDSCAPS_OVERLAY)
		{
			
		}
		else
		{
			m_ddSurfaceDesc2.ddsCaps.dwCaps |= DDSCAPS_OFFSCREENPLAIN;
		}

		Framebuffer* framebuffer = &m_framebuffer;
		framebuffer->hDC = ::CreateCompatibleDC(m_directDraw->m_window.hDC);
		if (framebuffer->hDC == NULL)
		{
			DDrawErrorLog("Unable to create surface device context!");
			m_ddSurfaceDesc2.lpSurface = NULL;
			return DDERR_OUTOFMEMORY;
		}

		struct { BITMAPINFOHEADER header; RGBQUAD colors[256]; } bmInfo = {};
		bmInfo.header.biSize = sizeof(bmInfo.header);
		bmInfo.header.biWidth = LONG(m_ddSurfaceDesc2.dwWidth);
		bmInfo.header.biHeight = -LONG(m_ddSurfaceDesc2.dwHeight);
		bmInfo.header.biPlanes = 1;
		bmInfo.header.biBitCount = WORD(m_ddSurfaceDesc2.ddpfPixelFormat.dwRGBBitCount);
		bmInfo.header.biCompression = BI_RGB;

		Void* pixels = NULL;
		if (g_failDIBSection != 0)
		{
			framebuffer->hBitmap = NULL;
		}
		else
		{
			framebuffer->hBitmap = ::CreateDIBSection(framebuffer->hDC, reinterpret_cast<BITMAPINFO*>(&bmInfo),
				DIB_RGB_COLORS, &pixels, NULL, 0);
		}
		if ((framebuffer->hBitmap == NULL) || (pixels == NULL))
		{
			DDrawErrorLog("Unable to allocate surface bitmap!");
			if (framebuffer->hBitmap != NULL)
			{
				::DeleteObject(framebuffer->hBitmap);
				framebuffer->hBitmap = NULL;
			}
			::DeleteDC(framebuffer->hDC);
			framebuffer->hDC = NULL;
			m_ddSurfaceDesc2.lpSurface = NULL;
			return DDERR_OUTOFMEMORY;
		}

		m_ddSurfaceDesc2.lpSurface = pixels;
		framebuffer->hOriginalBitmap = static_cast<HBITMAP>(::SelectObject(framebuffer->hDC, framebuffer->hBitmap));
		::SelectObject(framebuffer->hDC, ::GetStockObject(WHITE_BRUSH));
		::SelectObject(framebuffer->hDC, ::GetStockObject(SYSTEM_FONT));

		DDrawDebugLog("Surface[hDC = 0x%p; hBitmap = 0x%p; Width = %d; Height = %d; Bpp = %d; Pixels = 0x%p]", 
			framebuffer->hDC, framebuffer->hBitmap, m_ddSurfaceDesc2.dwWidth, m_ddSurfaceDesc2.dwHeight, m_ddSurfaceDesc2.ddpfPixelFormat.dwRGBBitCount, m_ddSurfaceDesc2.lpSurface);

#if DDRAW_OPENGL

		// create texture
		switch (m_ddSurfaceDesc2.ddpfPixelFormat.dwRGBBitCount)
		{
			case 8:
			{
				framebuffer->glTextureInternalFormat = GL_ALPHA8;
				framebuffer->glTextureFormat = GL_ALPHA;
				framebuffer->glTextureType = GL_UNSIGNED_BYTE;
				break;
			}
			case 16:
			{
				if ((m_ddSurfaceDesc2.ddpfPixelFormat.dwRBitMask == 0xF800) &&
					(m_ddSurfaceDesc2.ddpfPixelFormat.dwGBitMask == 0x07E0) &&
					(m_ddSurfaceDesc2.ddpfPixelFormat.dwBBitMask == 0x001F))
				{
					// Standard 16-bit DirectDraw format: R5G6B5.
					framebuffer->glTextureInternalFormat = GL_RGB8;
					framebuffer->glTextureFormat = GL_RGB;
					framebuffer->glTextureType = GL_UNSIGNED_SHORT_5_6_5;
				}
				else
				{
					framebuffer->glTextureInternalFormat = GL_RGB5_A1;
					framebuffer->glTextureFormat = GL_BGRA;
					framebuffer->glTextureType = GL_UNSIGNED_SHORT_1_5_5_5_REV;
				}
				break;
			}
			case 24:
			{
				framebuffer->glTextureInternalFormat = GL_RGB8;
				framebuffer->glTextureFormat = GL_BGR;
				framebuffer->glTextureType = GL_UNSIGNED_BYTE;
				break;
			}
			case 32:
			{
				framebuffer->glTextureInternalFormat = GL_RGBA8;
				framebuffer->glTextureFormat = GL_BGRA;
				framebuffer->glTextureType = GL_UNSIGNED_BYTE; // GL_UNSIGNED_INT_8_8_8_8_REV
				break;
			}
		}

		m_directDraw->acquireRenderDevice();

		//*glEnable(GL_TEXTURE_2D); DDrawGLCheckError();
		glGenTextures(1, &framebuffer->glTextureId); DDrawGLCheckError();
		assert(framebuffer->glTextureId != 0);

		glBindTexture(GL_TEXTURE_2D, framebuffer->glTextureId); DDrawGLCheckError();

		const GLenum minFilter = (config.graphics.rendering.texture.minFilter == 0) ? GL_NEAREST : GL_LINEAR;
		const GLenum magFilter = (config.graphics.rendering.texture.magFilter == 0) ? GL_NEAREST : GL_LINEAR;

		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, minFilter); DDrawGLCheckError();
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, magFilter); DDrawGLCheckError();

		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); DDrawGLCheckError();
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE); DDrawGLCheckError();

		if (config.graphics.rendering.texture.maxAnisotropy != 0)
		{
			GLfloat maxAnisotropy = 0.0f;
			glGetFloatv(GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT, &maxAnisotropy);
		
			const GLfloat minAnisotropy = GLfloat(Utils::min(Int32u(maxAnisotropy), config.graphics.rendering.texture.maxAnisotropy));
			glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAX_ANISOTROPY_EXT, minAnisotropy);
		}
		//glTexParameteri(GL_TEXTURE_2D, GL_GENERATE_MIPMAP, GL_FALSE); DDrawGLCheckError();

	#if DDRAW_DEBUG
		Utils::eraseMemory(m_ddSurfaceDesc2.lpSurface, (m_ddSurfaceDesc2.dwHeight * m_ddSurfaceDesc2.lPitch));
		const GLvoid* textureData = m_ddSurfaceDesc2.lpSurface;

		glPixelStorei(GL_UNPACK_ALIGNMENT, DirectDraw::ScanlineAlignment); DDrawGLCheckError();
	#else
		const GLvoid* textureData = NULL;
	#endif // DDRAW_DEBUG

		glTexImage2D(GL_TEXTURE_2D, 0, framebuffer->glTextureInternalFormat,
			m_ddSurfaceDesc2.dwWidth, m_ddSurfaceDesc2.dwHeight,
			0, framebuffer->glTextureFormat, framebuffer->glTextureType, textureData); DDrawGLCheckError();

		const GLfloat texturePriority = ((m_ddSurfaceDesc2.ddsCaps.dwCaps & DDSCAPS_SYSTEMMEMORY) == DDSCAPS_SYSTEMMEMORY) ? 0.0f : 1.0f;
		glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_PRIORITY, texturePriority);

		glBindTexture(GL_TEXTURE_2D, 0); DDrawGLCheckError();
		//*glDisable(GL_TEXTURE_2D); DDrawGLCheckError();

	#if DDRAW_GL_USE_PIXEL_BUFFER
		// create pixelbuffer
		glGenBuffersARB(1, &framebuffer->glPixelbufferId); DDrawGLCheckError();
		assert(framebuffer->glPixelbufferId != 0);
	#endif // DDRAW_GL_USE_PIXEL_BUFFER

#if 0
		// create framebuffer
		if (isPrimarySurface())
		{
			createFramebuffer();
		#if 0
			m_canvas = new Graphics::Canvas();
			m_canvas->create(framebuffer->hDC, Graphics::RendererGDIPlus);

			Graphics::Font* font = new Graphics::Font();
			font->create(*m_canvas, "Tahoma", 12, 1,
				False, False, False, Graphics::Color::make(255, 255, 0), Graphics::Color::make(0, 0, 0), 3);

			m_canvas->setDefaultFont(font);
		#endif
		}
#endif

		m_directDraw->releaseRenderDevice();

#endif // DDRAW_OPENGL

		// create backbuffers
		Int32u backbufferCount = getBackbufferCount();
		if (backbufferCount > 0)
		{
			CDirectDrawSurface7* previous = NULL;

			for (Int32u i = 0; i < backbufferCount; i++)
			{
				DDrawDebugLog("Creating backbuffer %d...", i);

				DDSURFACEDESC2 ddSurfaceDesc2 = m_ddSurfaceDesc2;
				ddSurfaceDesc2.dwFlags &= (~DDSD_BACKBUFFERCOUNT);
				ddSurfaceDesc2.dwBackBufferCount = 0;

				ddSurfaceDesc2.ddsCaps.dwCaps &= ~(DDSCAPS_COMPLEX | DDSCAPS_FLIP | DDSCAPS_PRIMARYSURFACE | DDSCAPS_FRONTBUFFER | DDSCAPS_OFFSCREENPLAIN | DDSCAPS_OVERLAY | DDSCAPS_VISIBLE);
				ddSurfaceDesc2.ddsCaps.dwCaps |= DDSCAPS_BACKBUFFER;

				HRESULT backbufferResult = DDERR_OUTOFMEMORY;
				CDirectDrawSurface7* backbuffer = m_directDraw->allocateSurface(&ddSurfaceDesc2, &backbufferResult);
				if (backbuffer == NULL)
				{
					DDrawErrorLog("Unable to allocate backbuffer!");
					return backbufferResult;
				}

				if (previous != NULL)
					previous->m_backbuffer = backbuffer;
				else m_backbuffer = backbuffer;

				backbuffer->m_backbufferPrevious = (previous == NULL) ? this : previous;

				previous = backbuffer;
			}
		}

		hResult = DD_OK;
	} else hResult = DDERR_INVALIDPARAMS;

#if DDRAW_DIRECT3D

	if (SUCCEEDED(hResult))
		hResult = DD_OK;

#endif // DDRAW_DIRECT3D
#endif // DDRAW_PROXY

	return hResult;
}

CDirectDrawSurface7* CDirectDrawSurface7::getInterfacePointer()
{
	return ((m_parentObject != NULL) ? static_cast<CDirectDrawSurface7*>(m_parentObject) : this);
}

CDirectDrawSurface7* CDirectDrawSurface7::interfaceCast(LPDIRECTDRAWSURFACE7 lpDDSurface)
{
	CDirectDrawSurface7* directDrawSurface = NULL;
	//CDDrawBaseClass* baseClass = dynamic_cast<CDDrawBaseClass*>(lpDDSurface);
	CDDrawBaseClass* baseClass = static_cast<CDDrawBaseClass*>(static_cast<CDirectDrawSurface7*>(lpDDSurface));

	if (baseClass != NULL)
	{
		switch (baseClass->getInterfaceType())
		{
			case DxEmu::TypeIDirectDrawSurface1:
			{
				directDrawSurface = reinterpret_cast<CDirectDrawSurface1*>(lpDDSurface)->getChildObject();
				break;
			}
			case DxEmu::TypeIDirectDrawSurface2:
			{
				directDrawSurface = reinterpret_cast<CDirectDrawSurface2*>(lpDDSurface)->getChildObject();
				break;
			}
			case DxEmu::TypeIDirectDrawSurface3:
			{
				directDrawSurface = reinterpret_cast<CDirectDrawSurface3*>(lpDDSurface)->getChildObject();
				break;
			}
			case DxEmu::TypeIDirectDrawSurface4:
			{
				directDrawSurface = reinterpret_cast<CDirectDrawSurface4*>(lpDDSurface)->getChildObject();
				break;
			}
			case DxEmu::TypeIDirectDrawSurface7:
			{
				directDrawSurface = reinterpret_cast<CDirectDrawSurface7*>(lpDDSurface);
				break;
			}
		}
	}

	return directDrawSurface;
}

HRESULT STDCALL CDirectDrawSurface7::QueryInterface(REFIID riid, LPVOID FAR * ppvObject)
{
	DDrawMethodProlog(riid, ppvObject);

	DxEmu::InterfaceType interfaceType = DxEmu::guidToInterfaceType(DxEmu::ModuleDirectDraw, riid);
	DDrawDebugLog("Requesting interface: %s", DxEmu::interfaceTypeToString(interfaceType));

	LPGUID lpInterface = const_cast<const LPGUID>(&riid);
	DDrawDebugLogObject(lpInterface);

	Bool isDirectDraw;
	if ((interfaceType >= DxEmu::TypeIDirectDrawSurface1) && (interfaceType <= DxEmu::TypeIDirectDrawSurface4))
	{
		lpInterface = const_cast<const LPGUID>(&IID_IDirectDrawSurface7);
		isDirectDraw = True;
	}
	else if ((interfaceType == DxEmu::TypeIDirectDrawSurface7) || (interfaceType == DxEmu::TypeIDirectDrawColorControl) || (interfaceType == DxEmu::TypeIDirectDrawGammaControl))
	{
		isDirectDraw = True;
	} else isDirectDraw = False;

	HRESULT hResult;

#if DDRAW_PROXY
	hResult = DDrawCallMethod(QueryInterface)(*lpInterface, ppvObject); 

	if ((isDirectDraw) && (hResult == NOERROR))
	{
		if ((interfaceType != DxEmu::TypeIDirectDrawColorControl) && (interfaceType != DxEmu::TypeIDirectDrawGammaControl))
		{
			CDirectDrawSurface7* directDrawSurface = getInterfacePointer();
			*ppvObject = reinterpret_cast<LPDIRECTDRAWSURFACE7>(directDrawSurface);
		}
	}
#else

	acquireAccess();

	if (ppvObject != NULL)
	{
		*ppvObject = NULL;

		if (isDirectDraw)
		{
			hResult = DD_OK;

			switch (interfaceType)
			{
				case DxEmu::TypeIDirectDrawSurface1:
				{
					if (m_wrapperSurface1 == NULL)
						m_wrapperSurface1 = new CDirectDrawSurface1(m_directDraw, &m_ddSurfaceDesc2, this);
					*ppvObject = m_wrapperSurface1;
					increaseReference();
					break;
				}
				case DxEmu::TypeIDirectDrawSurface2:
				{
					if (m_wrapperSurface2 == NULL)
						m_wrapperSurface2 = new CDirectDrawSurface2(m_directDraw, &m_ddSurfaceDesc2, this);
					*ppvObject = m_wrapperSurface2;
					increaseReference();
					break;
				}
				case DxEmu::TypeIDirectDrawSurface3:
				{
					if (m_wrapperSurface3 == NULL)
						m_wrapperSurface3 = new CDirectDrawSurface3(m_directDraw, &m_ddSurfaceDesc2, this);
					*ppvObject = m_wrapperSurface3;
					increaseReference();
					break;
				}
				case DxEmu::TypeIDirectDrawSurface4:
				{
					if (m_wrapperSurface4 == NULL)
						m_wrapperSurface4 = new CDirectDrawSurface4(m_directDraw, &m_ddSurfaceDesc2, this);
					*ppvObject = m_wrapperSurface4;
					increaseReference();
					break;
				}
				case DxEmu::TypeIDirectDrawSurface7:
				{
					*ppvObject = this;
					increaseReference();
					break;
				}
				case DxEmu::TypeIDirectDrawColorControl:
				{
					*ppvObject = new CDirectDrawColorControl(m_directDraw);
					increaseReference();
					break;
				}
				case DxEmu::TypeIDirectDrawGammaControl:
				{
					*ppvObject = new CDirectDrawGammaControl(m_directDraw);
					increaseReference();
					break;
				}
				default:
				{
					hResult = DDERR_UNSUPPORTED;
					break;
				}
			}
		} else hResult = DDERR_UNSUPPORTED;
	} else hResult = DDERR_INVALIDPARAMS;
	
	releaseAccess();

#endif // DDRAW_PROXY
	
	DDrawMethodEpilog(hResult);
}

ULONG STDCALL CDirectDrawSurface7::AddRef(Void)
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

ULONG STDCALL CDirectDrawSurface7::Release(Void)
{
	DDrawMethodProlog(0);
	
	ULONG lResult;

#if DDRAW_PROXY
	lResult = DDrawCallMethod(Release)();
	
	if (lResult == 0) 
	{
		CDirectDrawSurface7* fakePointer = getInterfacePointer();
		CDirectDrawSurface7::removeClassPointer(fakePointer);
			
		m_iddrawSurface7 = NULL;
		//delete fakePointer; 
	}
#else
	lResult = decreaseReference();
#endif // DDRAW_PROXY

	DDrawMethodEpilog(lResult);
}

HRESULT STDCALL CDirectDrawSurface7::AddAttachedSurface(LPDIRECTDRAWSURFACE7 lpDDSurface)
{
	DDrawMethodProlog(lpDDSurface);
	
	DDrawDebugLogObject(lpDDSurface);

	HRESULT hResult;

#if DDRAW_PROXY
	lpDDSurface = CDirectDrawSurface7::classToInterfacePointer(lpDDSurface);

	hResult = DDrawCallMethod(AddAttachedSurface)(lpDDSurface);
#else
	hResult = DDERR_UNSUPPORTED;
#endif // DDRAW_PROXY

	DDrawMethodEpilog(hResult);
}

HRESULT STDCALL CDirectDrawSurface7::AddOverlayDirtyRect(LPRECT lpRect)
{
	DDrawMethodProlog(lpRect);

	DDrawDebugLogObject(lpRect);

	HRESULT hResult;

#if DDRAW_PROXY
	hResult = DDrawCallMethod(AddOverlayDirtyRect)(lpRect);
#else
	hResult = DDERR_UNSUPPORTED;
#endif // DDRAW_PROXY

	DDrawMethodEpilog(hResult);
}

HRESULT STDCALL CDirectDrawSurface7::Blt(LPRECT lpDestRect, LPDIRECTDRAWSURFACE7 lpDDSrcSurface, LPRECT lpSrcRect, DWORD dwFlags, LPDDBLTFX lpDDBltFx)
{
	DDrawMethodProlog(lpDestRect, lpDDSrcSurface, lpSrcRect, dwFlags, lpDDBltFx);

	logSurfaceInfo("dest", this);
	DDrawDebugLogObject(lpDestRect);
	DDrawDebugLogObject(lpDDSrcSurface);
	DDrawDebugLogObject(lpSrcRect);
	DDrawDebugLogFlags(FlagsSurfaceBlit, dwFlags);
	DDrawDebugLogObject(lpDDBltFx);

	HRESULT hResult;

#if DDRAW_PROXY
	lpDDSrcSurface = CDirectDrawSurface7::classToInterfacePointer(lpDDSrcSurface);

	// Unwrap the surface pointers nested in DDBLTFX without changing the
	// caller's structure: work on a local copy.
	DDBLTFX bltFxCopy = {};
	LPDDBLTFX lpProxyBltFx = lpDDBltFx;
	if (lpDDBltFx != NULL)
	{
		bltFxCopy = *lpDDBltFx;
		bltFxCopy.lpDDSZBufferDest = reinterpret_cast<LPDIRECTDRAWSURFACE>(CDirectDrawSurface7::classToInterfacePointer(reinterpret_cast<LPDIRECTDRAWSURFACE7>(bltFxCopy.lpDDSZBufferDest)));
		bltFxCopy.lpDDSZBufferSrc = reinterpret_cast<LPDIRECTDRAWSURFACE>(CDirectDrawSurface7::classToInterfacePointer(reinterpret_cast<LPDIRECTDRAWSURFACE7>(bltFxCopy.lpDDSZBufferSrc)));
		bltFxCopy.lpDDSAlphaDest = reinterpret_cast<LPDIRECTDRAWSURFACE>(CDirectDrawSurface7::classToInterfacePointer(reinterpret_cast<LPDIRECTDRAWSURFACE7>(bltFxCopy.lpDDSAlphaDest)));
		bltFxCopy.lpDDSAlphaSrc = reinterpret_cast<LPDIRECTDRAWSURFACE>(CDirectDrawSurface7::classToInterfacePointer(reinterpret_cast<LPDIRECTDRAWSURFACE7>(bltFxCopy.lpDDSAlphaSrc)));
		bltFxCopy.lpDDSPattern = reinterpret_cast<LPDIRECTDRAWSURFACE>(CDirectDrawSurface7::classToInterfacePointer(reinterpret_cast<LPDIRECTDRAWSURFACE7>(bltFxCopy.lpDDSPattern)));
		lpProxyBltFx = &bltFxCopy;
	}

	hResult = DDrawCallMethod(Blt)(lpDestRect, lpDDSrcSurface, lpSrcRect, dwFlags, lpProxyBltFx);
#else

	acquireAccess();

	const Bool isColorFill = ((dwFlags & DDBLT_COLORFILL) == DDBLT_COLORFILL);
	CDirectDrawSurface7* sourceSurface = (lpDDSrcSurface != NULL) ? interfaceCast(lpDDSrcSurface) : NULL;

	if ((lpDestRect != NULL) &&
		((lpDestRect->right < lpDestRect->left) || (lpDestRect->bottom < lpDestRect->top)))
	{
		hResult = DDERR_INVALIDRECT;
	}
	else if (isColorFill)
	{
		if ((lpDDBltFx == NULL) || (lpDDBltFx->dwSize < sizeof(DDBLTFX)))
			hResult = DDERR_INVALIDPARAMS;
		else hResult = renderSurface(lpDestRect, lpDDSrcSurface, lpSrcRect, dwFlags, lpDDBltFx);
	}
	else if ((lpDDSrcSurface == NULL) || (sourceSurface == NULL))
	{
		hResult = DDERR_INVALIDPARAMS;
	}
	else if ((lpSrcRect != NULL) &&
		((lpSrcRect->right < lpSrcRect->left) || (lpSrcRect->bottom < lpSrcRect->top)))
	{
		hResult = DDERR_INVALIDRECT;
	}
	else if ((lpSrcRect != NULL) &&
		((lpSrcRect->left < 0) || (lpSrcRect->top < 0) ||
			(lpSrcRect->right > LONG(sourceSurface->getWidth())) ||
			(lpSrcRect->bottom > LONG(sourceSurface->getHeight()))))
	{
		hResult = DDERR_INVALIDRECT;
	}
	else if (((dwFlags & (DDBLT_KEYSRCOVERRIDE | DDBLT_KEYDESTOVERRIDE)) != 0) &&
		((lpDDBltFx == NULL) || (lpDDBltFx->dwSize < sizeof(DDBLTFX))))
	{
		hResult = DDERR_INVALIDPARAMS;
	}
	else if (((dwFlags & DDBLT_KEYSRC) == DDBLT_KEYSRC) &&
		(sourceSurface->getColorKey(DDCKEY_SRCBLT) == NULL))
	{
		hResult = DDERR_NOCOLORKEY;
	}
	else if (((dwFlags & DDBLT_KEYDEST) == DDBLT_KEYDEST) &&
		(getColorKey(DDCKEY_DESTBLT) == NULL))
	{
		hResult = DDERR_NOCOLORKEY;
	}
	else
	{
		hResult = renderSurface(lpDestRect, lpDDSrcSurface, lpSrcRect, dwFlags, lpDDBltFx);
	}

	releaseAccess();

	if (SUCCEEDED(hResult))
		renderFrameIfPrimary();
#endif // DDRAW_PROXY

	DDrawMethodEpilog(hResult);
}

HRESULT STDCALL CDirectDrawSurface7::BltBatch(LPDDBLTBATCH lpDDBltBatch, DWORD dwCount, DWORD dwFlags)
{
	DDrawMethodProlog(lpDDBltBatch, dwCount, dwFlags);

	DDrawDebugLogObject(lpDDBltBatch);
	
	HRESULT hResult;

#if DDRAW_PROXY
	if (lpDDBltBatch != NULL && dwCount > 0)
	{
		LPDDBLTBATCH localBatch = (LPDDBLTBATCH)malloc(dwCount * sizeof(DDBLTBATCH));
		LPDDBLTFX localFx = (LPDDBLTFX)malloc(dwCount * sizeof(DDBLTFX));
		if (localBatch == NULL || localFx == NULL)
		{
			free(localBatch);
			free(localFx);
			hResult = DDERR_OUTOFMEMORY;
		}
		else
		{
			for (DWORD i = 0; i < dwCount; i++)
			{
				localBatch[i] = lpDDBltBatch[i];
				localBatch[i].lpDDSSrc = reinterpret_cast<LPDIRECTDRAWSURFACE>(CDirectDrawSurface7::classToInterfacePointer(reinterpret_cast<LPDIRECTDRAWSURFACE7>(localBatch[i].lpDDSSrc)));

				if (localBatch[i].lpDDBltFx != NULL)
				{
					localFx[i] = *localBatch[i].lpDDBltFx;
					localFx[i].lpDDSZBufferDest = reinterpret_cast<LPDIRECTDRAWSURFACE>(CDirectDrawSurface7::classToInterfacePointer(reinterpret_cast<LPDIRECTDRAWSURFACE7>(localFx[i].lpDDSZBufferDest)));
					localFx[i].lpDDSZBufferSrc = reinterpret_cast<LPDIRECTDRAWSURFACE>(CDirectDrawSurface7::classToInterfacePointer(reinterpret_cast<LPDIRECTDRAWSURFACE7>(localFx[i].lpDDSZBufferSrc)));
					localFx[i].lpDDSAlphaDest = reinterpret_cast<LPDIRECTDRAWSURFACE>(CDirectDrawSurface7::classToInterfacePointer(reinterpret_cast<LPDIRECTDRAWSURFACE7>(localFx[i].lpDDSAlphaDest)));
					localFx[i].lpDDSAlphaSrc = reinterpret_cast<LPDIRECTDRAWSURFACE>(CDirectDrawSurface7::classToInterfacePointer(reinterpret_cast<LPDIRECTDRAWSURFACE7>(localFx[i].lpDDSAlphaSrc)));
					localFx[i].lpDDSPattern = reinterpret_cast<LPDIRECTDRAWSURFACE>(CDirectDrawSurface7::classToInterfacePointer(reinterpret_cast<LPDIRECTDRAWSURFACE7>(localFx[i].lpDDSPattern)));
					localBatch[i].lpDDBltFx = &localFx[i];
				}
				else localBatch[i].lpDDBltFx = NULL;
			}

			hResult = DDrawCallMethod(BltBatch)(localBatch, dwCount, dwFlags);

			free(localBatch);
			free(localFx);
		}
	}
	else
	{
		hResult = DDrawCallMethod(BltBatch)(lpDDBltBatch, dwCount, dwFlags);
	}
#else
	hResult = DDERR_UNSUPPORTED;
#endif // DDRAW_PROXY

	DDrawMethodEpilog(hResult);
}

HRESULT STDCALL CDirectDrawSurface7::BltFast(DWORD dwX, DWORD dwY, LPDIRECTDRAWSURFACE7 lpDDSrcSurface, LPRECT lpSrcRect, DWORD dwFlags)
{
	DDrawMethodProlog(dwX, dwY, lpDDSrcSurface, lpSrcRect, dwFlags);
	
	logSurfaceInfo("dest", this);
	DDrawDebugLogObject(lpDDSrcSurface);
	DDrawDebugLogObject(lpSrcRect);
	DDrawDebugLogFlags(FlagsSurfaceBlitFast, dwFlags);

	HRESULT hResult;

#if DDRAW_PROXY
	lpDDSrcSurface = CDirectDrawSurface7::classToInterfacePointer(lpDDSrcSurface);

	hResult = DDrawCallMethod(BltFast)(dwX, dwY, lpDDSrcSurface, lpSrcRect, dwFlags);
#else

	if (lpDDSrcSurface != NULL)
	{
		DWORD dwBltFlags = 0;
		if ((dwFlags & DDBLTFAST_SRCCOLORKEY) == DDBLTFAST_SRCCOLORKEY)
			dwBltFlags |= DDBLT_KEYSRC;

		if ((dwFlags & DDBLTFAST_DESTCOLORKEY) == DDBLTFAST_DESTCOLORKEY)
			dwBltFlags |= DDBLT_KEYDEST;

		if ((dwBltFlags & (DDBLT_KEYSRC | DDBLT_KEYDEST)) == 0)
			dwBltFlags |= DDBLTFAST_NOCOLORKEY;

		if ((dwFlags & DDBLTFAST_WAIT) == DDBLTFAST_WAIT)
			dwBltFlags |= DDBLT_WAIT;
		else if ((dwFlags & DDBLTFAST_DONOTWAIT) == DDBLTFAST_DONOTWAIT)
			dwBltFlags |= DDBLT_DONOTWAIT;

		DWORD dwWidth, dwHeight;
		if (lpSrcRect == NULL)
		{
			CDirectDrawSurface7* sourceSurface = interfaceCast(lpDDSrcSurface);
			dwWidth = sourceSurface->getWidth();
			dwHeight = sourceSurface->getHeight();
		}
		else
		{
			dwWidth = GetRectWidth(lpSrcRect);
			dwHeight = GetRectHeight(lpSrcRect);
		}

		RECT rDestRect = {dwX, dwY, dwX + dwWidth, dwY + dwHeight};

		hResult = Blt(&rDestRect, lpDDSrcSurface, lpSrcRect, dwBltFlags, NULL);
	} else hResult = DDERR_INVALIDPARAMS;

#endif // DDRAW_PROXY

	DDrawMethodEpilog(hResult);
}

HRESULT STDCALL CDirectDrawSurface7::DeleteAttachedSurface(DWORD dwFlags, LPDIRECTDRAWSURFACE7 lpDDSAttachedSurface)
{
	DDrawMethodProlog(dwFlags, lpDDSAttachedSurface);

	DDrawDebugLogObject(lpDDSAttachedSurface);

	HRESULT hResult;

#if DDRAW_PROXY
	CDirectDrawSurface7* attachedSurface = reinterpret_cast<CDirectDrawSurface7*>(lpDDSAttachedSurface);
	lpDDSAttachedSurface = CDirectDrawSurface7::classToInterfacePointer(lpDDSAttachedSurface);

	hResult = DDrawCallMethod(DeleteAttachedSurface)(dwFlags, lpDDSAttachedSurface);

	delete attachedSurface;
#else
	hResult = DDERR_UNSUPPORTED;
#endif // DDRAW_PROXY

	DDrawMethodEpilog(hResult);
}

HRESULT STDCALL CDirectDrawSurface7::EnumAttachedSurfaces(LPVOID lpContext, LPDDENUMSURFACESCALLBACK7 lpEnumSurfacesCallback)
{
	DDrawMethodProlog(lpContext, lpEnumSurfacesCallback);
	DDrawPrepareEnumSurfaces(lpEnumSurfacesCallback, lpContext);

	HRESULT hResult;

#if DDRAW_PROXY
	hResult = DDrawCallMethod(EnumAttachedSurfaces)(lpContext, lpEnumSurfacesCallback);
#else

	if (lpEnumSurfacesCallback != NULL)
	{
		HRESULT hEnumResult = DDENUMRET_OK;

		#define EnumSurface(Surface) \
			if (hEnumResult != DDENUMRET_CANCEL) \
			{ \
				LPDIRECTDRAWSURFACE7 lpDDSurface = reinterpret_cast<LPDIRECTDRAWSURFACE7>(Surface->getInterfacePointer()); \
				DDSURFACEDESC2 ddSurfaceDesc2 = Surface->m_ddSurfaceDesc2; /* NOTE: Non-const, app might modify this */ \
				hEnumResult = lpEnumSurfacesCallback(lpDDSurface, &ddSurfaceDesc2, lpContext); \
			}
		
		if (m_backbuffer != NULL)
			EnumSurface(m_backbuffer)

		#undef EnumSurface
		
		hResult = DD_OK;
	} else hResult = DDERR_INVALIDPARAMS;
	
#endif // DDRAW_PROXY

	DDrawFinishEnumSurfaces(lpEnumSurfacesCallback, lpContext);
	DDrawMethodEpilog(hResult);
}

HRESULT STDCALL CDirectDrawSurface7::EnumOverlayZOrders(DWORD dwFlags, LPVOID lpContext, LPDDENUMSURFACESCALLBACK7 lpEnumSurfacesCallback)
{
	DDrawMethodProlog(dwFlags, lpContext, lpEnumSurfacesCallback);
	DDrawPrepareEnumSurfaces(lpEnumSurfacesCallback, lpContext);

	HRESULT hResult;

#if DDRAW_PROXY
	hResult = DDrawCallMethod(EnumOverlayZOrders)(dwFlags, lpContext, lpEnumSurfacesCallback);
#else
	hResult = DDERR_UNSUPPORTED;
#endif // DDRAW_PROXY

	DDrawFinishEnumSurfaces(lpEnumSurfacesCallback, lpContext);
	DDrawMethodEpilog(hResult);
}

HRESULT STDCALL CDirectDrawSurface7::Flip(LPDIRECTDRAWSURFACE7 lpDDSurfaceTargetOverride, DWORD dwFlags)
{
	DDrawMethodProlog(lpDDSurfaceTargetOverride, dwFlags);
	
	logSurfaceInfo("this", this);
	DDrawDebugLogObject(lpDDSurfaceTargetOverride);
	DDrawDebugLogFlags(FlagsSurfaceFlip, dwFlags);

	HRESULT hResult;

#if DDRAW_PROXY
	lpDDSurfaceTargetOverride = CDirectDrawSurface7::classToInterfacePointer(lpDDSurfaceTargetOverride);

#if 1
	{
		DDSURFACEDESC2 ddSurfaceDesc2 = {0};
		ddSurfaceDesc2.dwSize = sizeof(ddSurfaceDesc2);
		GetSurfaceDesc(&ddSurfaceDesc2);
		DDrawDebugLogObject(&ddSurfaceDesc2);
	}
#endif

	hResult = DDrawCallMethod(Flip)(lpDDSurfaceTargetOverride, dwFlags);

#if 1
	{
		while (GetFlipStatus(DDGFS_ISFLIPDONE) == DDERR_WASSTILLDRAWING);

		DDSURFACEDESC2 ddSurfaceDesc2 = {0};
		ddSurfaceDesc2.dwSize = sizeof(ddSurfaceDesc2);
		GetSurfaceDesc(&ddSurfaceDesc2);
		DDrawDebugLogObject(&ddSurfaceDesc2);
	}
#endif


#else

	// Flip swaps buffers only; no pixels are copied, so no clipper applies.
	acquireAccess();
	
	if (hasCaps(DDSCAPS_FLIP))
	{
		if (lpDDSurfaceTargetOverride != NULL)
		{
			CDirectDrawSurface7* overrideSurface = interfaceCast(lpDDSurfaceTargetOverride);
			if (overrideSurface == this)
			{
				m_flippingChain = overrideSurface;
				hResult = DD_OK;
			}
			else
			{
				hResult = DDERR_INVALIDPARAMS; // TODO: Is this correct error code?
				
				CDirectDrawSurface7* backbuffer = m_backbuffer;
				while (backbuffer != NULL)
				{
					if (overrideSurface == backbuffer)
					{
						m_flippingChain = overrideSurface;
						hResult = DD_OK;
						break;
					}

					backbuffer = backbuffer->m_backbuffer;
				}
			}
		}
		else
		{
			m_flippingChain = m_flippingChain->m_backbuffer;

			if (m_flippingChain == NULL)
				m_flippingChain = this;

			if (m_backbuffer != NULL)
			{
				void* tmp = m_ddSurfaceDesc2.lpSurface;
				m_ddSurfaceDesc2.lpSurface = m_backbuffer->m_ddSurfaceDesc2.lpSurface;
				m_backbuffer->m_ddSurfaceDesc2.lpSurface = tmp;
			}

			if (hasCaps(DDSCAPS_PRIMARYSURFACE))
				m_directDraw->renderFrame();

			hResult = DD_OK;
		}
	} else hResult = DDERR_NOTFLIPPABLE;

	releaseAccess();
	
#endif // DDRAW_PROXY

	DDrawMethodEpilog(hResult);
}

HRESULT STDCALL CDirectDrawSurface7::GetAttachedSurface(LPDDSCAPS2 lpDDSCaps2, LPDIRECTDRAWSURFACE7 FAR *lplpDDAttachedSurface)
{
	DDrawMethodProlog(lpDDSCaps2, lplpDDAttachedSurface);
	DDrawPrepareSurfaceCaps2(lpDDSCaps2);

	DDrawDebugLogObject(lpDDSCaps2);

	HRESULT hResult;

#if DDRAW_PROXY
	LPDIRECTDRAWSURFACE7 lpDDAttachedSurface = NULL;

	hResult = DDrawCallMethod(GetAttachedSurface)(lpDDSCaps2, &lpDDAttachedSurface);

	*lplpDDAttachedSurface = CDirectDrawSurface7::interfaceToClassPointer(lpDDAttachedSurface);
#else
	if (lplpDDAttachedSurface != NULL)
	{
		CDirectDrawSurface7* surface;

		acquireAccess();

		if ((lpDDSCaps2->dwCaps & DDSCAPS_BACKBUFFER) == DDSCAPS_BACKBUFFER)
		{
			DDrawDebugLog("Returning first backbuffer surface...");
			surface = m_backbuffer;
		}
		else if ((lpDDSCaps2->dwCaps & DDSCAPS_FLIP) == DDSCAPS_FLIP)
		{	// tripple-buffering! http://forum.grafika.cz/read.php?39,1302301,1302301,quote=1
			DDrawDebugLog("Returning second backbuffer surface...");
			surface = m_backbuffer->m_backbuffer;
		}
		else if ((lpDDSCaps2->dwCaps & DDSCAPS_VIDEOMEMORY) == DDSCAPS_VIDEOMEMORY)
		{
			DDrawDebugLog("Returning this surface...");
			surface = this; // TODO:
		}
		else
		{
			DDrawErrorLog("Requesting unknown surface!");
			surface = NULL;
		}

		releaseAccess();

		if (surface == NULL)
		{
			DDrawErrorLog("Returning NULL surface!");
			*lplpDDAttachedSurface = NULL;

			hResult = DDERR_NOTFOUND;
		}
		else
		{
			surface->increaseReference();
			*lplpDDAttachedSurface = reinterpret_cast<LPDIRECTDRAWSURFACE7>(surface->getInterfacePointer());
			hResult = DD_OK;
		}

	} else hResult = DDERR_INVALIDPARAMS;

#endif // DDRAW_PROXY

	DDrawFinishSurfaceCaps2(lpDDSCaps2);
	DDrawMethodEpilog(hResult);
}

HRESULT STDCALL CDirectDrawSurface7::GetBltStatus(DWORD dwFlags)
{
	DDrawMethodProlog(dwFlags);

	HRESULT hResult;

#if DDRAW_PROXY
	hResult = DDrawCallMethod(GetBltStatus)(dwFlags);
#else
	hResult = DD_OK;
#endif // DDRAW_PROXY

	DDrawMethodEpilog(hResult);
}

HRESULT STDCALL CDirectDrawSurface7::GetCaps(LPDDSCAPS2 lpDDSCaps2)
{
	DDrawDebugLog("GetCaps called");
	DDrawMethodProlog(lpDDSCaps2);
	DDrawPrepareSurfaceCaps2(lpDDSCaps2);

	HRESULT hResult;

#if DDRAW_PROXY
	hResult = DDrawCallMethod(GetCaps)(lpDDSCaps2);
#else
	
	if (lpDDSCaps2 != NULL)
	{
		//acquireAccess();

		*lpDDSCaps2 = m_ddSurfaceDesc2.ddsCaps;

		//releaseAccess();

		hResult = DD_OK;
	} else hResult = DDERR_INVALIDPARAMS;

#endif // DDRAW_PROXY

	DDrawFinishSurfaceCaps2(lpDDSCaps2);
	DDrawMethodEpilog(hResult);
}

HRESULT STDCALL CDirectDrawSurface7::GetClipper(LPDIRECTDRAWCLIPPER FAR *lplpDDClipper)
{
	DDrawMethodProlog(lplpDDClipper);

	HRESULT hResult;

#if DDRAW_PROXY
	hResult = DDrawCallMethod(GetClipper)(lplpDDClipper);
#else
	if (lplpDDClipper != NULL)
	{
		acquireAccess();

		*lplpDDClipper = reinterpret_cast<LPDIRECTDRAWCLIPPER>(m_clipper);

		if (m_clipper != NULL)
			m_clipper->increaseReference();

		releaseAccess();

		hResult = DD_OK;
	} else hResult = DDERR_INVALIDPARAMS;

#endif // DDRAW_PROXY

	DDrawMethodEpilog(hResult);
}

HRESULT STDCALL CDirectDrawSurface7::GetColorKey(DWORD dwFlags, LPDDCOLORKEY lpDDColorKey)
{
	DDrawMethodProlog(dwFlags, lpDDColorKey);

	DDrawDebugLogFlags(FlagsColorKey, dwFlags);

	HRESULT hResult;

#if DDRAW_PROXY
	hResult = DDrawCallMethod(GetColorKey)(dwFlags, lpDDColorKey);
#else

	if (lpDDColorKey != NULL)
	{
		acquireAccess();

		const LPDDCOLORKEY lpDDFoundColorKey = getColorKey(dwFlags);
		if (lpDDFoundColorKey != NULL)
		{
			*lpDDColorKey = *lpDDFoundColorKey;
			hResult = DD_OK;
		} else hResult = DDERR_NOCOLORKEY;

		releaseAccess();

	} else hResult = DDERR_INVALIDPARAMS;
	
#endif // DDRAW_PROXY

	DDrawMethodEpilog(hResult);
}

HRESULT STDCALL CDirectDrawSurface7::GetDC(HDC FAR *lphDC)
{
	DDrawDebugLog("GetDC called");
	DDrawMethodProlog(lphDC);

	HRESULT hResult;

#if DDRAW_PROXY
	hResult = DDrawCallMethod(GetDC)(lphDC);
#else
	if (lphDC != NULL)
	{
		acquireAccess();

		validateSystemMemory();

		Framebuffer* framebuffer = getCurrentFramebuffer();
		if ((framebuffer->hDC != NULL) && (m_ddSurfaceDesc2.lpSurface != NULL))
		{
			*lphDC = framebuffer->hDC;
			hResult = DD_OK;
		}
		else
		{
			*lphDC = NULL;
			DDrawErrorLog("Unable to get surface device context without pixel storage!");
			hResult = DDERR_OUTOFMEMORY;
		}

		releaseAccess();
	} else hResult = DDERR_INVALIDPARAMS;

#endif // DDRAW_PROXY

	DDrawMethodEpilog(hResult);
}

HRESULT STDCALL CDirectDrawSurface7::GetFlipStatus(DWORD dwFlags)
{
	DDrawMethodProlog(dwFlags);

	HRESULT hResult;

#if DDRAW_PROXY
	hResult = DDrawCallMethod(GetFlipStatus)(dwFlags);
#else
	hResult = DDERR_UNSUPPORTED;
#endif // DDRAW_PROXY

	DDrawMethodEpilog(hResult);
}

HRESULT STDCALL CDirectDrawSurface7::GetOverlayPosition(LPLONG lplX, LPLONG lplY)
{
	DDrawMethodProlog(lplX, lplY);

	HRESULT hResult;

#if DDRAW_PROXY
	hResult = DDrawCallMethod(GetOverlayPosition)(lplX, lplY);
#else
	hResult = DDERR_UNSUPPORTED;
#endif // DDRAW_PROXY

	DDrawMethodEpilog(hResult);
}

HRESULT STDCALL CDirectDrawSurface7::GetPalette(LPDIRECTDRAWPALETTE FAR *lplpDDPalette)
{
	DDrawMethodProlog(lplpDDPalette);

	HRESULT hResult;

#if DDRAW_PROXY
	LPDIRECTDRAWPALETTE lpDDPalette = NULL;

	hResult = DDrawCallMethod(GetPalette)(&lpDDPalette);

	*lplpDDPalette = CDirectDrawPalette::interfaceToClassPointer(lpDDPalette);
#else
	if (lplpDDPalette != NULL)
	{
		acquireAccess();

		*lplpDDPalette = reinterpret_cast<LPDIRECTDRAWPALETTE>(m_palette);

		if (m_palette != NULL)
			m_palette->increaseReference();

		releaseAccess();

		hResult = DD_OK;
	} else hResult = DDERR_INVALIDPARAMS;

#endif // DDRAW_PROXY

	DDrawMethodEpilog(hResult);
}

HRESULT STDCALL CDirectDrawSurface7::GetPixelFormat(LPDDPIXELFORMAT lpDDPixelFormat)
{
	DDrawMethodProlog(lpDDPixelFormat);

	HRESULT hResult;

#if DDRAW_PROXY
	hResult = DDrawCallMethod(GetPixelFormat)(lpDDPixelFormat);
#else
	if (lpDDPixelFormat != NULL)
	{
		// acquireAccess();

		DxEmuSafeStructCopy(lpDDPixelFormat, getPixelFormat(), dwSize);
		
		// releaseAccess();

		hResult = DD_OK;
	} else hResult = DDERR_INVALIDPARAMS;
#endif // DDRAW_PROXY

	DDrawMethodEpilog(hResult);
}

HRESULT STDCALL CDirectDrawSurface7::GetSurfaceDesc(LPDDSURFACEDESC2 lpDDSurfaceDesc2)
{
	DDrawMethodProlog(lpDDSurfaceDesc2);
	DDrawPrepareSurfaceDesc2(lpDDSurfaceDesc2);

	HRESULT hResult;

#if DDRAW_PROXY
	hResult = DDrawCallMethod(GetSurfaceDesc)(lpDDSurfaceDesc2);

	// lpDDSurfaceDesc2->lpSurface = reinterpret_cast<LPVOID>(CDirectDrawSurface7::interfaceToClassPointer(reinterpret_cast<LPDIRECTDRAWSURFACE7>(lpDDSurfaceDesc2->lpSurface)));
#else
	if (lpDDSurfaceDesc2 != NULL)
	{
		acquireAccess();

		*lpDDSurfaceDesc2 = m_ddSurfaceDesc2;
		// Real DirectDraw never exposes the pixel pointer through GetSurfaceDesc,
		// even while the surface is locked (see Wine ddraw test_surface_desc_lock).
		lpDDSurfaceDesc2->lpSurface = NULL;

		DDrawDebugLogObject(lpDDSurfaceDesc2);

		releaseAccess();

		hResult = DD_OK;
	} else hResult = DDERR_INVALIDPARAMS;

#endif // DDRAW_PROXY

	DDrawFinishSurfaceDesc2(lpDDSurfaceDesc2);
	DDrawMethodEpilog(hResult);
}

HRESULT STDCALL CDirectDrawSurface7::Initialize(LPDIRECTDRAW lpDD, LPDDSURFACEDESC2 lpDDSurfaceDesc2)
{
	DDrawDebugLog("Initialize called");
	DDrawMethodProlog(lpDD, lpDDSurfaceDesc2);
	DDrawPrepareSurfaceDesc2(lpDDSurfaceDesc2);

	DDrawDebugLogObject(lpDD);
	DDrawDebugLogObject(lpDDSurfaceDesc2);

	HRESULT hResult;

#if DDRAW_PROXY
	hResult = DDrawCallMethod(Initialize)(lpDD, lpDDSurfaceDesc2);
#else

	acquireAccess();

	if (m_directDraw != NULL)
	{
		hResult = DDERR_ALREADYINITIALIZED;
	}
	else
	{
		CDirectDraw7* directDraw = CDirectDraw7::interfaceCast(reinterpret_cast<LPDIRECTDRAW7>(lpDD));
		hResult = initializeInternal(reinterpret_cast<LPDIRECTDRAW>(directDraw), lpDDSurfaceDesc2);
		m_initResult = hResult;
	}

	releaseAccess();

#endif // DDRAW_PROXY

	DDrawFinishSurfaceDesc2(lpDDSurfaceDesc2);
	DDrawMethodEpilog(hResult);
}

HRESULT STDCALL CDirectDrawSurface7::IsLost(Void)
{
	HRESULT hResult;

#if DDRAW_PROXY
	hResult = DDrawCallMethod(IsLost)();
#else
	hResult = DD_OK;
#endif // DDRAW_PROXY

	// Polled constantly by games: log only failures.
	if ((hResult != DD_OK) && DxEmu::isDebugEnabled())
		DxEmu::debugLog("DirectDraw", "IsLost returned 0x%.8X", static_cast<unsigned>(hResult));

	return hResult;
}

HRESULT STDCALL CDirectDrawSurface7::Lock(LPRECT lpDestRect, LPDDSURFACEDESC2 lpDDSurfaceDesc2, DWORD dwFlags, HANDLE hEvent)
{

	DDrawMethodProlog(lpDestRect, lpDDSurfaceDesc2, dwFlags, hEvent);
	DDrawPrepareSurfaceDesc2(lpDDSurfaceDesc2);

	logSurfaceInfo("this", this);
	DDrawDebugLogObject(lpDestRect);
	DDrawDebugLogObject(lpDDSurfaceDesc2);
	DDrawDebugLogFlags(FlagsSurfaceLock, dwFlags);

	HRESULT hResult;

#if DDRAW_PROXY
	//lpDDSurfaceDesc2->lpSurface = (LPVOID) CDirectDrawSurface7::classToInterfacePointer((LPDIRECTDRAWSURFACE7) (lpDDSurfaceDesc2->lpSurface));

	hResult = DDrawCallMethod(Lock)(lpDestRect, lpDDSurfaceDesc2, dwFlags, hEvent);
	DDrawDebugLogObject(lpDDSurfaceDesc2);
#else

	if (lpDDSurfaceDesc2 != NULL)
	{
		acquireAccess();

		if (m_lockInfo.bIsLocked != TRUE)
		{
			if ((isPrimarySurface()) || ((dwFlags & DDLOCK_NOSYSLOCK) != DDLOCK_NOSYSLOCK))
			{
				// TODO: ?
			}

			*lpDDSurfaceDesc2 = m_ddSurfaceDesc2;
			lpDDSurfaceDesc2->lpSurface = lockSurfaceRegion(lpDestRect, dwFlags);
			DDrawDebugLog("\tLock result[lpSurface=0x%p; lPitch=%u; dwFlags=0x%.8X]",
				lpDDSurfaceDesc2->lpSurface, lpDDSurfaceDesc2->lPitch, lpDDSurfaceDesc2->dwFlags);
			if (lpDDSurfaceDesc2->lpSurface != NULL)
			{
				hResult = DD_OK;
			}
			else
			{
				DDrawErrorLog("Unable to lock surface without pixel storage!");
				hResult = DDERR_OUTOFMEMORY;
			}
		}
		else
		{
			DDrawErrorLog("Trying to lock already locked surface!");
			hResult = DDERR_INVALIDPARAMS;
		}

		releaseAccess();

	} else hResult = DDERR_INVALIDPARAMS;

#endif // DDRAW_PROXY

	DDrawFinishSurfaceDesc2(lpDDSurfaceDesc2);
	DDrawMethodEpilog(hResult);
}

HRESULT STDCALL CDirectDrawSurface7::ReleaseDC(HDC hDC)
{
	DDrawMethodProlog(hDC);

	HRESULT hResult;

#if DDRAW_PROXY
	hResult = DDrawCallMethod(ReleaseDC)(hDC);
#else
	::GdiFlush();

	acquireAccess();

	updateSurfaceRegion(NULL, NULL);

	releaseAccess();

	hResult = DD_OK;
#endif // DDRAW_PROXY

	DDrawMethodEpilog(hResult);
}

HRESULT STDCALL CDirectDrawSurface7::Restore(Void)
{
	DDrawDebugLog("Restore called");
	DDrawMethodProlog(0);

	HRESULT hResult;

#if DDRAW_PROXY
	hResult = DDrawCallMethod(Restore)();
#else
	hResult = DD_OK;
#endif // DDRAW_PROXY

	DDrawMethodEpilog(hResult);
}

HRESULT STDCALL CDirectDrawSurface7::SetClipper(LPDIRECTDRAWCLIPPER lpDDClipper)
{
	DDrawMethodProlog(lpDDClipper);
	
	DDrawDebugLogObject(lpDDClipper);

	HRESULT hResult;

#if DDRAW_PROXY

	lpDDClipper = reinterpret_cast<LPDIRECTDRAWCLIPPER>(CDirectDrawClipper::classToInterfacePointer(lpDDClipper));
	hResult = DDrawCallMethod(SetClipper)(lpDDClipper);
#else

	DDrawDebugLog("SetClipper acquireAccess");
	acquireAccess();

	CDirectDrawClipper* clipper = reinterpret_cast<CDirectDrawClipper*>(lpDDClipper);
	DDrawDebugLog("SetClipper clipper=%p m_clipper=%p", clipper, m_clipper);

	if (clipper != m_clipper)
	{
		if (m_clipper != NULL)
		{
			DDrawDebugLog("SetClipper dec old");
			m_clipper->decreaseReference();
		}

		m_clipper = clipper;

		if (m_clipper != NULL)
		{
			DDrawDebugLog("SetClipper inc new");
			m_clipper->increaseReference();
		}
	}

	releaseAccess();
	DDrawDebugLog("SetClipper done");
	hResult = DD_OK;
#endif // DDRAW_PROXY

	DDrawMethodEpilog(hResult);
}

HRESULT STDCALL CDirectDrawSurface7::SetColorKey(DWORD dwFlags, LPDDCOLORKEY lpDDColorKey)
{
	DDrawMethodProlog(dwFlags, lpDDColorKey);

	DDrawDebugLogFlags(FlagsColorKey, dwFlags);
	DDrawDebugLogObject(lpDDColorKey);
	
	HRESULT hResult;

#if DDRAW_PROXY
	hResult = DDrawCallMethod(SetColorKey)(dwFlags, lpDDColorKey);
#else

	acquireAccess();

	BOOL bResult = setColorKey(dwFlags, lpDDColorKey);

	releaseAccess();

	hResult = ((bResult == TRUE) ? DD_OK : DDERR_INVALIDPARAMS);

#endif // DDRAW_PROXY

	DDrawMethodEpilog(hResult);
}

HRESULT STDCALL CDirectDrawSurface7::SetOverlayPosition(LONG lX, LONG lY)
{
	DDrawMethodProlog(lX, lY);

	HRESULT hResult;

#if DDRAW_PROXY
	hResult = DDrawCallMethod(SetOverlayPosition)(lX, lY);
#else
	hResult = DDERR_UNSUPPORTED;
#endif // DDRAW_PROXY

	DDrawMethodEpilog(hResult);
}

HRESULT STDCALL CDirectDrawSurface7::SetPalette(LPDIRECTDRAWPALETTE FAR lpDDPalette)
{
	DDrawMethodProlog(lpDDPalette);

	DDrawDebugLogObject(lpDDPalette);

	HRESULT hResult;

#if DDRAW_PROXY
	lpDDPalette = CDirectDrawPalette::classToInterfacePointer(lpDDPalette);

	hResult = DDrawCallMethod(SetPalette)(lpDDPalette);
#else

	if (isPalettized())
	{
		acquireAccess();

		CDirectDrawPalette* palette = reinterpret_cast<CDirectDrawPalette*>(lpDDPalette);

		if (palette != m_palette)
		{
			if (m_palette != NULL)
				m_palette->removeAttachment(hasCaps(DDSCAPS_PRIMARYSURFACE));

			m_palette = palette;

			if (m_palette != NULL)
			{
				m_palette->addAttachment(hasCaps(DDSCAPS_PRIMARYSURFACE));
			}
		}

		releaseAccess();
		hResult = DD_OK;
	} else hResult = DDERR_NOTPALETTIZED;

#endif // DDRAW_PROXY

	DDrawMethodEpilog(hResult);
}

HRESULT STDCALL CDirectDrawSurface7::Unlock(LPRECT lpRect)
{
	DDrawMethodProlog(lpRect);
	
	logSurfaceInfo("this", this);
	if ((m_parentObject != NULL) && (m_parentObject->hasSurfaceLockRect()))
		DDrawDebugLogObject(lpRect);
	else DDrawDebugLog("lpRect[Pointer = 0x%p]", lpRect);

	HRESULT hResult;

#if DDRAW_PROXY
	hResult = DDrawCallMethod(Unlock)(lpRect);
#else

	acquireAccess();

	if (m_lockInfo.bIsLocked == TRUE)
	{
		unlockSurfaceRegion(NULL);

		if ((isPrimarySurface()) || ((m_lockInfo.dwFlags & DDLOCK_NOSYSLOCK) != DDLOCK_NOSYSLOCK))
		{

		}

		hResult = DD_OK;
	}
	else 
	{	
		DDrawErrorLog("Trying to unlock non-locked surface!");
		hResult = DDERR_NOTLOCKED;
	}

	releaseAccess();

	if (hResult == DD_OK)
		renderFrameIfPrimary();

#endif // DDRAW_PROXY

	DDrawMethodEpilog(hResult);
}

HRESULT STDCALL CDirectDrawSurface7::UpdateOverlay(LPRECT lpSrcRect, LPDIRECTDRAWSURFACE7 lpDDDestSurface, LPRECT lpDestRect, DWORD dwFlags, LPDDOVERLAYFX lpDDOverlayFx)
{
	DDrawMethodProlog(lpSrcRect, lpDDDestSurface, lpDestRect, dwFlags, lpDDOverlayFx);

	DDrawDebugLogObject(lpSrcRect);
	DDrawDebugLogObject(lpDDDestSurface);
	DDrawDebugLogObject(lpDestRect);

	HRESULT hResult;

#if DDRAW_PROXY
	lpDDDestSurface = CDirectDrawSurface7::classToInterfacePointer(lpDDDestSurface);

	DDOVERLAYFX overlayFxCopy = {};
	LPDDOVERLAYFX lpProxyOverlayFx = lpDDOverlayFx;
	if (lpDDOverlayFx != NULL)
	{
		overlayFxCopy = *lpDDOverlayFx;
		overlayFxCopy.lpDDSAlphaDest = reinterpret_cast<LPDIRECTDRAWSURFACE>(CDirectDrawSurface7::classToInterfacePointer(reinterpret_cast<LPDIRECTDRAWSURFACE7>(overlayFxCopy.lpDDSAlphaDest)));
		overlayFxCopy.lpDDSAlphaSrc = reinterpret_cast<LPDIRECTDRAWSURFACE>(CDirectDrawSurface7::classToInterfacePointer(reinterpret_cast<LPDIRECTDRAWSURFACE7>(overlayFxCopy.lpDDSAlphaSrc)));
		lpProxyOverlayFx = &overlayFxCopy;
	}

	hResult = DDrawCallMethod(UpdateOverlay)(lpSrcRect, lpDDDestSurface, lpDestRect, dwFlags, lpProxyOverlayFx);
#else
	hResult = DDERR_UNSUPPORTED;
#endif // DDRAW_PROXY

	DDrawMethodEpilog(hResult);
}

HRESULT STDCALL CDirectDrawSurface7::UpdateOverlayDisplay(DWORD dwFlags)
{
	DDrawMethodProlog(dwFlags);

	HRESULT hResult;

#if DDRAW_PROXY
	hResult = DDrawCallMethod(UpdateOverlayDisplay)(dwFlags);
#else
	hResult = DDERR_UNSUPPORTED;
#endif // DDRAW_PROXY

	DDrawMethodEpilog(hResult);
}

HRESULT STDCALL CDirectDrawSurface7::UpdateOverlayZOrder(DWORD dwFlags, LPDIRECTDRAWSURFACE7 lpDDSReference)
{
	DDrawMethodProlog(dwFlags, lpDDSReference);

	DDrawDebugLogObject(lpDDSReference);

	HRESULT hResult;

#if DDRAW_PROXY
	lpDDSReference = CDirectDrawSurface7::classToInterfacePointer(lpDDSReference);

	hResult = DDrawCallMethod(UpdateOverlayZOrder)(dwFlags, lpDDSReference);
#else
	hResult = DDERR_UNSUPPORTED;
#endif // DDRAW_PROXY

	DDrawMethodEpilog(hResult);
}

HRESULT STDCALL CDirectDrawSurface7::GetDDInterface(LPVOID FAR *lplpDD)
{
	DDrawDebugLog("GetDDInterface called");
	DDrawMethodProlog(lplpDD);

	HRESULT hResult;
	
#if DDRAW_PROXY
	hResult = DDrawCallMethod(GetDDInterface)(lplpDD);
#else

	if (lplpDD != NULL)
	{
		//acquireAccess();

		*lplpDD = m_directDraw->getInterfacePointer();
		m_directDraw->increaseReference();

		//releaseAccess();

		hResult = DD_OK;
	} else hResult = DDERR_INVALIDPARAMS;

#endif // DDRAW_PROXY

	DDrawMethodEpilog(hResult);
}

HRESULT STDCALL CDirectDrawSurface7::PageLock(DWORD dwFlags)
{
	DDrawMethodProlog(dwFlags);

	HRESULT hResult;

#if DDRAW_PROXY
	hResult = DDrawCallMethod(PageLock)(dwFlags);
#else
	hResult = DD_OK;
#endif // DDRAW_PROXY

	DDrawMethodEpilog(hResult);
}

HRESULT STDCALL CDirectDrawSurface7::PageUnlock(DWORD dwFlags)
{
	DDrawMethodProlog(dwFlags);

	HRESULT hResult;

#if DDRAW_PROXY
	hResult = DDrawCallMethod(PageUnlock)(dwFlags);
#else
	hResult = DD_OK;
#endif // DDRAW_PROXY

	DDrawMethodEpilog(hResult);
}

HRESULT STDCALL CDirectDrawSurface7::SetSurfaceDesc(LPDDSURFACEDESC2 lpDDSurfaceDesc2, DWORD dwFlags)
{
	DDrawMethodProlog(lpDDSurfaceDesc2, dwFlags);
	DDrawPrepareSurfaceDesc2(lpDDSurfaceDesc2);

	DDrawDebugLogObject(lpDDSurfaceDesc2);

	HRESULT hResult;

#if DDRAW_PROXY
	hResult = DDrawCallMethod(SetSurfaceDesc)(lpDDSurfaceDesc2, dwFlags);
#else
	hResult = DDERR_UNSUPPORTED;
#endif // DDRAW_PROXY

	DDrawFinishSurfaceDesc2(lpDDSurfaceDesc2);
	DDrawMethodEpilog(hResult);
}

HRESULT STDCALL CDirectDrawSurface7::SetPrivateData(REFGUID guidTag, LPVOID lpData, DWORD cbSize, DWORD dwFlags)
{
	DDrawMethodProlog(guidTag, lpData, cbSize, dwFlags);

	HRESULT hResult;

#if DDRAW_PROXY
	hResult = DDrawCallMethod(SetPrivateData)(guidTag, lpData, cbSize, dwFlags);
#else
	
	if ((lpData != NULL) && (cbSize != 0))
	{
		acquireAccess();

		PrivateData* previousEntry = NULL;
		PrivateData* currentEntry = m_privateData;

		while (currentEntry != NULL)
		{
			if (currentEntry->guidTag == guidTag)
				break;

			previousEntry = currentEntry;
			currentEntry = currentEntry->nextEntry;
		}

		if (currentEntry != NULL)
		{
			if ((currentEntry->dwFlags & DDSPD_IUNKNOWNPOINTER) == DDSPD_IUNKNOWNPOINTER)
			{
				LPUNKNOWN lpUnknown = reinterpret_cast<LPUNKNOWN>(currentEntry->lpData);
				if (lpUnknown != NULL)
				{
					DDrawDebugLog("Releasing interface 0x%p", lpUnknown);
					lpUnknown->Release();
				}
			}
			else
			{
				delete[] currentEntry->lpData;
			}
		}
		else
		{
			currentEntry = new PrivateData;
			currentEntry->nextEntry = NULL;

			if (previousEntry != NULL)
				previousEntry->nextEntry = currentEntry;
			else m_privateData = currentEntry;
		}

		currentEntry->guidTag = guidTag;
		currentEntry->dwSize = cbSize;
		currentEntry->dwFlags = dwFlags;
		
		if ((dwFlags & DDSPD_IUNKNOWNPOINTER) == DDSPD_IUNKNOWNPOINTER)
		{
			currentEntry->lpData = lpData;
		}
		else
		{
			currentEntry->lpData = new CHAR[cbSize];

			Utils::copyMemory(currentEntry->lpData, lpData, cbSize);
			hResult = DD_OK;
		}

		releaseAccess();

		hResult = DD_OK;
	} else hResult = DDERR_INVALIDPARAMS;

#endif // DDRAW_PROXY

	DDrawMethodEpilog(hResult);
}

HRESULT STDCALL CDirectDrawSurface7::GetPrivateData(REFGUID guidTag, LPVOID lpBuffer, LPDWORD lpcbBufferSize)
{
	DDrawMethodProlog(guidTag, lpBuffer, lpcbBufferSize);

	HRESULT hResult;

#if DDRAW_PROXY
	hResult = DDrawCallMethod(GetPrivateData)(guidTag, lpBuffer, lpcbBufferSize);
#else

	if ((lpBuffer != NULL) && (lpcbBufferSize != NULL))
	{
		// TODO: DDSPD_VOLATILE & DDERR_EXPIRED

		hResult = DDERR_NOTFOUND;

		acquireAccess();

		PrivateData* previousEntry = NULL;
		PrivateData* currentEntry = m_privateData;

		while (currentEntry != NULL)
		{
			if (currentEntry->guidTag == guidTag)
			{
				if ((currentEntry->dwFlags & DDSPD_IUNKNOWNPOINTER) == DDSPD_IUNKNOWNPOINTER)
				{
					LPUNKNOWN* lplpUnknown = reinterpret_cast<LPUNKNOWN*>(lpBuffer);
					*lplpUnknown = reinterpret_cast<LPUNKNOWN>(currentEntry->lpData);
				
					hResult = DD_OK;
				}
				else
				{
					if (*lpcbBufferSize < currentEntry->dwSize)
					{
						*lpcbBufferSize = currentEntry->dwSize;
						hResult = DDERR_MOREDATA;
					}
					else
					{
						Utils::copyMemory(lpBuffer, currentEntry->lpData, currentEntry->dwSize);
						hResult = DD_OK;
					}
				}
				
				break;
			}

			previousEntry = currentEntry;
			currentEntry = currentEntry->nextEntry;
		}

		releaseAccess();
	} else hResult = DDERR_INVALIDPARAMS;

#endif // DDRAW_PROXY

	DDrawMethodEpilog(hResult);
}

HRESULT STDCALL CDirectDrawSurface7::FreePrivateData(REFGUID guidTag)
{
	DDrawMethodProlog(guidTag);

	HRESULT hResult;

#if DDRAW_PROXY
	hResult = DDrawCallMethod(FreePrivateData)(guidTag);
#else

	hResult = DDERR_NOTFOUND;

	PrivateData* previousEntry = NULL;
	PrivateData* currentEntry = m_privateData;

	while (currentEntry != NULL)
	{
		if (currentEntry->guidTag == guidTag)
		{
			if (previousEntry != NULL)
				previousEntry->nextEntry = currentEntry->nextEntry;
			else m_privateData = currentEntry->nextEntry;
			
			if ((currentEntry->dwFlags & DDSPD_IUNKNOWNPOINTER) == DDSPD_IUNKNOWNPOINTER)
			{
				LPUNKNOWN lpUnknown = reinterpret_cast<LPUNKNOWN>(currentEntry->lpData);
				if (lpUnknown != NULL)
				{
					DDrawDebugLog("Releasing interface 0x%p", lpUnknown);
					lpUnknown->Release();
				}
			}
			else
			{
				delete[] currentEntry->lpData;
			}

			delete currentEntry;
			hResult = DD_OK;
			break;
		}

		previousEntry = currentEntry;
		currentEntry = currentEntry->nextEntry;
	}

#endif // DDRAW_PROXY

	DDrawMethodEpilog(hResult);
}

HRESULT STDCALL CDirectDrawSurface7::GetUniquenessValue(LPDWORD lpValue)
{
	DDrawMethodProlog(lpValue);

	HRESULT hResult;

#if DDRAW_PROXY
	hResult = DDrawCallMethod(GetUniquenessValue)(lpValue);
#else

	if (lpValue != NULL)
	{
		*lpValue = m_dwUniquenessValue; // TODO: InterlockedRead?
		hResult = DD_OK;
	} else hResult = DDERR_INVALIDPARAMS;
	
#endif // DDRAW_PROXY

	DDrawMethodEpilog(hResult);
}

HRESULT STDCALL CDirectDrawSurface7::ChangeUniquenessValue(Void)
{
	DDrawMethodProlog(0);

	HRESULT hResult;

#if DDRAW_PROXY
	hResult = DDrawCallMethod(ChangeUniquenessValue)();
#else
	AtomicInc(&m_dwUniquenessValue);
	hResult = DD_OK;
#endif // DDRAW_PROXY

	DDrawMethodEpilog(hResult);
}

HRESULT STDCALL CDirectDrawSurface7::SetPriority(DWORD dwPriority)
{
	DDrawMethodProlog(dwPriority);

	HRESULT hResult;

#if DDRAW_PROXY
	hResult = DDrawCallMethod(SetPriority)(dwPriority);
#else
	m_dwPriority = m_dwPriority;
	hResult = DD_OK;
#endif // DDRAW_PROXY

	DDrawMethodEpilog(hResult);
}

HRESULT STDCALL CDirectDrawSurface7::GetPriority(LPDWORD lpdwPriority)
{
	DDrawMethodProlog(lpdwPriority);

	HRESULT hResult;

#if DDRAW_PROXY
	hResult = DDrawCallMethod(GetPriority)(lpdwPriority);
#else
	if (lpdwPriority != NULL)
	{
		*lpdwPriority = m_dwPriority;
		hResult = DD_OK;
	} else hResult = DDERR_INVALIDPARAMS;
	
#endif // DDRAW_PROXY

	DDrawMethodEpilog(hResult);
}

HRESULT STDCALL CDirectDrawSurface7::SetLOD(DWORD dwMaxLOD)
{
	DDrawMethodProlog(dwMaxLOD);

	HRESULT hResult;

#if DDRAW_PROXY
	hResult = DDrawCallMethod(SetLOD)(dwMaxLOD);
#else
	m_dwMaxLOD = dwMaxLOD;
	hResult = DD_OK;
#endif // DDRAW_PROXY

	DDrawMethodEpilog(hResult);
}

HRESULT STDCALL CDirectDrawSurface7::GetLOD(LPDWORD lpdwMaxLOD)
{
	DDrawMethodProlog(lpdwMaxLOD);

	HRESULT hResult;

#if DDRAW_PROXY
	hResult = DDrawCallMethod(GetLOD)(lpdwMaxLOD);
#else

	if (lpdwMaxLOD != NULL)
	{
		*lpdwMaxLOD = m_dwMaxLOD;
		hResult = DD_OK;
	} else hResult = DDERR_INVALIDPARAMS;

#endif // DDRAW_PROXY

	DDrawMethodEpilog(hResult);
}

//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////


#if !DDRAW_PROXY

Bool CDirectDrawSurface7::acquireAccess()
{
	LockMutex(&m_accessLock.csLockGuard);

	const DWORD dwThreadId = ::GetCurrentThreadId();

#if !DDRAW_NO_LOCK_MSG
	if (/*(m_accessLock.lLockCounter >= 1) || */((m_accessLock.dwLockOwner != 0) && (m_accessLock.dwLockOwner != dwThreadId)))
		DDrawErrorLog("Acquiring already acquired access lock! [OwnerThreadId = 0x%p; CurrentThreadId = 0x%p]", m_accessLock.dwLockOwner, dwThreadId);
	else DDrawDebugLog("Acquiring access lock [ThreadId = 0x%p]", dwThreadId);
#endif // DDRAW_NO_LOCK_MSG

	m_accessLock.dwLockOwner = dwThreadId;
	if (AtomicInc(&m_accessLock.lLockCounter) > 1)
		{} //Breakpoint();

	return True;
}

Bool CDirectDrawSurface7::releaseAccess()
{
	const DWORD dwThreadId = ::GetCurrentThreadId();

#if !DDRAW_NO_LOCK_MSG
	if ((m_accessLock.lLockCounter <= 0) || (m_accessLock.dwLockOwner == 0))
		DDrawErrorLog("Releasing unacquired access lock! [OwnerThreadId = 0x%p; CurrentThreadId = 0x%p]", m_accessLock.dwLockOwner, dwThreadId);
	else DDrawDebugLog("Releasing access lock [ThreadId = 0x%p]", dwThreadId);
#endif // DDRAW_NO_LOCK_MSG

	m_accessLock.dwLockOwner = 0;
	if (AtomicDec(&m_accessLock.lLockCounter) > 0)
		{} // Breakpoint();

	UnlockMutex(&m_accessLock.csLockGuard);
	return True;
}

Bool CDirectDrawSurface7::isPrimarySurface() const
{
	return (hasCaps(DDSCAPS_PRIMARYSURFACE));
}

CDirectDrawClipper* CDirectDrawSurface7::getEffectiveClipper() const
{
	if (m_clipper != NULL && m_clipper->isWindowClipper() && ((m_directDraw->m_window.dwCoopLevelFlags & DDSCL_EXCLUSIVE) == DDSCL_EXCLUSIVE))
		return NULL;
	return m_clipper;
}

void CDirectDrawSurface7::renderFrameIfPrimary()
{
	if (isPrimarySurface() && !hasCaps(DDSCAPS_FLIP))
		m_directDraw->renderFrame();
}

Bool CDirectDrawSurface7::isOffscreenSurface() const
{
	return (hasCaps(DDSCAPS_OFFSCREENPLAIN));
}

Bool CDirectDrawSurface7::isBackbufferSurface() const
{
	return (hasCaps(DDSCAPS_BACKBUFFER));
}

Bool CDirectDrawSurface7::isPalettized() const
{
	return (m_ddSurfaceDesc2.ddpfPixelFormat.dwRGBBitCount == 8);
}

LPDDPIXELFORMAT CDirectDrawSurface7::getPixelFormat()
{
	return &m_ddSurfaceDesc2.ddpfPixelFormat;
}

const LPDDPIXELFORMAT CDirectDrawSurface7::getPixelFormat() const
{
	return const_cast<LPDDPIXELFORMAT>(&m_ddSurfaceDesc2.ddpfPixelFormat);
}

Int32u CDirectDrawSurface7::getWidth() const
{
	return m_ddSurfaceDesc2.dwWidth;
}

Int32u CDirectDrawSurface7::getHeight() const
{
	return m_ddSurfaceDesc2.dwHeight;
}

Int32u CDirectDrawSurface7::getBpp() const
{
	return m_ddSurfaceDesc2.ddpfPixelFormat.dwRGBBitCount;
}

Int32u CDirectDrawSurface7::getSizeInBytes() const
{
	return DirectDraw::getSurfacePixelsSize(const_cast<LPDDSURFACEDESC2>(&m_ddSurfaceDesc2));
}

Int32u CDirectDrawSurface7::getBackbufferCount() const
{
	return (((m_ddSurfaceDesc2.dwFlags & DDSD_BACKBUFFERCOUNT) == DDSD_BACKBUFFERCOUNT) ? m_ddSurfaceDesc2.dwBackBufferCount : 0);
}

Bool CDirectDrawSurface7::hasFlags(DWORD dwFlags) const
{
	return ((m_ddSurfaceDesc2.dwFlags & dwFlags) == dwFlags);
}

Bool CDirectDrawSurface7::hasCaps(DWORD dwCaps) const
{
	return (((m_ddSurfaceDesc2.dwFlags & DDSD_CAPS) == DDSD_CAPS) && ((m_ddSurfaceDesc2.ddsCaps.dwCaps & dwCaps) == dwCaps));
}

Bool CDirectDrawSurface7::hasPixelsChanged() const
{
	//const Framebuffer* framebuffer = getCurrentFramebuffer();

	if (m_dwUniquenessValue == m_dwLastUniquenessValue)
		return False;

	m_dwLastUniquenessValue = m_dwUniquenessValue;
	return True;
}

DWORD CDirectDrawSurface7::getColorMask() const
{
	const DDPIXELFORMAT& ddPixelFormat = m_ddSurfaceDesc2.ddpfPixelFormat;
	return (ddPixelFormat.dwRBitMask | ddPixelFormat.dwGBitMask | ddPixelFormat.dwBBitMask | ddPixelFormat.dwRGBAlphaBitMask);
}

BOOL CDirectDrawSurface7::unpackColor(DWORD dwColor, Int32f& r, Int32f& g, Int32f& b, Int32f& a) const
{
	if (isPalettized())
	{
		// palletized mode
		assert(False); // TODO:
		return FALSE;
	}

	const DDPIXELFORMAT& pf = m_ddSurfaceDesc2.ddpfPixelFormat;

	// Use the same normalized channel values that OpenGL samples from the texture.
	#define UnpackChannel(Value, Mask) \
		{ \
			Value = 0.0f; \
			if ((Mask) != 0) \
			{ \
				const DWORD shift = Utils::bitScan(Mask); \
				const DWORD bits = (dwColor & (Mask)) >> shift; \
				const DWORD range = (Mask) >> shift; \
				Value = Int32f(bits) / Int32f(range); \
			} \
		}

	UnpackChannel(r, pf.dwRBitMask);
	UnpackChannel(g, pf.dwGBitMask);
	UnpackChannel(b, pf.dwBBitMask);
	#undef UnpackChannel

	a = 1.0f;
	return TRUE;
}

LPDDCOLORKEY CDirectDrawSurface7::getColorKey(DWORD dwFlags)
{
	LPDDCOLORKEY lpDDColorKey = NULL;

	dwFlags &= ~DDCKEY_COLORSPACE;
	switch (dwFlags)
	{
		case DDCKEY_DESTBLT:
		{
			if ((m_ddSurfaceDesc2.dwFlags & DDSD_CKDESTBLT) == DDSD_CKDESTBLT)
				lpDDColorKey = &m_ddSurfaceDesc2.ddckCKDestBlt;
			break;
		}
		case DDCKEY_DESTOVERLAY:
		{
			if ((m_ddSurfaceDesc2.dwFlags & DDSD_CKDESTOVERLAY) == DDSD_CKDESTOVERLAY)
				lpDDColorKey = &m_ddSurfaceDesc2.ddckCKDestOverlay;
			break;
		}
		case DDCKEY_SRCBLT:
		{
			if ((m_ddSurfaceDesc2.dwFlags & DDSD_CKSRCBLT) == DDSD_CKSRCBLT)
				lpDDColorKey = &m_ddSurfaceDesc2.ddckCKSrcBlt;
			break;
		}
		case DDCKEY_SRCOVERLAY:
		{
			if ((m_ddSurfaceDesc2.dwFlags & DDSD_CKSRCOVERLAY) == DDSD_CKSRCOVERLAY)
				lpDDColorKey = &m_ddSurfaceDesc2.ddckCKSrcOverlay;
			break;
		}
		default:
		{
			DDrawErrorLog("Unable to retrieve color key!");
			break;
		}
	}

	return lpDDColorKey;
}

BOOL CDirectDrawSurface7::setColorKey(DWORD dwFlags, LPDDCOLORKEY lpDDColorKey)
{
	if ((dwFlags & DDCKEY_COLORSPACE) == DDCKEY_COLORSPACE)
		DDrawErrorLog("TODO: Using color space!");
	
	#define ProcessColorKey(NAME, Name) \
		if ((dwFlags & DDCKEY_##NAME) == DDCKEY_##NAME) \
		{ \
			if (lpDDColorKey != NULL) \
			{ \
				m_ddSurfaceDesc2.ddckCK##Name = *lpDDColorKey; \
				m_ddSurfaceDesc2.dwFlags |= DDSD_CK##NAME; \
			} \
			else \
			{ \
				Utils::eraseMemory(&m_ddSurfaceDesc2.ddckCK##Name, sizeof(m_ddSurfaceDesc2.ddckCK##Name)); \
				m_ddSurfaceDesc2.dwFlags &= ~DDSD_CK##NAME; \
			} \
		}

	ProcessColorKey(DESTBLT, DestBlt);
	ProcessColorKey(DESTOVERLAY, DestOverlay);
	ProcessColorKey(SRCBLT, SrcBlt);
	ProcessColorKey(SRCOVERLAY, SrcOverlay);
	
	#undef ProcessColorKey

	return TRUE;
}

Bool CDirectDrawSurface7::saveToFile(const Char* fileName, ImageFormat imageFormat, const Char* fileNamePrefix, const Char* fileNameSuffix)
{
	const Char* fileExt;
	switch (imageFormat)
	{
		case ImageBMP:
		{
			fileExt = "bmp";
			break;
		}
		case ImageDDS:
		{
			fileExt = "dds";
			break;
		}
		default:
		{
			DDrawDebugLog("Unknown image format!");
			return False;
		}
	}

	if (fileNamePrefix == NULL)
		fileNamePrefix = ""; // empty string

	if (fileNameSuffix == NULL)
		fileNameSuffix = "";

	Char fileNameBuffer[MAX_PATH];
	if (fileName == NULL)
	{
		SYSTEMTIME stNow;
		Utils::getSystemTime(stNow);

		Char timeBuffer[64];
		sprintf_s(timeBuffer, sizeof(timeBuffer), "%.2d_%.2d_%.2d_%.4d", stNow.wHour, stNow.wMinute, stNow.wSecond, stNow.wMilliseconds);

		const Int32u pathLength = sprintf_s(fileNameBuffer, sizeof(fileNameBuffer), "%s%s/", DXEMU_PATH_DDRAW_SNAPSHOT, getInstanceName());
		::CreateDirectory(fileNameBuffer, NULL);
		
		sprintf_s((fileNameBuffer + pathLength), (sizeof(fileNameBuffer) - pathLength), "%s%s%s.%s", fileNamePrefix, timeBuffer, fileNameSuffix, fileExt);
		fileName = fileNameBuffer;
	}

	FILE* outputFile = fopen(fileName, "w");
	if (outputFile == NULL)
	{
		DDrawErrorLog("Unable to open output file!");
		return False;
	}

	const DWORD dwImageSize = getSizeInBytes();

	validateSystemMemory();

	switch (imageFormat)
	{
		case ImageBMP:
		{
			BITMAPFILEHEADER bmpFileHeader = {0};
			BITMAPINFOHEADER bmpInfoHeader = {0};

			bmpFileHeader.bfType = (('M' << 8) | 'B'); // 'BM'
			bmpFileHeader.bfSize = sizeof(bmpFileHeader) + sizeof(bmpInfoHeader) + dwImageSize;
			bmpFileHeader.bfOffBits = sizeof(bmpFileHeader) + sizeof(bmpInfoHeader);

			bmpInfoHeader.biSize = sizeof(bmpInfoHeader);
			bmpInfoHeader.biWidth = LONG(getWidth());
			bmpInfoHeader.biHeight = -LONG(getHeight());
			bmpInfoHeader.biPlanes = 1;
			bmpInfoHeader.biBitCount = WORD(getBpp());
			bmpInfoHeader.biCompression = BI_RGB;
			//bmpInfoHeader.biXPelsPerMeter = 0x0ec4;
			//bmpInfoHeader.biYPelsPerMeter = 0x0ec4;

			fwrite(&bmpFileHeader, sizeof(bmpFileHeader), 1, outputFile);
			fwrite(&bmpInfoHeader, sizeof(bmpInfoHeader), 1, outputFile);
			fwrite(m_ddSurfaceDesc2.lpSurface, dwImageSize, 1, outputFile);
			break;
		}
		case ImageDDS:
		{
			fwrite("DDS ", sizeof(DWORD), 1, outputFile);
			fwrite(&m_ddSurfaceDesc2, sizeof(m_ddSurfaceDesc2), 1, outputFile);
			fwrite(m_ddSurfaceDesc2.lpSurface, dwImageSize, 1, outputFile);
			break;
		}
	}

	fclose(outputFile);
	return True;
}

CDirectDrawSurface7::Framebuffer* CDirectDrawSurface7::getCurrentFramebuffer()
{
	assert(m_flippingChain != NULL);
	return &m_flippingChain->m_framebuffer;
}

const CDirectDrawSurface7::Framebuffer* CDirectDrawSurface7::getCurrentFramebuffer() const
{
	return &m_flippingChain->m_framebuffer;
}

Bool CDirectDrawSurface7::createFramebuffer()
{
	Framebuffer* framebuffer = getCurrentFramebuffer();

#if DDRAW_OPENGL
	if (framebuffer->glFramebufferId != 0)
		return True;

	m_directDraw->acquireRenderDevice();

	//*glEnable(GL_TEXTURE_2D); DDrawGLCheckError();

	// create renderbuffer
	glGenRenderbuffersEXT(1, &framebuffer->glRenderbufferId); DDrawGLCheckError();
	
	assert(framebuffer->glRenderbufferId != 0);
	glBindRenderbufferEXT(GL_RENDERBUFFER_EXT, framebuffer->glRenderbufferId); DDrawGLCheckError();

	GLenum depthFormat;
	switch (CDirectDraw7::RenderDevice::DepthSize)
	{
		case 16: depthFormat = GL_DEPTH_COMPONENT16; break;
		case 24: depthFormat = GL_DEPTH_COMPONENT24; break;
		case 32: depthFormat = GL_DEPTH_COMPONENT32; break;
		default: depthFormat = GL_DEPTH_COMPONENT; break;
	}

	glRenderbufferStorageEXT(GL_RENDERBUFFER_EXT, depthFormat, m_ddSurfaceDesc2.dwWidth, m_ddSurfaceDesc2.dwHeight); DDrawGLCheckError();
	glBindRenderbufferEXT(GL_RENDERBUFFER_EXT, 0); DDrawGLCheckError();

	// create framebuffer
	glGenFramebuffersEXT(1, &framebuffer->glFramebufferId); DDrawGLCheckError();
	assert(framebuffer->glFramebufferId != 0);
	glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, framebuffer->glFramebufferId); DDrawGLCheckError();

	// attach texture and renderbuffer
	glFramebufferTexture2DEXT(GL_FRAMEBUFFER_EXT, GL_COLOR_ATTACHMENT0_EXT, GL_TEXTURE_2D, framebuffer->glTextureId, 0); DDrawGLCheckError();
	glFramebufferRenderbufferEXT(GL_FRAMEBUFFER_EXT, GL_DEPTH_ATTACHMENT_EXT, GL_RENDERBUFFER_EXT, framebuffer->glRenderbufferId); DDrawGLCheckError();

	assert(glCheckFramebufferStatusEXT(GL_FRAMEBUFFER_EXT) == GL_FRAMEBUFFER_COMPLETE_EXT);

#if DDRAW_DEBUG
	GLint redBits = 0;
	glGetIntegerv(GL_RED_BITS, &redBits);
	// TODO: Check

	GLint greenBits = 0;
	glGetIntegerv(GL_GREEN_BITS, &greenBits);
	// TODO: Check

	GLint blueBits = 0;
	glGetIntegerv(GL_BLUE_BITS, &blueBits);
	// TODO: Check

	GLint depthBits = 0;
	glGetIntegerv( GL_DEPTH_BITS, &depthBits);
	if (depthBits != CDirectDraw7::RenderDevice::DepthSize)
		DDrawErrorLog("FBO: Invalid depth bits!");
#endif

	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, 0); DDrawGLCheckError();
	
	//*glDisable(GL_TEXTURE_2D); DDrawGLCheckError();

	m_directDraw->releaseRenderDevice();

	return True;
#elif DDRAW_DIRECT3D

	return True;
#endif // DDRAW_OPENGL
}

Bool CDirectDrawSurface7::validateFramebuffer()
{
#if DDRAW_OPENGL

	Framebuffer* framebuffer = getCurrentFramebuffer();
	return ((framebuffer->glFramebufferId == 0) ? createFramebuffer() : True);

#elif DDRAW_DIRECT3D

	return True;
#endif // DDRAW_OPENGL
}

Bool CDirectDrawSurface7::validateSystemMemory()
{
#if DDRAW_OPENGL

	/* TODO: http://tipsandtricks.runicsoft.com/Cpp/BitmapTutorial.html
	glPixelStorei ( GL_UNPACK_ALIGNMENT,   4 );
	glPixelStorei ( GL_UNPACK_ROW_LENGTH,  0 );
	glPixelStorei ( GL_UNPACK_SKIP_ROWS,   0 );
	glPixelStorei ( GL_UNPACK_SKIP_PIXELS, 0 );*/

	// We're writing into bitmap here...
	Framebuffer* framebuffer = getCurrentFramebuffer();

	if ((!framebuffer->bRefreshSystemMemory) || (m_ddSurfaceDesc2.lpSurface == NULL))
		return True;

	m_directDraw->acquireRenderDevice();

	//*glEnable(GL_TEXTURE_2D); DDrawGLCheckError();

#if DDRAW_GL_USE_PIXEL_BUFFER
	if (framebuffer->glFramebufferId == 0)
#endif // DDRAW_GL_USE_PIXEL_BUFFER
	{
		glBindTexture(GL_TEXTURE_2D, framebuffer->glTextureId); DDrawGLCheckError();
		glPixelStorei(GL_PACK_ALIGNMENT, DirectDraw::ScanlineAlignment);
		//glPixelStorei(GL_PACK_ROW_LENGTH, m_ddSurfaceDesc2.dwWidth);
		glGetTexImage(GL_TEXTURE_2D, 0, framebuffer->glTextureFormat, framebuffer->glTextureType, m_ddSurfaceDesc2.lpSurface); DDrawGLCheckError();
		
		glBindTexture(GL_TEXTURE_2D, 0); DDrawGLCheckError();
	}
#if DDRAW_GL_USE_PIXEL_BUFFER
	else
	{
		const Int32u width = getWidth();
		const Int32u height = getHeight();
		const Int32u bufferSize = getSizeInBytes();

		glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, framebuffer->glFramebufferId); DDrawGLCheckError();
		glReadBuffer(GL_COLOR_ATTACHMENT0_EXT);

		glPixelStorei(GL_PACK_ALIGNMENT, DirectDraw::ScanlineAlignment);

		glBindBufferARB(GL_PIXEL_PACK_BUFFER_ARB, framebuffer->glPixelbufferId); DDrawGLCheckError();
		glBufferDataARB(GL_PIXEL_PACK_BUFFER_ARB, bufferSize, NULL, GL_STREAM_READ); DDrawGLCheckError();

		glReadPixels(0, 0, width, height, framebuffer->glTextureFormat, framebuffer->glTextureType, NULL); DDrawGLCheckError();
		Void* buffer = glMapBufferARB(GL_PIXEL_PACK_BUFFER_ARB, GL_READ_ONLY); DDrawGLCheckError();

		assert(buffer != NULL);

		Utils::copyMemory(m_ddSurfaceDesc2.lpSurface, buffer, bufferSize);

		glUnmapBufferARB(GL_PIXEL_PACK_BUFFER_ARB); DDrawGLCheckError();
		glBindBufferARB(GL_PIXEL_PACK_BUFFER_ARB, 0); DDrawGLCheckError();

		glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, 0); DDrawGLCheckError();
		glReadBuffer(GL_BACK);
	}
#endif // DDRAW_GL_USE_PIXEL_BUFFER

	//*glDisable(GL_TEXTURE_2D); DDrawGLCheckError();

	m_directDraw->releaseRenderDevice();

	framebuffer->bRefreshSystemMemory = False;
	return True;
#elif DDRAW_DIRECT3D

	return True;
#endif // DDRAW_OPENGL
}

Bool CDirectDrawSurface7::validateVideoMemory()
{
	Framebuffer* framebuffer = getCurrentFramebuffer();

	if (!framebuffer->bRefreshVideoMemory)
		return True;

	updateSurfaceRegion(NULL, NULL);

	framebuffer->bRefreshVideoMemory = False;
	return True;
}

BOOL CDirectDrawSurface7::isSurfaceLocked() const
{
	return m_lockInfo.bIsLocked;
}

BOOL CDirectDrawSurface7::updateSurfaceRegion(const LPRECT lpRect, const LPVOID lpSurface)
{
#if DDRAW_OPENGL
	
	// We're writing into texture here...

	const DxEmu::ApplicationInfo& applicationInfo = DxEmu::ApplicationInfo::getInstance();
	const DxEmu::Config& config = applicationInfo.config;

	Framebuffer* framebuffer = getCurrentFramebuffer();

	Int32s x, y, width, height;

	if (lpRect != NULL)
	{
		assert(lpSurface != NULL);

		x = (lpRect->left);
		y = (lpRect->top);
		width = GetRectWidth(lpRect);
		height = GetRectHeight(lpRect);
	}
	else
	{
		x = 0;
		y = 0;
		width = m_ddSurfaceDesc2.dwWidth;
		height = m_ddSurfaceDesc2.dwHeight;
	}

	const LPVOID lpPixels = (lpSurface != NULL) ? lpSurface : m_ddSurfaceDesc2.lpSurface;
	if (lpSurface != NULL)
	{
		if (!framebuffer->bRefreshSystemMemory)
		{
			// Test if given pointer is from our m_ddSurfaceDesc2, and if not, we need to update surface bitmap too.
			// P.S. Yes, I can put it all on one line, but it's more readable this way :)

			const Int8u* currentPtr = reinterpret_cast<const Int8u*>(lpSurface);
			const Int8u* minPtr = reinterpret_cast<const Int8u*>(m_ddSurfaceDesc2.lpSurface);
			const Int8u* maxPtr = (minPtr + getSizeInBytes());
			framebuffer->bRefreshSystemMemory = ((currentPtr < minPtr) || (currentPtr >= maxPtr));
		}
	} //else framebuffer->bRefreshSystemMemory = False;

	DDrawDebugLog("Updating texture data [Texture: %d; X = %d; Y = %d; Width = %d; Height = %d; Pixels = 0x%p]",
		framebuffer->glTextureId, x, y, width, height, lpPixels);

	m_directDraw->acquireRenderDevice();

	// http://www.mathematik.uni-dortmund.de/~goeddeke/gpgpu/tutorial3.html#prep
	
	//*glEnable(GL_TEXTURE_2D); DDrawGLCheckError();
	assert(framebuffer->glTextureId != 0);
	glBindTexture(GL_TEXTURE_2D, framebuffer->glTextureId); DDrawGLCheckError();
	glPixelStorei(GL_UNPACK_ALIGNMENT, DirectDraw::ScanlineAlignment); DDrawGLCheckError();

#if !DDRAW_GL_USE_PIXEL_BUFFER
	glTexSubImage2D(GL_TEXTURE_2D, 0, x, y, width, height, framebuffer->glTextureFormat, framebuffer->glTextureType, lpPixels); DDrawGLCheckError();
#else
	const Int32u bufferSize =  height * (width * (getBpp() / 8));
	glBindBufferARB(GL_PIXEL_UNPACK_BUFFER_ARB, framebuffer->glPixelbufferId); DDrawGLCheckError();
	glBufferDataARB(GL_PIXEL_UNPACK_BUFFER_ARB, bufferSize, NULL, GL_STREAM_DRAW); DDrawGLCheckError();

	Void* buffer = glMapBufferARB(GL_PIXEL_UNPACK_BUFFER_ARB, GL_WRITE_ONLY); DDrawGLCheckError();
	assert(buffer != NULL); 

	Utils::copyMemory(buffer, lpPixels, bufferSize);
	glUnmapBufferARB(GL_PIXEL_UNPACK_BUFFER_ARB); DDrawGLCheckError();
	
	glTexSubImage2D(GL_TEXTURE_2D, 0, x, y, width, height, framebuffer->glTextureFormat, framebuffer->glTextureType, NULL); DDrawGLCheckError();
	
	glBindBufferARB(GL_PIXEL_UNPACK_BUFFER_ARB, 0); DDrawGLCheckError();
#endif

	glBindTexture(GL_TEXTURE_2D, 0); DDrawGLCheckError();
	//*glDisable(GL_TEXTURE_2D); DDrawGLCheckError();

	m_directDraw->releaseRenderDevice();

	AtomicInc(&m_dwUniquenessValue);

#if DDRAW_DEBUG
	if ((config.apiSpecific.directDraw.surfaceSnapshots & DxEmu::Config::ApiSpecific::DirectDrawSettings::SnapshotLock) != 0)
		saveToFile(NULL, DefaultImageFormat, NULL, "_update");
#endif // DDRAW_DEBUG

	return TRUE;

#elif DDRAW_DIRECT3D

	if (m_directDraw == NULL || m_ddSurfaceDesc2.lpSurface == NULL)
		return TRUE;

	// If a caller supplied its own pixel buffer, fold it back into the DIB first.
	if (lpSurface != NULL && lpSurface != m_ddSurfaceDesc2.lpSurface)
	{
		const size_t sizeInBytes = (size_t)m_ddSurfaceDesc2.dwHeight * (size_t)m_ddSurfaceDesc2.lPitch;
		Utils::copyMemory(m_ddSurfaceDesc2.lpSurface, lpSurface, sizeInBytes);
	}

	if (!createD3D9Resources())
		return FALSE;

	const int bpp = (int)getBpp();
	const Bool preserveAlpha = (bpp == 32) ? True : False;
	const Bool preserveIndex = (bpp == 8) ? True : False;

	if (!m_directDraw->acquireRenderDevice())
		return FALSE;

	const Bool succeeded = uploadD3D9TextureTo(m_framebuffer.lpTexture, NULL, preserveAlpha, preserveIndex);

	m_directDraw->releaseRenderDevice();
	if (succeeded)
	{
		m_framebuffer.bRefreshVideoMemory = False;
		AtomicInc(&m_dwUniquenessValue);
	}

	return succeeded ? TRUE : FALSE;
#endif // DDRAW_OPENGL
}

LPVOID CDirectDrawSurface7::lockSurfaceRegion(const LPRECT lpRect, DWORD dwFlags)
{
	if (m_ddSurfaceDesc2.lpSurface == NULL)
		return NULL;

#if DDRAW_OPENGL

	if (m_lockInfo.bIsLocked == TRUE)
	{
		DDrawDebugLog("Trying to lock already locked surface!");
		return NULL;
	}

	const DxEmu::ApplicationInfo& applicationInfo = DxEmu::ApplicationInfo::getInstance();
	const DxEmu::Config& config = applicationInfo.config;

	Framebuffer* framebuffer = getCurrentFramebuffer();

	m_lockInfo.bIsLocked = TRUE;
	m_lockInfo.dwFlags = dwFlags;
	m_lockInfo.lpRegion = lpRect;

	if (m_lockInfo.lpRegion == NULL)
	{
		m_lockInfo.rRegion.left = 0;
		m_lockInfo.rRegion.top = 0;
		m_lockInfo.rRegion.right = m_ddSurfaceDesc2.dwWidth;
		m_lockInfo.rRegion.bottom = m_ddSurfaceDesc2.dwHeight;
	} else m_lockInfo.rRegion = *m_lockInfo.lpRegion;

	m_lockInfo.dwSize = DirectDraw::getSurfaceRegionSize(lpRect, &m_ddSurfaceDesc2);

#if DDRAW_FAST_LOCK || !DDRAW_GL_USE_PIXEL_BUFFER
	if ((m_lockInfo.dwFlags & DDLOCK_WRITEONLY) != DDLOCK_WRITEONLY)
		validateSystemMemory();

	m_lockInfo.lpSurface = DirectDraw::getSurfaceRegionPointer(lpRect, &m_ddSurfaceDesc2);
#else

	if ((m_lockInfo.dwFlags & DDLOCK_WRITEONLY) == DDLOCK_WRITEONLY)
	{
		m_lockInfo.glPboTarget = GL_PIXEL_UNPACK_BUFFER_ARB;
		m_lockInfo.glPboUsage = GL_STREAM_DRAW_ARB;
		m_lockInfo.glPboAccess = GL_WRITE_ONLY_ARB;
	}
	else if ((m_lockInfo.dwFlags & DDLOCK_READONLY) == DDLOCK_READONLY)
	{
		m_lockInfo.glPboTarget = GL_PIXEL_PACK_BUFFER_ARB;
		m_lockInfo.glPboUsage = GL_STREAM_READ_ARB;
		m_lockInfo.glPboAccess = GL_READ_ONLY_ARB;
	}
	else
	{
		m_lockInfo.glPboTarget = GL_PIXEL_UNPACK_BUFFER_ARB;
		m_lockInfo.glPboUsage = GL_STREAM_DRAW_ARB;
		m_lockInfo.glPboAccess = GL_READ_WRITE_ARB;
	}

	m_directDraw->acquireRenderDevice();

	assert(framebuffer->glTextureId != 0);
	glBindTexture(GL_TEXTURE_2D, framebuffer->glTextureId); DDrawGLCheckError();

	const GLenum alignmentType = (m_lockInfo.glPboTarget == GL_PIXEL_UNPACK_BUFFER_ARB) ? GL_UNPACK_ALIGNMENT : GL_PACK_ALIGNMENT;
	glPixelStorei(alignmentType, DirectDraw::ScanlineAlignment); DDrawGLCheckError();

	assert(framebuffer->glPixelbufferId != 0);
	glBindBufferARB(m_lockInfo.glPboTarget, framebuffer->glPixelbufferId); DDrawGLCheckError();
	glBufferDataARB(m_lockInfo.glPboTarget, m_lockInfo.dwSize, NULL, m_lockInfo.glPboUsage); DDrawGLCheckError();

	if (m_lockInfo.glPboTarget == GL_PIXEL_PACK_BUFFER_ARB)
	{
		const RECT& rDestRect = m_lockInfo.rRegion;
		const Int32s x = rDestRect.left;
		const Int32s y = rDestRect.top;
		const Int32s width = GetRectWidth(&rDestRect);
		const Int32s height = GetRectHeight(&rDestRect);

		glReadPixels(x, y, width, height, framebuffer->glTextureFormat, framebuffer->glTextureType, NULL); DDrawGLCheckError();
	}

	m_lockInfo.lpSurface = glMapBufferARB(m_lockInfo.glPboTarget, m_lockInfo.glPboAccess); DDrawGLCheckError();
	
	//Utils::eraseMemory(m_lockInfo.lpSurface, m_lockInfo.dwSize);

	glBindBufferARB(m_lockInfo.glPboTarget, 0); DDrawGLCheckError();
	glBindTexture(GL_TEXTURE_2D, 0); DDrawGLCheckError();

	m_directDraw->releaseRenderDevice();

#endif // DDRAW_GL_USE_PIXEL_BUFFER

	assert(m_lockInfo.lpSurface != NULL);
	return m_lockInfo.lpSurface;

#elif DDRAW_DIRECT3D

	if (m_lockInfo.bIsLocked == TRUE)
	{
		DDrawDebugLog("Trying to lock already locked surface!");
		return NULL;
	}

	m_lockInfo.bIsLocked = TRUE;
	m_lockInfo.dwFlags = dwFlags;
	m_lockInfo.lpRegion = lpRect;

	if (m_lockInfo.lpRegion == NULL)
	{
		m_lockInfo.rRegion.left = 0;
		m_lockInfo.rRegion.top = 0;
		m_lockInfo.rRegion.right = m_ddSurfaceDesc2.dwWidth;
		m_lockInfo.rRegion.bottom = m_ddSurfaceDesc2.dwHeight;
	} else m_lockInfo.rRegion = *m_lockInfo.lpRegion;

	m_lockInfo.dwSize = DirectDraw::getSurfaceRegionSize(lpRect, &m_ddSurfaceDesc2);
	m_lockInfo.lpSurface = DirectDraw::getSurfaceRegionPointer(lpRect, &m_ddSurfaceDesc2);

	if ((dwFlags & DDLOCK_READONLY) != DDLOCK_READONLY)
		m_framebuffer.bRefreshVideoMemory = True;

	return m_lockInfo.lpSurface;

#endif // DDRAW_OPENGL
}


BOOL CDirectDrawSurface7::unlockSurfaceRegion(const LPRECT lpRect)
{
#if DDRAW_OPENGL

	if (m_lockInfo.bIsLocked == FALSE)
	{
		DDrawDebugLog("Trying to unlock non-locked surface!");
		return FALSE;
	}

	const DxEmu::ApplicationInfo& applicationInfo = DxEmu::ApplicationInfo::getInstance();
	const DxEmu::Config& config = applicationInfo.config;

	Framebuffer* framebuffer = getCurrentFramebuffer();

#if DDRAW_DEBUG
	if ((config.apiSpecific.directDraw.surfaceSnapshots & DxEmu::Config::ApiSpecific::DirectDrawSettings::SnapshotBefore) != 0)
		saveToFile(NULL, DefaultImageFormat, NULL, "_unlock");
#endif // DDRAW_DEBUG

#if DDRAW_FAST_LOCK || !DDRAW_GL_USE_PIXEL_BUFFER

	if ((m_lockInfo.dwFlags & DDLOCK_READONLY) == DDLOCK_READONLY)
	{
		Utils::eraseMemory(&m_lockInfo, sizeof(m_lockInfo));
		return TRUE;
	}

#endif // DDRAW_GL_USE_PIXEL_BUFFER

#if DDRAW_FAST_LOCK

	framebuffer->bRefreshVideoMemory = True;

#else

	m_directDraw->acquireRenderDevice();

	assert(framebuffer->glTextureId != 0);
	glBindTexture(GL_TEXTURE_2D, framebuffer->glTextureId); DDrawGLCheckError();

#if !DDRAW_GL_USE_PIXEL_BUFFER

	const RECT& rDestRect = m_lockInfo.rRegion;
	const Int32s x = rDestRect.left;
	const Int32s y = rDestRect.top;
	const Int32s width = GetRectWidth(&rDestRect);
	const Int32s height = GetRectHeight(&rDestRect);

	glPixelStorei(GL_UNPACK_ALIGNMENT, DirectDraw::ScanlineAlignment); DDrawGLCheckError();
	glTexSubImage2D(GL_TEXTURE_2D, 0, x, y, width, height, framebuffer->glTextureFormat, framebuffer->glTextureType, m_lockInfo.lpSurface); DDrawGLCheckError();

#else

	const GLenum alignmentType = (m_lockInfo.glPboTarget == GL_PIXEL_UNPACK_BUFFER_ARB) ? GL_UNPACK_ALIGNMENT : GL_PACK_ALIGNMENT;
	glPixelStorei(alignmentType, DirectDraw::ScanlineAlignment); DDrawGLCheckError();

	assert(framebuffer->glPixelbufferId != 0);
	glBindBufferARB(m_lockInfo.glPboTarget, framebuffer->glPixelbufferId); DDrawGLCheckError();
	glUnmapBufferARB(m_lockInfo.glPboTarget); DDrawGLCheckError();
	
	if (m_lockInfo.glPboTarget == GL_PIXEL_UNPACK_BUFFER_ARB)
	{
		const RECT& rDestRect = m_lockInfo.rRegion;
		const Int32s x = rDestRect.left;
		const Int32s y = rDestRect.top;
		const Int32s width = GetRectWidth(&rDestRect);
		const Int32s height = GetRectHeight(&rDestRect);

		glTexSubImage2D(GL_TEXTURE_2D, 0, x, y, width, height, framebuffer->glTextureFormat, framebuffer->glTextureType, NULL); DDrawGLCheckError();
	}

	glBindBufferARB(m_lockInfo.glPboTarget, 0); DDrawGLCheckError();
	
	framebuffer->bRefreshSystemMemory = True;

#endif // DDRAW_GL_USE_PIXEL_BUFFER
	
	glBindTexture(GL_TEXTURE_2D, 0); DDrawGLCheckError();
	m_directDraw->releaseRenderDevice();

#endif // DDRAW_FAST_LOCK

	if ((m_lockInfo.dwFlags & DDLOCK_READONLY) != DDLOCK_READONLY)
		AtomicInc(&m_dwUniquenessValue);

	Utils::eraseMemory(&m_lockInfo, sizeof(m_lockInfo));

	//if ((isPrimarySurface()) && (!hasCaps(DDSCAPS_FLIP)))
	//	m_directDraw->renderFrame();

	//if (framebuffer->bRefreshSystemMemory)
	//	validateSystemMemory();
	
	return TRUE;

#elif DDRAW_DIRECT3D

	Utils::eraseMemory(&m_lockInfo, sizeof(m_lockInfo));
	return TRUE;

#endif // DDRAW_OPENGL
}

#define DDBLT_FRONTBUFFER 0x80000000

#if DDRAW_DIRECT3D && !DDRAW_OPENGL

namespace
{
	inline DWORD readPixel(const BYTE* p, int bpp)
	{
		switch (bpp)
		{
			case 8: return *p;
			case 16: return *(const WORD*)p;
			case 24: return p[0] | (p[1] << 8) | (p[2] << 16);
			default: return *(const DWORD*)p;
		}
	}

	inline void writePixel(BYTE* p, int bpp, DWORD value)
	{
		switch (bpp)
		{
			case 8: *p = (BYTE)value; break;
			case 16: *(WORD*)p = (WORD)value; break;
			case 24: p[0] = (BYTE)value; p[1] = (BYTE)(value >> 8); p[2] = (BYTE)(value >> 16); break;
			default: *(DWORD*)p = value; break;
		}
	}

	Bool clipRectsIntersectRect(const RECT* rects, DWORD count, const RECT& r)
	{
		for (DWORD i = 0; i < count; i++)
		{
			RECT clipped;
			if (::IntersectRect(&clipped, &rects[i], &r))
				return True;
		}
		return False;
	}


	// Expands a pixel to 0x00RRGGBB. 16-bit surfaces are R5G6B5.
	inline DWORD pixelToRgb(DWORD value, int bpp, const PALETTEENTRY* palette)
	{
		if (bpp == 8)
		{
			const PALETTEENTRY& pe = palette[value & 0xFF];
			return (DWORD(pe.peRed) << 16) | (DWORD(pe.peGreen) << 8) | pe.peBlue;
		}
		if (bpp == 16)
		{
			const DWORD r5 = (value >> 11) & 0x1F;
			const DWORD g6 = (value >> 5) & 0x3F;
			const DWORD b5 = value & 0x1F;
			const DWORD r = (r5 << 3) | (r5 >> 2);
			const DWORD g = (g6 << 2) | (g6 >> 4);
			const DWORD b = (b5 << 3) | (b5 >> 2);
			return (r << 16) | (g << 8) | b;
		}
		return value & 0x00FFFFFF;
	}

	// Converts 0x00RRGGBB to the destination pixel format.
	inline DWORD rgbToPixel(DWORD rgb, int bpp, const PALETTEENTRY* palette)
	{
		if (bpp == 16)
		{
			const DWORD r = ((rgb >> 16) & 0xFF) >> 3;
			const DWORD g = ((rgb >> 8) & 0xFF) >> 2;
			const DWORD b = (rgb & 0xFF) >> 3;
			return (r << 11) | (g << 5) | b;
		}
		if (bpp == 8)
		{
			const BYTE r = (BYTE)(rgb >> 16), g = (BYTE)(rgb >> 8), b = (BYTE)rgb;
			for (int i = 0; i < 256; i++)
			{
				if (palette[i].peRed == r && palette[i].peGreen == g && palette[i].peBlue == b)
					return BYTE(i);
			}
			return 0;
		}
		return rgb;
	}

	inline IDirect3DDevice9* getD3D9Device(CDirectDraw7* directDraw)
	{
		if (directDraw == NULL)
			return NULL;
		return directDraw->getRenderDevice(CDirectDraw7::RenderDevice::PrimaryDeviceIndex).lpD3DDevice;
	}

	template <typename T>
	inline void releaseD3D9Resource(T*& resource)
	{
		if (resource != NULL)
		{
			resource->Release();
			resource = NULL;
		}
	}

	inline Bool setD3D9RenderTarget(IDirect3DDevice9* device, IDirect3DSurface9* renderTarget, DWORD width, DWORD height)
	{
		const D3DVIEWPORT9 viewport = {0, 0, width, height, 0.0f, 1.0f};
		return (SUCCEEDED(device->SetRenderTarget(0, renderTarget)) && SUCCEEDED(device->SetViewport(&viewport))) ? True : False;
	}

	struct D3D9RenderDeviceLock
	{
		CDirectDraw7* directDraw;
		Bool acquired;

		explicit D3D9RenderDeviceLock(CDirectDraw7* dd)
			: directDraw(dd), acquired((dd != NULL) && dd->acquireRenderDevice(CDirectDraw7::RenderDevice::PrimaryDeviceIndex)) {}

		~D3D9RenderDeviceLock()
		{
			if (acquired)
				directDraw->releaseRenderDevice();
		}
	};

	struct D3D9QuadVertex
	{
		FLOAT x, y, z, rhw;
		FLOAT u, v;
	};

	static const DWORD D3D9QuadFvf = D3DFVF_XYZRHW | D3DFVF_TEX1;

	struct D3D9ColorVertex
	{
		FLOAT x, y, z, rhw;
		D3DCOLOR color;
	};

	static const DWORD D3D9ColorFvf = D3DFVF_XYZRHW | D3DFVF_DIFFUSE;

	inline void fillPaletteArray(const CDirectDrawPalette* palette, PALETTEENTRY* entries)
	{
		Utils::eraseMemory(entries, 256 * sizeof(PALETTEENTRY));
		if (palette == NULL)
			return;
		const LPPALETTEENTRY source = palette->getEntriesPointer();
		if (source == NULL)
			return;
		DWORD count = palette->getEntryCount();
		if (count > 256)
			count = 256;
		if (count > 0)
			memcpy(entries, source, count * sizeof(PALETTEENTRY));
	}

	inline void setD3D9BlendStates(IDirect3DDevice9* device, Bool bSrcKey)
	{
		device->SetRenderState(D3DRS_ZENABLE, FALSE);
		device->SetRenderState(D3DRS_ZWRITEENABLE, FALSE);
		device->SetRenderState(D3DRS_LIGHTING, FALSE);
		device->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
		device->SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
		device->SetRenderState(D3DRS_STENCILENABLE, FALSE);
		device->SetRenderState(D3DRS_ALPHATESTENABLE, bSrcKey ? TRUE : FALSE);
		device->SetRenderState(D3DRS_ALPHAFUNC, D3DCMP_NOTEQUAL);
		device->SetRenderState(D3DRS_ALPHAREF, 0);
		device->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
		device->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
		device->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
		device->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
		device->SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
		device->SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_POINT);
		device->SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_POINT);
		device->SetSamplerState(0, D3DSAMP_MIPFILTER, D3DTEXF_NONE);
		device->SetSamplerState(0, D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP);
		device->SetSamplerState(0, D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP);
		device->SetFVF(D3D9QuadFvf);
	}
}

Bool CDirectDrawSurface7::createD3D9Resources()
{
	Framebuffer* const framebuffer = &m_framebuffer;
	if (framebuffer->lpTexture != NULL && framebuffer->lpRenderTarget != NULL &&
		framebuffer->lpUploadTexture != NULL && framebuffer->lpStagingSurface != NULL)
		return True;
	if (m_directDraw == NULL)
		return False;
	destroyD3D9Resources();

	IDirect3DDevice9* const device = getD3D9Device(m_directDraw);
	if (device == NULL)
		return False;

	const UINT width = UINT(m_ddSurfaceDesc2.dwWidth);
	const UINT height = UINT(m_ddSurfaceDesc2.dwHeight);
	if (width == 0 || height == 0)
		return False;

	HRESULT hResult = device->CreateTexture(width, height, 1, D3DUSAGE_RENDERTARGET, D3DFMT_A8R8G8B8, D3DPOOL_DEFAULT, &framebuffer->lpTexture, NULL);
	if (SUCCEEDED(hResult) && framebuffer->lpTexture != NULL)
		hResult = framebuffer->lpTexture->GetSurfaceLevel(0, &framebuffer->lpRenderTarget);
	if (SUCCEEDED(hResult) && framebuffer->lpRenderTarget != NULL)
		hResult = device->CreateTexture(width, height, 1, 0, D3DFMT_A8R8G8B8, D3DPOOL_SYSTEMMEM, &framebuffer->lpUploadTexture, NULL);
	if (SUCCEEDED(hResult) && framebuffer->lpUploadTexture != NULL)
		hResult = device->CreateOffscreenPlainSurface(width, height, D3DFMT_A8R8G8B8, D3DPOOL_SYSTEMMEM, &framebuffer->lpStagingSurface, NULL);
	if (FAILED(hResult) || framebuffer->lpTexture == NULL || framebuffer->lpRenderTarget == NULL ||
		framebuffer->lpUploadTexture == NULL || framebuffer->lpStagingSurface == NULL)
	{
		destroyD3D9Resources();
		return False;
	}
	return True;
}

void CDirectDrawSurface7::destroyD3D9Resources()
{
	Framebuffer* const framebuffer = &m_framebuffer;
	releaseD3D9Resource(framebuffer->lpStagingSurface);
	releaseD3D9Resource(framebuffer->lpUploadTexture);
	releaseD3D9Resource(framebuffer->lpRenderTarget);
	releaseD3D9Resource(framebuffer->lpTexture);
}

Bool CDirectDrawSurface7::uploadD3D9TextureTo(IDirect3DTexture9* targetTexture, const LPDDCOLORKEY lpSrcColorKey, Bool bPreserveAlpha, Bool bPreserveIndex)
{
	Framebuffer* const framebuffer = &m_framebuffer;
	if (targetTexture == NULL || framebuffer->lpUploadTexture == NULL || m_ddSurfaceDesc2.lpSurface == NULL || m_directDraw == NULL)
		return False;

	IDirect3DDevice9* const device = getD3D9Device(m_directDraw);
	if (device == NULL)
		return False;

	const int bpp = int(getBpp());
	if (bpp != 8 && bpp != 16 && bpp != 24 && bpp != 32)
		return False;
	const int bytesPerPixel = bpp / 8;
	const Bool preserveAlpha = (bPreserveAlpha && bpp == 32) ? True : False;
	const Bool preserveIndex = (bPreserveIndex && bpp == 8) ? True : False;
	const BYTE* const srcBase = reinterpret_cast<const BYTE*>(m_ddSurfaceDesc2.lpSurface);
	const LONG srcPitch = m_ddSurfaceDesc2.lPitch;
	const DWORD width = m_ddSurfaceDesc2.dwWidth;
	const DWORD height = m_ddSurfaceDesc2.dwHeight;

	PALETTEENTRY palette[256];
	fillPaletteArray(isPalettized() ? m_palette : NULL, palette);

	D3DLOCKED_RECT lockedRect;
	if (FAILED(framebuffer->lpUploadTexture->LockRect(0, &lockedRect, NULL, 0)))
		return False;

	const DWORD keyLow = (lpSrcColorKey != NULL) ? lpSrcColorKey->dwColorSpaceLowValue : 0;
	const DWORD keyHigh = (lpSrcColorKey != NULL) ? lpSrcColorKey->dwColorSpaceHighValue : 0;
	for (DWORD y = 0; y < height; y++)
	{
		const BYTE* const srcRow = srcBase + y * srcPitch;
		DWORD* const dstRow = reinterpret_cast<DWORD*>(reinterpret_cast<BYTE*>(lockedRect.pBits) + y * lockedRect.Pitch);
		for (DWORD x = 0; x < width; x++)
		{
			const DWORD value = readPixel(srcRow + x * bytesPerPixel, bpp);
			const Bool isKey = (lpSrcColorKey != NULL) && (value >= keyLow) && (value <= keyHigh);
			if (isKey)
				dstRow[x] = 0u;
			else if (preserveIndex)
				dstRow[x] = 0xFF000000u | ((value & 0xFFu) << 16);
			else
			{
				const DWORD alpha = preserveAlpha ? (value & 0xFF000000u) : 0xFF000000u;
				DWORD rgb;
				if (bpp == 16)
				{
					// Format-aware conversion for 16-bit surfaces.
					if (m_ddSurfaceDesc2.ddpfPixelFormat.dwGBitMask == 0x07E0u)
					{
						const DWORD r5 = (value >> 11) & 0x1F;
						const DWORD g6 = (value >> 5) & 0x3F;
						const DWORD b5 = value & 0x1F;
						const DWORD r = (r5 << 3) | (r5 >> 2);
						const DWORD g = (g6 << 2) | (g6 >> 4);
						const DWORD b = (b5 << 3) | (b5 >> 2);
						rgb = (r << 16) | (g << 8) | b;
					}
					else
					{
						const DWORD r5 = (value >> 10) & 0x1F;
						const DWORD g5 = (value >> 5) & 0x1F;
						const DWORD b5 = value & 0x1F;
						const DWORD r = (r5 << 3) | (r5 >> 2);
						const DWORD g = (g5 << 3) | (g5 >> 2);
						const DWORD b = (b5 << 3) | (b5 >> 2);
						rgb = (r << 16) | (g << 8) | b;
					}
				}
				else
				{
					rgb = pixelToRgb(value, bpp, palette);
				}
				dstRow[x] = alpha | rgb;
			}
		}
	}
	framebuffer->lpUploadTexture->UnlockRect(0);

	return SUCCEEDED(device->UpdateTexture(framebuffer->lpUploadTexture, targetTexture));
}

Bool CDirectDrawSurface7::downloadD3D9Texture(Bool bPreserveAlpha, Bool bPreserveIndex)
{
	Framebuffer* const framebuffer = &m_framebuffer;
	if (m_directDraw == NULL || m_ddSurfaceDesc2.lpSurface == NULL || !createD3D9Resources())
		return False;

	IDirect3DDevice9* const device = getD3D9Device(m_directDraw);
	if (device == NULL)
		return False;
	const int bpp = int(getBpp());
	if (bpp != 8 && bpp != 16 && bpp != 24 && bpp != 32)
		return False;

	if (FAILED(device->GetRenderTargetData(framebuffer->lpRenderTarget, framebuffer->lpStagingSurface)))
		return False;

	D3DLOCKED_RECT lockedRect;
	if (FAILED(framebuffer->lpStagingSurface->LockRect(&lockedRect, NULL, D3DLOCK_READONLY)))
		return False;

	const int bytesPerPixel = bpp / 8;
	const Bool preserveAlpha = (bPreserveAlpha && bpp == 32) ? True : False;
	const Bool preserveIndex = (bPreserveIndex && bpp == 8) ? True : False;
	BYTE* const dstBase = reinterpret_cast<BYTE*>(m_ddSurfaceDesc2.lpSurface);
	const LONG dstPitch = m_ddSurfaceDesc2.lPitch;
	const DWORD width = m_ddSurfaceDesc2.dwWidth;
	const DWORD height = m_ddSurfaceDesc2.dwHeight;

	PALETTEENTRY palette[256];
	fillPaletteArray(isPalettized() ? m_palette : NULL, palette);

	for (DWORD y = 0; y < height; y++)
	{
		const BYTE* const srcRow = reinterpret_cast<const BYTE*>(lockedRect.pBits) + y * lockedRect.Pitch;
		BYTE* const dstRow = dstBase + y * dstPitch;
		for (DWORD x = 0; x < width; x++)
		{
			const DWORD srcValue = *reinterpret_cast<const DWORD*>(srcRow + x * 4);
			if (preserveIndex)
				writePixel(dstRow + x * bytesPerPixel, bpp, (srcValue >> 16) & 0xFFu);
			else if (preserveAlpha)
				writePixel(dstRow + x * bytesPerPixel, bpp, srcValue);
			else if (bpp == 16)
			{
				const DWORD rgb = srcValue & 0x00FFFFFFu;
				DWORD pixel;
				if (m_ddSurfaceDesc2.ddpfPixelFormat.dwGBitMask == 0x07E0u)
				{
					const DWORD r = ((rgb >> 16) & 0xFF) >> 3;
					const DWORD g = ((rgb >> 8) & 0xFF) >> 2;
					const DWORD b = (rgb & 0xFF) >> 3;
					pixel = (r << 11) | (g << 5) | b;
				}
				else
				{
					const DWORD r = ((rgb >> 16) & 0xFF) >> 3;
					const DWORD g = ((rgb >> 8) & 0xFF) >> 3;
					const DWORD b = (rgb & 0xFF) >> 3;
					pixel = (r << 10) | (g << 5) | b;
				}
				writePixel(dstRow + x * bytesPerPixel, bpp, pixel);
			}
			else writePixel(dstRow + x * bytesPerPixel, bpp, rgbToPixel(srcValue & 0x00FFFFFFu, bpp, palette));
		}
	}
	framebuffer->lpStagingSurface->UnlockRect();
	return True;
}

Bool CDirectDrawSurface7::drawD3D9Blit(CDirectDrawSurface7* sourceSurface, IDirect3DTexture9* sourceTexture, const RECT& rSrcRect, const RECT& rDestRect, const RECT* lpClipRects, DWORD dwClipRectCount, Bool bSrcKey)
{
	Framebuffer* const framebuffer = &m_framebuffer;
	if (framebuffer->lpRenderTarget == NULL || sourceSurface == NULL || sourceTexture == NULL || m_directDraw == NULL)
		return False;

	IDirect3DDevice9* const device = getD3D9Device(m_directDraw);
	if (device == NULL)
		return False;

	const LONG dstW = LONG(m_ddSurfaceDesc2.dwWidth);
	const LONG dstH = LONG(m_ddSurfaceDesc2.dwHeight);
	const LONG srcW = LONG(sourceSurface->m_ddSurfaceDesc2.dwWidth);
	const LONG srcH = LONG(sourceSurface->m_ddSurfaceDesc2.dwHeight);
	if (srcW <= 0 || srcH <= 0 || dstW <= 0 || dstH <= 0)
		return False;

	RECT sourceValid = {rDestRect.left - rSrcRect.left, rDestRect.top - rSrcRect.top,
		rDestRect.left - rSrcRect.left + srcW, rDestRect.top - rSrcRect.top + srcH};
	const RECT bounds = {0, 0, dstW, dstH};
	if (!::IntersectRect(&sourceValid, &sourceValid, &bounds))
		return True;

	if (!setD3D9RenderTarget(device, framebuffer->lpRenderTarget, DWORD(dstW), DWORD(dstH)))
		return False;

	setD3D9BlendStates(device, bSrcKey);
	device->SetRenderState(D3DRS_SCISSORTESTENABLE, TRUE);
	device->SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_POINT);
	device->SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_POINT);
	device->SetSamplerState(0, D3DSAMP_MIPFILTER, D3DTEXF_NONE);
	device->SetTexture(0, sourceTexture);

	const FLOAT left = FLOAT(rDestRect.left) - 0.5f, top = FLOAT(rDestRect.top) - 0.5f, right = FLOAT(rDestRect.right) - 0.5f, bottom = FLOAT(rDestRect.bottom) - 0.5f;
	const FLOAT u0 = FLOAT(rSrcRect.left) / FLOAT(srcW);
	const FLOAT v0 = FLOAT(rSrcRect.top) / FLOAT(srcH);
	const FLOAT u1 = (FLOAT(rSrcRect.left) + (right - left)) / FLOAT(srcW);
	const FLOAT v1 = (FLOAT(rSrcRect.top) + (bottom - top)) / FLOAT(srcH);
	const D3D9QuadVertex quad[4] =
	{
		{left, top, 0.0f, 1.0f, u0, v0},
		{right, top, 0.0f, 1.0f, u1, v0},
		{right, bottom, 0.0f, 1.0f, u1, v1},
		{left, bottom, 0.0f, 1.0f, u0, v1}
	};

	if (FAILED(device->BeginScene()))
	{
		device->SetTexture(0, NULL);
		return False;
	}
	for (DWORD i = 0; i < dwClipRectCount; i++)
	{
		RECT cr;
		if (!::IntersectRect(&cr, &lpClipRects[i], &rDestRect) || !::IntersectRect(&cr, &cr, &sourceValid))
			continue;
		if (FAILED(device->SetScissorRect(&cr)))
			continue;
		device->DrawPrimitiveUP(D3DPT_TRIANGLEFAN, 2, quad, sizeof(D3D9QuadVertex));
	}
	device->EndScene();
	device->SetTexture(0, NULL);
	return True;
}

Bool CDirectDrawSurface7::drawD3D9ColorFill(const RECT& rDestRect, DWORD color, const RECT* lpClipRects, DWORD dwClipRectCount)
{
	Framebuffer* const framebuffer = &m_framebuffer;
	if (m_directDraw == NULL || framebuffer->lpRenderTarget == NULL)
		return False;

	IDirect3DDevice9* const device = getD3D9Device(m_directDraw);
	if (device == NULL)
		return False;

	const LONG dstW = LONG(m_ddSurfaceDesc2.dwWidth);
	const LONG dstH = LONG(m_ddSurfaceDesc2.dwHeight);
	if (dstW <= 0 || dstH <= 0)
		return False;

	const RECT bounds = {0, 0, dstW, dstH};
	RECT r;
	if (!::IntersectRect(&r, &rDestRect, &bounds) || r.left >= r.right || r.top >= r.bottom)
		return True;

	if (!setD3D9RenderTarget(device, framebuffer->lpRenderTarget, DWORD(dstW), DWORD(dstH)))
		return False;

	setD3D9BlendStates(device, False);
	device->SetRenderState(D3DRS_SCISSORTESTENABLE, FALSE);
	device->SetTexture(0, NULL);
	device->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
	device->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_DIFFUSE);
	device->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
	device->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_DIFFUSE);
	device->SetFVF(D3D9ColorFvf);

	Bool result = False;
	if (SUCCEEDED(device->BeginScene()))
	{
		result = True;
		for (DWORD i = 0; i < dwClipRectCount; i++)
		{
			RECT cr;
			if (!::IntersectRect(&cr, &lpClipRects[i], &r) || cr.left >= cr.right || cr.top >= cr.bottom)
				continue;
			const FLOAT left = FLOAT(cr.left) - 0.5f, top = FLOAT(cr.top) - 0.5f, right = FLOAT(cr.right) - 0.5f, bottom = FLOAT(cr.bottom) - 0.5f;
			const D3D9ColorVertex quad[4] =
			{
				{left, top, 0.0f, 1.0f, color},
				{right, top, 0.0f, 1.0f, color},
				{right, bottom, 0.0f, 1.0f, color},
				{left, bottom, 0.0f, 1.0f, color}
			};
			device->DrawPrimitiveUP(D3DPT_TRIANGLEFAN, 2, quad, sizeof(D3D9ColorVertex));
		}
		device->EndScene();
	}
	return result;
}

Bool CDirectDrawSurface7::presentD3D9()
{
	Framebuffer* const framebuffer = &m_framebuffer;
	if (m_directDraw == NULL || !createD3D9Resources())
		return False;
	if (!uploadD3D9TextureTo(framebuffer->lpTexture, NULL, False, False))
		return False;

	IDirect3DDevice9* const device = getD3D9Device(m_directDraw);
	if (device == NULL)
		return False;

	IDirect3DSurface9* backBuffer = NULL;
	if (FAILED(device->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &backBuffer)) || backBuffer == NULL)
		return False;
	D3DSURFACE_DESC desc;
	if (FAILED(backBuffer->GetDesc(&desc)) || desc.Width == 0 || desc.Height == 0)
	{
		backBuffer->Release();
		return False;
	}

	Bool result = False;
	if (setD3D9RenderTarget(device, backBuffer, desc.Width, desc.Height))
	{
		setD3D9BlendStates(device, False);
		device->SetRenderState(D3DRS_SCISSORTESTENABLE, FALSE);
		device->SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_POINT);
		device->SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_POINT);
		device->SetSamplerState(0, D3DSAMP_MIPFILTER, D3DTEXF_NONE);
		device->SetTexture(0, framebuffer->lpTexture);
		const FLOAT w = FLOAT(desc.Width), h = FLOAT(desc.Height);
		const D3D9QuadVertex quad[4] =
		{
			{-0.5f, -0.5f, 0.0f, 1.0f, 0.0f, 0.0f},
			{w - 0.5f, -0.5f, 0.0f, 1.0f, 1.0f, 0.0f},
			{w - 0.5f, h - 0.5f, 0.0f, 1.0f, 1.0f, 1.0f},
			{-0.5f, h - 0.5f, 0.0f, 1.0f, 0.0f, 1.0f}
		};
		if (SUCCEEDED(device->BeginScene()))
		{
			device->DrawPrimitiveUP(D3DPT_TRIANGLEFAN, 2, quad, sizeof(D3D9QuadVertex));
			device->EndScene();
			result = True;
		}
		device->SetTexture(0, NULL);
	}
	backBuffer->Release();
	return result;
}

#endif

HRESULT CDirectDrawSurface7::renderSurface(LPRECT lpDestRect, LPDIRECTDRAWSURFACE7 lpDDSrcSurface, LPRECT lpSrcRect, DWORD dwFlags, LPDDBLTFX lpDDBltFx)
{
#if DDRAW_OPENGL
	DDrawDebugLog("Rendering texture...");

	m_lockInfo.bIsLocked = TRUE;

	const DxEmu::ApplicationInfo& applicationInfo = DxEmu::ApplicationInfo::getInstance();
	const DxEmu::Config& config = applicationInfo.config;

	Bool targetIsFront = ((dwFlags & DDBLT_FRONTBUFFER) == DDBLT_FRONTBUFFER);
	HRESULT hResult = DD_OK;

	CDirectDrawSurface7* sourceSurface;
	if (!targetIsFront)
		sourceSurface = interfaceCast(lpDDSrcSurface);
	else sourceSurface = this;

	/*if ((sourceSurface == this) || ((sourceSurface != NULL) && (sourceSurface->isPrimarySurface())))
	{
		DDrawDebugLog("Skipped...");
		//return hResult;
	}*/

	validateFramebuffer();

	validateVideoMemory();

#if DDRAW_DEBUG
	if ((config.apiSpecific.directDraw.surfaceSnapshots & DxEmu::Config::ApiSpecific::DirectDrawSettings::SnapshotBefore) != 0)
		saveToFile(NULL, DefaultImageFormat, (sourceSurface != NULL) ? sourceSurface->getInstanceName() : NULL, "before_blit");
#endif // DDRAW_DEBUG

	Int32u targetX = 0; // TODO: Clipper
	Int32u targetY = 0;
	Int32u targetWidth = getWidth();
	Int32u targetHeight = getHeight();

	Framebuffer* targetFramebuffer = getCurrentFramebuffer();
	GLuint targetTextureId = targetFramebuffer->glTextureId;
	CDirectDrawPalette* targetPalette = isPalettized() ? m_palette : NULL;
	GLuint targetPaletteId = (targetPalette != NULL) ? targetPalette->m_glTextureId : 0;

	Int32u sourceWidth, sourceHeight;

	if (sourceSurface != NULL)
	{
		if (sourceSurface != this)
		{
			sourceSurface->acquireAccess();
			sourceSurface->validateVideoMemory();
		}

		sourceWidth = sourceSurface->getWidth();
		sourceHeight = sourceSurface->getHeight();
	}
	else
	{
		sourceWidth = 0;
		sourceHeight = 0;
	}

	const BOOL bHasDDBltFx = ((lpDDBltFx != NULL) && (lpDDBltFx->dwSize >= sizeof(DDBLTFX)));

	// find color keys
	LPDDCOLORKEY lpDDSrcColorKey = NULL;
	if ((dwFlags & DDBLT_KEYSRC) == DDBLT_KEYSRC)
	{
		if (sourceSurface != NULL)
			lpDDSrcColorKey = sourceSurface->getColorKey(DDCKEY_SRCBLT);
		
		if (lpDDSrcColorKey == NULL)
		{
			DDrawErrorLog("No color key for source surface!");

			if (hResult == DD_OK)
				hResult = DDERR_NOCOLORKEY;
		}
	}
	else if ((dwFlags & DDBLT_KEYSRCOVERRIDE) == DDBLT_KEYSRCOVERRIDE)
	{
		if (bHasDDBltFx == TRUE)
			lpDDSrcColorKey = &lpDDBltFx->ddckSrcColorkey;
	}

	LPDDCOLORKEY lpDDDestColorKey = NULL;
	if ((dwFlags & DDBLT_KEYDEST) == DDBLT_KEYDEST)
	{
		lpDDDestColorKey = this->getColorKey(DDCKEY_DESTBLT);

		if (lpDDDestColorKey == NULL)
		{
			DDrawErrorLog("No color key for destination surface!");

			if (hResult == DD_OK)
				hResult = DDERR_NOCOLORKEY;
		}
	}
	else if ((dwFlags & DDBLT_KEYDESTOVERRIDE) == DDBLT_KEYDESTOVERRIDE)
	{
		if (bHasDDBltFx == TRUE)
			lpDDDestColorKey = &lpDDBltFx->ddckDestColorkey;
	}

	// determine destination rect
	RECT rDestRect;
	if (lpDestRect != NULL)
	{
		rDestRect = *lpDestRect;

		//RECT rDestBound = {0, 0, targetWidth, targetHeight};
		//DirectDraw::clampRect(&rDestBound, &rDestRect);

		if ((isPrimarySurface()) && ((m_directDraw->m_window.dwCoopLevelFlags & DDSCL_FULLSCREEN) != DDSCL_FULLSCREEN))
		{
			// windowed mode, has coords relative to main window!
			INT iAdjX = m_directDraw->m_window.backbuffer.iAdjX;
			rDestRect.left -= iAdjX;
			rDestRect.right -= iAdjX;

			INT iAdjY = m_directDraw->m_window.backbuffer.iAdjY;
			rDestRect.top -= iAdjY;
			rDestRect.bottom -= iAdjY;
		}

		/*if (rDestRect.top < 0)
		{
			//rDestRect.bottom += abs(rDestRect.top);
			rDestRect.top = 0;
		}

		if (rDestRect.bottom > LONG(targetHeight))
			rDestRect.bottom = targetHeight;

		if (rDestRect.left < 0)
		{
			//rDestRect.right += abs(rDestRect.left);
			rDestRect.left = 0;
		}

		if (rDestRect.right > LONG(targetWidth))
			rDestRect.right = targetWidth;
		*/
	}
	else
	{
		rDestRect.left = targetX;
		rDestRect.top = targetY;
		rDestRect.right = rDestRect.left + targetWidth;
		rDestRect.bottom = rDestRect.top + targetHeight;
	}

	// Build the list of destination rectangles clipped by the surface clipper (if any).
	const RECT rSurfaceBounds = {0, 0, LONG(targetWidth), LONG(targetHeight)};
	RECT rFallbackClipRect = rDestRect;
	CDirectDrawClipper* clipper = getEffectiveClipper();
	ClipRectList clipRects;
	clipRects.init(clipper, rFallbackClipRect);
	DWORD dwClipRectCount = clipRects.dwCount;
	RECT* lpClipRects = clipRects.lpRects;

	INT clipOffsetX = 0;
	INT clipOffsetY = 0;
	if (isPrimarySurface() && ((m_directDraw->m_window.dwCoopLevelFlags & DDSCL_FULLSCREEN) != DDSCL_FULLSCREEN))
	{
		clipOffsetX = -m_directDraw->m_window.backbuffer.iAdjX;
		clipOffsetY = -m_directDraw->m_window.backbuffer.iAdjY;
	}

	DWORD dwValidClipCount = 0;
	for (DWORD i = 0; i < dwClipRectCount; i++)
	{
		RECT rClip = lpClipRects[i];
		::OffsetRect(&rClip, clipOffsetX, clipOffsetY);

		RECT rIntersect;
		if (!::IntersectRect(&rIntersect, &rClip, &rDestRect))
			continue;

		if (!::IntersectRect(&rIntersect, &rIntersect, &rSurfaceBounds))
			continue;

		lpClipRects[dwValidClipCount++] = rIntersect;
	}
	dwClipRectCount = dwValidClipCount;

	m_directDraw->acquireRenderDevice();

	// A blit into the target texture must not sample that texture while it is
	// attached to the draw framebuffer. Copy it first for self-blits and for
	// destination color-key blits, which sample the old destination.
	GLuint tempCopyTextureId = 0;
	if ((!targetIsFront) && (sourceSurface != NULL) && ((sourceSurface == this) || (lpDDDestColorKey != NULL)))
	{
		glGenTextures(1, &tempCopyTextureId); DDrawGLCheckError();
		if (tempCopyTextureId != 0)
		{
			glBindTexture(GL_TEXTURE_2D, tempCopyTextureId); DDrawGLCheckError();

			const GLenum minFilter = (config.graphics.rendering.texture.minFilter == 0) ? GL_NEAREST : GL_LINEAR;
			const GLenum magFilter = (config.graphics.rendering.texture.magFilter == 0) ? GL_NEAREST : GL_LINEAR;
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, minFilter); DDrawGLCheckError();
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, magFilter); DDrawGLCheckError();
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); DDrawGLCheckError();
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE); DDrawGLCheckError();

			glTexImage2D(GL_TEXTURE_2D, 0, targetFramebuffer->glTextureInternalFormat,
				targetWidth, targetHeight, 0, targetFramebuffer->glTextureFormat, targetFramebuffer->glTextureType, NULL); DDrawGLCheckError();

			glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, targetFramebuffer->glFramebufferId); DDrawGLCheckError();
			glReadBuffer(GL_COLOR_ATTACHMENT0_EXT);
			glCopyTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 0, 0, targetWidth, targetHeight); DDrawGLCheckError();
			glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, 0); DDrawGLCheckError();
			glReadBuffer(GL_BACK);

			glBindTexture(GL_TEXTURE_2D, 0); DDrawGLCheckError();
		}
	}

	glPushAttrib(GL_COLOR_BUFFER_BIT | GL_PIXEL_MODE_BIT | GL_VIEWPORT_BIT | GL_ENABLE_BIT); DDrawGLCheckError();
	
	if (!targetIsFront)
	{
		assert(targetFramebuffer->glFramebufferId != 0);
		glBindFramebufferEXT(GL_DRAW_FRAMEBUFFER_EXT, targetFramebuffer->glFramebufferId); DDrawGLCheckError();
		glViewport(0, 0, targetWidth, targetHeight); DDrawGLCheckError();

		// The projection in updateViewport() matches the window size. Use the target surface
		// size while rendering into an offscreen framebuffer.
		glMatrixMode(GL_PROJECTION); DDrawGLCheckError();
		glPushMatrix(); DDrawGLCheckError();
		glLoadIdentity(); DDrawGLCheckError();
		glOrtho(0, targetWidth, 0, targetHeight, -1.0, 1.0); DDrawGLCheckError();
		glMatrixMode(GL_MODELVIEW); DDrawGLCheckError();
	}

	glEnable(GL_SCISSOR_TEST);

	if ((dwFlags & DDBLT_COLORFILL) == DDBLT_COLORFILL)
	{
		Int32f r, g, b, a;

		const DWORD dwColor = ((lpDDBltFx != NULL) ? lpDDBltFx->dwFillColor : 0);

		if (isPalettized())
		{
			r = 0.0f;
			g = 0.0f;
			b = 0.0f;
			a = Int32f(dwColor) / 255;
		}
		else
		{
			unpackColor(dwColor, r, g, b, a);
			if (getBpp() == 32)
				a = Int32f((dwColor >> 24) & 0xFF) / 255.0f;
		}

		glClearColor(r, g, b, a);

		for (DWORD i = 0; i < dwClipRectCount; i++)
		{
			const RECT& rClip = lpClipRects[i];
			glScissor(rClip.left, rClip.top, GetRectWidth(&rClip), GetRectHeight(&rClip));
			glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
		}
	}

	if (sourceSurface != NULL)
	{
		//glDisable(GL_SCISSOR_TEST);

		Framebuffer* sourceFramebuffer = sourceSurface->getCurrentFramebuffer();
		GLuint sourceTextureId = sourceFramebuffer->glTextureId;
		if ((tempCopyTextureId != 0) && (sourceSurface == this))
			sourceTextureId = tempCopyTextureId;

		CDirectDrawPalette* sourcePalette = sourceSurface->isPalettized() ? sourceSurface->m_palette : NULL;
		GLuint sourcePaletteId = (sourcePalette != NULL) ? sourcePalette->m_glTextureId : 0;

		static const ShaderInfo::UniformName textureNameList[] = {ShaderInfo::UniformSrcTexture, ShaderInfo::UniformDestTexture, ShaderInfo::UniformSrcPalette, ShaderInfo::UniformDestPalette};
		static const GLenum textureUnitList[] = {GL_TEXTURE0_ARB, GL_TEXTURE1_ARB, GL_TEXTURE2_ARB, GL_TEXTURE3_ARB};
		GLuint* textureIdList[] = {&sourceTextureId, &targetTextureId, &sourcePaletteId, &targetPaletteId};

		GLuint sourceShaderFlags = 0;
		GLuint targetShaderFlags = 0;

		if (lpDDSrcColorKey != NULL)
			sourceShaderFlags |= FlagSrcKey;

		if (lpDDDestColorKey != NULL)
		{
			targetShaderFlags |= FlagDestKey;
			if (tempCopyTextureId != 0)
				targetTextureId = tempCopyTextureId;
		}
		else targetTextureId = 0; // Avoid sampling the render target (feedback loop).

		if (sourceSurface->isPalettized())
			sourceShaderFlags |= FlagIndexMode;

		if (this->isPalettized())
			targetShaderFlags |= FlagIndexMode;

		if (sourceSurface->isPalettized() && this->isPalettized() && (sourceSurface->m_palette != m_palette))
			sourceShaderFlags |= FlagRemapPalette;

		ShaderBank* shaderBank = NULL;
		ShaderInfo* shaderInfo = NULL;
		GLProgram* shaderProgram = NULL;

		if ((sourceShaderFlags | targetShaderFlags) != 0)
		{
			// use shader
			shaderBank = &ShaderBank::getInstance();
			shaderBank->acquireAccess();

			shaderInfo = &shaderBank->getEntry(ShaderBank::SurfaceBlitShader);
			DDrawDebugLog("Using shader %s...", shaderInfo->getName());

			shaderProgram = shaderInfo->getGLProgram();
			if (!shaderProgram->bind())
				DDrawErrorLog("Unable to bind surface blit shader!");

			// set texture samplers
			for (Int32u i = 0; i < GetArrayLength(textureNameList); i++)
			{
				const GLProgram::LocationType location = shaderInfo->getUniformLocation(textureNameList[i]);
				if (location != GLProgram::InvalidLocation)
					shaderProgram->setUniform1i(location, (textureUnitList[i] - GL_TEXTURE0_ARB));
				else *(textureIdList[i]) = 0;
			}

			// set color key uniforms
			static ShaderInfo::UniformName colorKeyPackedLowNameList[] = {ShaderInfo::UniformSrcColorKeyPackedLow, ShaderInfo::UniformDestColorKeyPackedLow};
			static ShaderInfo::UniformName colorKeyPackedHighNameList[] = {ShaderInfo::UniformSrcColorKeyPackedHigh, ShaderInfo::UniformDestColorKeyPackedHigh};
			static ShaderInfo::UniformName colorKeyRangeNameList[] = {ShaderInfo::UniformSrcColorRange, ShaderInfo::UniformDestColorRange};
			static ShaderInfo::UniformName colorKeyScaleNameList[] = {ShaderInfo::UniformSrcColorScale, ShaderInfo::UniformDestColorScale};
			const LPDDCOLORKEY colorKeyList[] = {lpDDSrcColorKey, lpDDDestColorKey};
			const CDirectDrawSurface7* surfaceList[] = {sourceSurface, this};

			for (Int32u i = 0; i < GetArrayLength(colorKeyPackedLowNameList); i++)
			{
				const LPDDCOLORKEY lpDDColorKey = colorKeyList[i];
				if (lpDDColorKey == NULL)
					continue;

				const CDirectDrawSurface7* surface = surfaceList[i];

				const DWORD dwColorLow = lpDDColorKey->dwColorSpaceLowValue;
				const DWORD dwColorHigh = lpDDColorKey->dwColorSpaceHighValue;

				DWORD maskTotal = 0;
				if (surface->isPalettized())
					maskTotal = 0x000000FF;
				else
				{
					const DDPIXELFORMAT& pf = surface->m_ddSurfaceDesc2.ddpfPixelFormat;
					maskTotal = pf.dwRBitMask | pf.dwGBitMask | pf.dwBBitMask | ((i == 1) ? pf.dwRGBAlphaBitMask : 0);
				}

				// packed low
				{
					const GLProgram::LocationType location = shaderInfo->getUniformLocation(colorKeyPackedLowNameList[i]);
					if (location != GLProgram::InvalidLocation)
						shaderProgram->setUniform1i(location, (GLProgram::Param1i)(dwColorLow & maskTotal));
				}

				// packed high
				{
					const GLProgram::LocationType location = shaderInfo->getUniformLocation(colorKeyPackedHighNameList[i]);
					if (location != GLProgram::InvalidLocation)
						shaderProgram->setUniform1i(location, (GLProgram::Param1i)(dwColorHigh & maskTotal));
				}

				// range and scale
				{
					GLProgram::Param4i rangeKey = {};
					GLProgram::Param4i scaleKey = {};
					if (surface->isPalettized())
					{
						rangeKey.v[3] = 0x000000FF;
						scaleKey.v[3] = 1;
					}
					else
					{
						const DDPIXELFORMAT& pf = surface->m_ddSurfaceDesc2.ddpfPixelFormat;
						DWORD masks[4] = {pf.dwRBitMask, pf.dwGBitMask, pf.dwBBitMask, (i == 1) ? pf.dwRGBAlphaBitMask : 0};
						for (int c = 0; c < 4; c++)
						{
							DWORD m = masks[c];
							if (m == 0) { rangeKey.v[c] = 0; scaleKey.v[c] = 0; continue; }
							DWORD shift = 0; DWORD mm = m;
							while ((mm & 1) == 0) { mm >>= 1; shift++; }
							rangeKey.v[c] = (GLProgram::Param1i)(m >> shift);
							scaleKey.v[c] = (GLProgram::Param1i)(1 << shift);
						}
					}

					const GLProgram::LocationType rangeLocation = shaderInfo->getUniformLocation(colorKeyRangeNameList[i]);
					if (rangeLocation != GLProgram::InvalidLocation)
						shaderProgram->setUniform4i(rangeLocation, rangeKey);

					const GLProgram::LocationType scaleLocation = shaderInfo->getUniformLocation(colorKeyScaleNameList[i]);
					if (scaleLocation != GLProgram::InvalidLocation)
						shaderProgram->setUniform4i(scaleLocation, scaleKey);
				}
			}

			// set flags
			shaderProgram->setUniform1i(shaderInfo->getUniformLocation(ShaderInfo::UniformDestFlags), targetShaderFlags);
			shaderProgram->setUniform1i(shaderInfo->getUniformLocation(ShaderInfo::UniformSrcFlags), sourceShaderFlags);
		}
		const Int32f x1 = Int32f(rDestRect.left);
		const Int32f y1 = Int32f(rDestRect.top);
		const Int32f x2 = Int32f(rDestRect.right);
		const Int32f y2 = Int32f(rDestRect.bottom);
		const Int32f z1 = 0.0f;

		Int32f s1, t1, s2, t2;
		
		RECT rSrcRect;

		if (lpSrcRect != NULL)
		{
			rSrcRect = *lpSrcRect;

			//RECT rSrcBound = {0, 0, sourceWidth, sourceHeight};
			//DirectDraw::clampRect(&rSrcBound, &rSrcRect);

			/*rSrcRect.left = sourceWidth - GetRectWidth(lpSrcRect);
			rSrcRect.right = rSrcRect.left + GetRectWidth(lpSrcRect);

			rSrcRect.top = sourceHeight - GetRectHeight(lpSrcRect);
			rSrcRect.bottom = rSrcRect.top + GetRectHeight(lpSrcRect);*/

			if (rSrcRect.left == 0)
			{
				s1 = 0.0f;

				if (rSrcRect.right == LONG(sourceWidth))
					s2 = 1.0f;
				else s2 = s1 + (Int32f(GetRectWidth(&rSrcRect)) / sourceWidth);
			}
			else
			{
				s1 = (Int32f(rSrcRect.left) / sourceWidth);
				s2 = s1 + (Int32f(GetRectWidth(&rSrcRect)) / sourceWidth);
			}
			
		
			if (rSrcRect.top == 0)
			{
				t1 = 0.0f;

				if (rSrcRect.bottom == LONG(sourceHeight))
					t2 = 1.0f;
				else t2 = t1 + (Int32f(GetRectHeight(&rSrcRect)) / sourceHeight);	
			}
			else
			{
				t1 = (Int32f(rSrcRect.top) / sourceHeight);
				t2 = t1 + (Int32f(GetRectHeight(&rSrcRect)) / sourceHeight);
			}
		}
		else
		{
			rSrcRect.left = 0;
			rSrcRect.top = 0;
			rSrcRect.right = sourceWidth;
			rSrcRect.bottom = sourceHeight;
			
			s1 = 0.0f;
			t1 = 0.0f;
			s2 = 1.0f;
			t2 = 1.0f;
		}

#if 0
	if (sourceSurface == this)
	{
		RECT rCollisionRect;
		if (::IntersectRect(&rCollisionRect, &rSrcRect, &rDestRect) != FALSE)
		{
			DDrawDebugLog("Rendering itself inside itself!");
			assert(False);
		}
	}
#endif 

	#if DDRAW_DEBUG
		if ((shaderProgram != NULL) && (config.apiSpecific.directDraw.surfaceBorder != 0))
		{
			const GLProgram::LocationType location = shaderInfo->getUniformLocation(ShaderInfo::UniformSrcBorder);
			if (location != GLProgram::InvalidLocation)
			{
				const Int32f borderValue = Int32f(config.apiSpecific.directDraw.surfaceBorder);
				GLProgram::Param4f borderCoord;
#if 1
				const Int64f ux = (1.0 / sourceWidth) * borderValue;
				borderCoord.v[0] = Int32f(s1 + ux); // x1
				borderCoord.v[2] = Int32f(s2 - ux); // x2

				const Int64f uy = (1.0 / sourceHeight) * borderValue;
				borderCoord.v[1] = Int32f(t1 + uy); // y1
				borderCoord.v[3] = Int32f(t2 - uy); // y2
				
				shaderProgram->setUniform4f(location, borderCoord);
#else

				borderCoord.v[0] = (1.0 /  GetRectWidth(&rSrcRect)) * rSrcRect.left;
				borderCoord.v[2] = (1.0 /  GetRectWidth(&rSrcRect)) * rSrcRect.right;
				borderCoord.v[1] = (1.0 /  GetRectHeight(&rSrcRect)) *  rSrcRect.top;
				borderCoord.v[3] = (1.0 /  GetRectHeight(&rSrcRect)) * rSrcRect.bottom;

				shaderProgram->setUniform4f(location, borderCoord);
				
				GLProgram::Param2f borderSizes;
				borderSizes.v[0] = (1.0 / targetWidth) * borderValue;
				borderSizes.v[1] = (1.0 / targetHeight) * borderValue;

				const GLProgram::LocationType location = shaderInfo->getUniformLocation(ShaderInfo::UniformSrcBorderSizes);
				shaderProgram->setUniform2f(location, borderSizes);
#endif
			}
		}
	#endif

		DDrawDebugLog("Rendering textured quad: %d - %f %f %f %f - %f %f %f %f", sourceTextureId, x1, y1, x2, y2, s1, t1, s2, t2);

		for (Int32u i = 0; i < GetArrayLength(textureNameList); i++)
		{
			const GLuint textureId = *(textureIdList[i]);
			if (textureId == 0)
				continue;

			glActiveTextureARB(textureUnitList[i]); DDrawGLCheckError();
			glBindTexture(GL_TEXTURE_2D, textureId); DDrawGLCheckError();
			glEnable(GL_TEXTURE_2D); DDrawGLCheckError();
		}

		// render vertices
		struct TypeAlign(32) Vertex
		{
			Int32f x, y, z;
			Int32f u, v;
		};

#if 0
		const GLenum vertexMode = GL_TRIANGLE_STRIP;
		const Vertex vertexArray[] =
		{
			{x1, y1, z1, s1, t1},
			{x1, y2, z1, s1, t2},
			{x2, y1, z1, s2, t1},
			{x2, y2, z1, s2, t2}
		};
#else
		const GLenum vertexMode = GL_QUADS;
		const Vertex vertexArray[] =
		{
			{x1, y1, z1, s1, t1},
			{x2, y1, z1, s2, t1},
			{x2, y2, z1, s2, t2},
			{x1, y2, z1, s1, t2}
		};
#endif

		const Int8u* vertexData = reinterpret_cast<const Int8u*>(&vertexArray[0]);
		const Int8u* texCoordData = (vertexData + (offsetof(Vertex, u)));

		// Destination texture coordinates for the destination color key.
		const Int32f du1 = Int32f(rDestRect.left) / Int32f(targetWidth);
		const Int32f dv1 = Int32f(rDestRect.top) / Int32f(targetHeight);
		const Int32f du2 = Int32f(rDestRect.right) / Int32f(targetWidth);
		const Int32f dv2 = Int32f(rDestRect.bottom) / Int32f(targetHeight);
		const Int32f destTexCoordArray[] = {du1, dv1, du2, dv1, du2, dv2, du1, dv2};

		glEnableClientState(GL_VERTEX_ARRAY); DDrawGLCheckError();
		glEnableClientState(GL_TEXTURE_COORD_ARRAY); DDrawGLCheckError();

		glVertexPointer(3, GL_FLOAT, sizeof(Vertex), vertexData); DDrawGLCheckError();
		glTexCoordPointer(2, GL_FLOAT, sizeof(Vertex), texCoordData); DDrawGLCheckError();

		glClientActiveTextureARB(GL_TEXTURE1_ARB); DDrawGLCheckError();
		glEnableClientState(GL_TEXTURE_COORD_ARRAY); DDrawGLCheckError();
		glTexCoordPointer(2, GL_FLOAT, 0, destTexCoordArray); DDrawGLCheckError();
		glClientActiveTextureARB(GL_TEXTURE0_ARB); DDrawGLCheckError();

		for (DWORD i = 0; i < dwClipRectCount; i++)
		{
			const RECT& rClip = lpClipRects[i];
			glScissor(rClip.left, rClip.top, GetRectWidth(&rClip), GetRectHeight(&rClip));
			glDrawArrays(vertexMode, 0, GetArrayLength(vertexArray)); DDrawGLCheckError();
		}

		glDisableClientState(GL_TEXTURE_COORD_ARRAY); DDrawGLCheckError();
		glClientActiveTextureARB(GL_TEXTURE1_ARB); DDrawGLCheckError();
		glDisableClientState(GL_TEXTURE_COORD_ARRAY); DDrawGLCheckError();
		glClientActiveTextureARB(GL_TEXTURE0_ARB); DDrawGLCheckError();
		glDisableClientState(GL_VERTEX_ARRAY); DDrawGLCheckError();

		// unbind textures and fbo
		for (Int32u i = 0; i < GetArrayLength(textureNameList); i++)
		{
			const GLuint textureId = *(textureIdList[i]);
			if (textureId == 0)
				continue;

			glActiveTextureARB(textureUnitList[i]); DDrawGLCheckError();
			glBindTexture(GL_TEXTURE_2D, 0); DDrawGLCheckError();
			glDisable(GL_TEXTURE_2D); DDrawGLCheckError();
		}

		if (shaderProgram != NULL)
		{
			shaderProgram->unbind();
			shaderBank->releaseAccess();
		}
	} // sourceSurface != NULL

	if (tempCopyTextureId != 0)
	{
		glDeleteTextures(1, &tempCopyTextureId); DDrawGLCheckError();
	}
	 
	if (!targetIsFront)
	{
		glMatrixMode(GL_PROJECTION); DDrawGLCheckError();
		glPopMatrix(); DDrawGLCheckError();
		glMatrixMode(GL_MODELVIEW); DDrawGLCheckError();

		glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, 0); DDrawGLCheckError();

		targetFramebuffer->bRefreshSystemMemory = True;	
		AtomicInc(&m_dwUniquenessValue);
	}

	glPopAttrib(); DDrawGLCheckError();

	m_directDraw->releaseRenderDevice();

	if ((sourceSurface != NULL) && (sourceSurface != this))
		sourceSurface->releaseAccess();

#if DDRAW_DEBUG
	if ((config.apiSpecific.directDraw.surfaceSnapshots & DxEmu::Config::ApiSpecific::DirectDrawSettings::SnapshotAfter) != 0)
		saveToFile(NULL, DefaultImageFormat, (sourceSurface != NULL) ? sourceSurface->getInstanceName() : NULL, "after_blit");
#endif // DDRAW_DEBUG

	m_lockInfo.bIsLocked = FALSE; 
	return hResult;

#elif DDRAW_DIRECT3D

	const int dstBpp = (int)getBpp(), dstBytes = dstBpp / 8;
	const LONG dstW = (LONG)getWidth(), dstH = (LONG)getHeight();
	const RECT bounds = {0, 0, dstW, dstH};
	BYTE* const dstBase = (BYTE*)m_ddSurfaceDesc2.lpSurface;
	if (dstBase == NULL)
		return DDERR_INVALIDPARAMS;
	const DWORD dstPitch = m_ddSurfaceDesc2.lPitch;

	// Windowed primary blits use screen coordinates; convert them to surface coordinates.
	INT destOffsetX = 0, destOffsetY = 0;
	if (isPrimarySurface() && ((m_directDraw->m_window.dwCoopLevelFlags & DDSCL_FULLSCREEN) != DDSCL_FULLSCREEN))
	{
		destOffsetX = -m_directDraw->m_window.backbuffer.iAdjX;
		destOffsetY = -m_directDraw->m_window.backbuffer.iAdjY;
	}

	const D3D9RenderDeviceLock renderDeviceLock(m_directDraw);
	if (!renderDeviceLock.acquired)
		return DDERR_GENERIC;

	// Color fill.
	if ((dwFlags & DDBLT_COLORFILL) == DDBLT_COLORFILL)
	{
		const DWORD fill = (lpDDBltFx != NULL) ? lpDDBltFx->dwFillColor : 0;
		RECT r;
		if (lpDestRect != NULL)
		{
			r = *lpDestRect;
			::OffsetRect(&r, destOffsetX, destOffsetY);
		}
		else r = bounds;
		if (!::IntersectRect(&r, &r, &bounds))
			return DD_OK;

		// Clip rectangles: the clipper's region, or the destination rectangle.
		CDirectDrawClipper* clipper = getEffectiveClipper();
		INT clipOffsetX = 0, clipOffsetY = 0;
		if (clipper != NULL && isPrimarySurface() && ((m_directDraw->m_window.dwCoopLevelFlags & DDSCL_FULLSCREEN) != DDSCL_FULLSCREEN))
		{
			clipOffsetX = -m_directDraw->m_window.backbuffer.iAdjX;
			clipOffsetY = -m_directDraw->m_window.backbuffer.iAdjY;
		}
		ClipRectList clipRects;
		clipRects.init(clipper, r, clipOffsetX, clipOffsetY);

		// A color fill on a clipped surface must not touch a fully clipped area.
		if (!clipRectsIntersectRect(clipRects.lpRects, clipRects.dwCount, r))
			return DD_OK;

		if (!createD3D9Resources())
			return DDERR_GENERIC;

		DWORD color;
		if (dstBpp == 8)
			color = 0xFF000000u | ((fill & 0xFFu) << 16);
		else if (dstBpp == 32)
			color = fill;
		else color = 0xFF000000u | pixelToRgb(fill, dstBpp, NULL);
		const Bool preserveAlpha = (dstBpp == 32) ? True : False;
		const Bool preserveIndex = (dstBpp == 8) ? True : False;
		const Bool succeeded = uploadD3D9TextureTo(m_framebuffer.lpTexture, NULL, preserveAlpha, preserveIndex)
			&& drawD3D9ColorFill(r, color, clipRects.lpRects, clipRects.dwCount)
			&& downloadD3D9Texture(preserveAlpha, preserveIndex);
		if (!succeeded)
			return DDERR_GENERIC;
		m_framebuffer.bRefreshVideoMemory = False;
		AtomicInc(&m_dwUniquenessValue);
		return DD_OK;
	}

	CDirectDrawSurface7* const src = interfaceCast(lpDDSrcSurface);
	if (src == NULL || src->m_ddSurfaceDesc2.lpSurface == NULL)
		return DDERR_INVALIDPARAMS;
	if (!createD3D9Resources() || !src->createD3D9Resources())
		return DDERR_GENERIC;

	const LONG srcW = (LONG)src->getWidth(), srcH = (LONG)src->getHeight();
	if (srcW <= 0 || srcH <= 0 || dstW <= 0 || dstH <= 0)
		return DD_OK;

	LPDDCOLORKEY srcKey = NULL;
	if ((dwFlags & DDBLT_KEYSRC) == DDBLT_KEYSRC)
		srcKey = src->getColorKey(DDCKEY_SRCBLT);
	else if (((dwFlags & DDBLT_KEYSRCOVERRIDE) == DDBLT_KEYSRCOVERRIDE) && (lpDDBltFx != NULL))
		srcKey = &lpDDBltFx->ddckSrcColorkey;

	LPDDCOLORKEY dstKey = NULL;
	if ((dwFlags & DDBLT_KEYDEST) == DDBLT_KEYDEST)
		dstKey = getColorKey(DDCKEY_DESTBLT);
	else if (((dwFlags & DDBLT_KEYDESTOVERRIDE) == DDBLT_KEYDESTOVERRIDE) && (lpDDBltFx != NULL))
		dstKey = &lpDDBltFx->ddckDestColorkey;

	const RECT sRect = lpSrcRect ? *lpSrcRect : RECT{0, 0, srcW, srcH};
	RECT dRect;
	if (lpDestRect != NULL)
	{
		dRect = *lpDestRect;
		::OffsetRect(&dRect, destOffsetX, destOffsetY);
	}
	else dRect = bounds;

	// Clip rectangles: the clipper's region, or the destination rectangle.
	CDirectDrawClipper* clipper = getEffectiveClipper();
	INT clipOffsetX = 0, clipOffsetY = 0;
	if (clipper != NULL && isPrimarySurface() && ((m_directDraw->m_window.dwCoopLevelFlags & DDSCL_FULLSCREEN) != DDSCL_FULLSCREEN))
	{
		clipOffsetX = -m_directDraw->m_window.backbuffer.iAdjX;
		clipOffsetY = -m_directDraw->m_window.backbuffer.iAdjY;
	}
	ClipRectList clipRects;
	clipRects.init(clipper, dRect, clipOffsetX, clipOffsetY);

	// A fully clipped blit must not touch the surface (no texture upload/download).
	RECT clipTarget;
	::IntersectRect(&clipTarget, &dRect, &bounds);
	if (!clipRectsIntersectRect(clipRects.lpRects, clipRects.dwCount, clipTarget))
		return DD_OK;

	BYTE* savedDst = NULL;
	if (dstKey != NULL)
	{
		const size_t savedSize = size_t(dstPitch) * size_t(dstH);
		savedDst = (BYTE*)malloc(savedSize);
		if (savedDst == NULL)
			return DDERR_OUTOFMEMORY;
		memcpy(savedDst, dstBase, savedSize);
	}

	const Bool preserveSrcAlpha = (src->getBpp() == 32 && getBpp() == 32 && srcKey == NULL && dstKey == NULL) ? True : False;
	const Bool preserveDstAlpha = (getBpp() == 32) ? True : False;
	const Bool preserveIndex = (src->getBpp() == 8 && getBpp() == 8 && src->m_palette == m_palette) ? True : False;
	IDirect3DTexture9* sourceTexture = src->m_framebuffer.lpTexture;
	IDirect3DTexture9* scratchTexture = NULL;
	if (src == this)
	{
		IDirect3DDevice9* const device = getD3D9Device(m_directDraw);
		if (device != NULL && SUCCEEDED(device->CreateTexture(UINT(dstW), UINT(dstH), 1, 0, D3DFMT_A8R8G8B8, D3DPOOL_DEFAULT, &scratchTexture, NULL)) && scratchTexture != NULL)
			sourceTexture = scratchTexture;
		else scratchTexture = NULL;
	}

	Bool succeeded = False;
	if (src != this || scratchTexture != NULL)
	{
		succeeded = uploadD3D9TextureTo(m_framebuffer.lpTexture, NULL, preserveDstAlpha, preserveIndex);
		if (succeeded)
		{
			succeeded = (scratchTexture != NULL)
				? uploadD3D9TextureTo(scratchTexture, srcKey, preserveSrcAlpha, preserveIndex)
				: src->uploadD3D9TextureTo(sourceTexture, srcKey, preserveSrcAlpha, preserveIndex);
		}
		succeeded = succeeded
			&& drawD3D9Blit(src, sourceTexture, sRect, dRect, clipRects.lpRects, clipRects.dwCount, srcKey != NULL)
			&& downloadD3D9Texture(preserveDstAlpha, preserveIndex);
		if (succeeded)
			m_framebuffer.bRefreshVideoMemory = False;
	}
	if (scratchTexture != NULL)
		scratchTexture->Release();

	if (succeeded && dstKey != NULL && savedDst != NULL)
	{
		const DWORD keyLow = dstKey->dwColorSpaceLowValue;
		const DWORD keyHigh = dstKey->dwColorSpaceHighValue;
		for (LONG y = 0; y < dstH; y++)
		{
			const BYTE* const savedRow = savedDst + y * dstPitch;
			BYTE* const dstRow = dstBase + y * dstPitch;
			for (LONG x = 0; x < dstW; x++)
			{
				const DWORD value = readPixel(savedRow + x * dstBytes, dstBpp);
				if (value >= keyLow && value <= keyHigh)
					writePixel(dstRow + x * dstBytes, dstBpp, value);
			}
		}
	}

	if (savedDst != NULL)
		free(savedDst);

	if (!succeeded)
		return DDERR_GENERIC;

	AtomicInc(&m_dwUniquenessValue);
	return DD_OK;

#endif // DDRAW_OPENGL
}

HRESULT CDirectDrawSurface7::renderToFramebuffer(Int32u framebufferId)
{
#if DDRAW_OPENGL

	if (isPalettized())
	{
		renderSurface(NULL, NULL, NULL, DDBLT_FRONTBUFFER, NULL);
	}
	else
	{
		const CDirectDrawSurface7::Framebuffer* framebuffer = getCurrentFramebuffer();
		if (framebuffer->glFramebufferId == 0)
			return False;

		validateVideoMemory();

		// The caller (renderFrame) already holds the render device.
		glPushAttrib(GL_COLOR_BUFFER_BIT | GL_PIXEL_MODE_BIT | GL_VIEWPORT_BIT | GL_ENABLE_BIT); DDrawGLCheckError();

		assert(framebuffer->glFramebufferId != 0);
		glBindFramebufferEXT(GL_READ_FRAMEBUFFER_EXT, framebuffer->glFramebufferId); DDrawGLCheckError();
		glBindFramebufferEXT(GL_DRAW_FRAMEBUFFER_EXT, framebufferId); DDrawGLCheckError();

				const Int32u width = getWidth();
		const Int32u height = getHeight();

		const Int32u destWidth = m_directDraw->m_window.backbuffer.dwWidth;
		const Int32u destHeight = m_directDraw->m_window.backbuffer.dwHeight;
				glViewport(0, 0, destWidth, destHeight); DDrawGLCheckError();
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT); DDrawGLCheckError();

		glBlitFramebufferEXT(0, 0, width, height, 0, destHeight, destWidth, 0, GL_COLOR_BUFFER_BIT/* | GL_DEPTH_BUFFER_BIT*/, GL_NEAREST); DDrawGLCheckError();	
	

		glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, 0); DDrawGLCheckError();
		glPopAttrib(); DDrawGLCheckError();
	}

	return True;

#elif DDRAW_DIRECT3D

	return True;
#endif // DDRAW_OPENGL
}

#endif // DDRAW_PROXY
