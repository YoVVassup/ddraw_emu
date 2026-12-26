#pragma once

#include <ddraw/iddraw_base.hpp>
#include <dxemu/dxemu_interface_wrapper.hpp>

// IDirectDrawSurface7 interface: http://msdn.microsoft.com/en-us/library/windows/desktop/gg426178%28v=VS.85%29.aspx
// Accessing Surface Memory Directly: http://msdn.microsoft.com/en-us/library/aa918494.aspx

//////////////////////////////////////////////////////////////////////////

class CDirectDraw7;
class CDirectDrawPalette;
class CDirectDrawClipper;
class CDirectDrawSurface1;
class CDirectDrawSurface2;
class CDirectDrawSurface3;
class CDirectDrawSurface4;

class CDirectDrawSurface7 : DDrawIntefaceInheritance2(DirectDrawSurface7)
{
public:
#if DDRAW_PROXY
	CDirectDrawSurface7(LPDIRECTDRAWSURFACE7 lpDDSurface, CDDrawBaseClass* parentObject = NULL);
#else
	CDirectDrawSurface7(CDirectDraw7* directDraw, LPDDSURFACEDESC2 lpDDSurfaceDesc2, CDDrawBaseClass* parentObject = NULL);
#endif // DDRAW_PROXY

	virtual ~CDirectDrawSurface7(Void);

	//////////////////////////////////////////////////////////////////////////

	/*** IUnknown methods ***/
	HRESULT STDCALL QueryInterface (REFIID riid, LPVOID FAR * ppvObject);
	ULONG STDCALL AddRef(Void);
	ULONG STDCALL Release(Void);

	/*** IDirectDrawSurface methods ***/
	HRESULT STDCALL AddAttachedSurface(LPDIRECTDRAWSURFACE7 lpDDSurface);
	HRESULT STDCALL AddOverlayDirtyRect(LPRECT lpRect);
	HRESULT STDCALL Blt(LPRECT lpDestRect, LPDIRECTDRAWSURFACE7 lpDDSrcSurface, LPRECT lpSrcRect, DWORD dwFlags, LPDDBLTFX lpDDBltFx);
	HRESULT STDCALL BltBatch(LPDDBLTBATCH lpDDBltBatch, DWORD dwCount, DWORD dwFlags);
	HRESULT STDCALL BltFast(DWORD dwX, DWORD dwY, LPDIRECTDRAWSURFACE7 lpDDSrcSurface, LPRECT lpSrcRect, DWORD dwFlags);
	HRESULT STDCALL DeleteAttachedSurface(DWORD dwFlags, LPDIRECTDRAWSURFACE7 lpDDSAttachedSurface);
	HRESULT STDCALL EnumAttachedSurfaces(LPVOID lpContext, LPDDENUMSURFACESCALLBACK7 lpEnumSurfacesCallback);
	HRESULT STDCALL EnumOverlayZOrders(DWORD dwFlags, LPVOID lpContext, LPDDENUMSURFACESCALLBACK7 lpEnumSurfacesCallback);
	HRESULT STDCALL Flip(LPDIRECTDRAWSURFACE7 lpDDSurfaceTargetOverride, DWORD dwFlags);
	HRESULT STDCALL GetAttachedSurface(LPDDSCAPS2 lpDDSCaps2, LPDIRECTDRAWSURFACE7 FAR *lplpDDAttachedSurface);
	HRESULT STDCALL GetBltStatus(DWORD dwFlags);
	HRESULT STDCALL GetCaps(LPDDSCAPS2 lpDDSCaps2);
	HRESULT STDCALL GetClipper(LPDIRECTDRAWCLIPPER FAR *lplpDDClipper);
	HRESULT STDCALL GetColorKey(DWORD dwFlags, LPDDCOLORKEY lpDDColorKey);
	HRESULT STDCALL GetDC(HDC FAR *lphDC);
	HRESULT STDCALL GetFlipStatus(DWORD dwFlags);
	HRESULT STDCALL GetOverlayPosition(LPLONG lplX, LPLONG lplY);
	HRESULT STDCALL GetPalette(LPDIRECTDRAWPALETTE FAR *lplpDDPalette);
	HRESULT STDCALL GetPixelFormat(LPDDPIXELFORMAT lpDDPixelFormat);
	HRESULT STDCALL GetSurfaceDesc(LPDDSURFACEDESC2 lpDDSurfaceDesc2);
	HRESULT STDCALL Initialize(LPDIRECTDRAW lpDD, LPDDSURFACEDESC2 lpDDSurfaceDesc2);
	HRESULT STDCALL IsLost(Void);
	HRESULT STDCALL Lock(LPRECT lpDestRect, LPDDSURFACEDESC2 lpDDSurfaceDesc2, DWORD dwFlags, HANDLE hEvent);
	HRESULT STDCALL ReleaseDC(HDC hDC);
	HRESULT STDCALL Restore(Void);
	HRESULT STDCALL SetClipper(LPDIRECTDRAWCLIPPER lpDDClipper);
	HRESULT STDCALL SetColorKey(DWORD dwFlags, LPDDCOLORKEY lpDDColorKey);
	HRESULT STDCALL SetOverlayPosition(LONG lX, LONG lY);
	HRESULT STDCALL SetPalette(LPDIRECTDRAWPALETTE FAR lpDDPalette);
	HRESULT STDCALL Unlock(LPRECT lpRect);
	HRESULT STDCALL UpdateOverlay(LPRECT lpSrcRect, LPDIRECTDRAWSURFACE7 lpDDDestSurface, LPRECT lpDestRect, DWORD dwFlags, LPDDOVERLAYFX lpDDOverlayFx);
	HRESULT STDCALL UpdateOverlayDisplay(DWORD dwFlags);
	HRESULT STDCALL UpdateOverlayZOrder(DWORD dwFlags, LPDIRECTDRAWSURFACE7 lpDDSReference);
	
	/*** Added in the v2 interface ***/
	HRESULT STDCALL GetDDInterface(LPVOID FAR *lplpDD);
	HRESULT STDCALL PageLock(DWORD dwFlags);
	HRESULT STDCALL PageUnlock(DWORD dwFlags);
	
	/*** Added in the v3 interface ***/
	HRESULT STDCALL SetSurfaceDesc(LPDDSURFACEDESC2 lpDDSurfaceDesc2, DWORD dwFlags);
	
	/*** Added in the v4 interface ***/
	HRESULT STDCALL SetPrivateData(REFGUID guidTag, LPVOID lpData, DWORD cbSize, DWORD dwFlags);
	HRESULT STDCALL GetPrivateData(REFGUID guidTag, LPVOID lpBuffer, LPDWORD lpcbBufferSize);
	HRESULT STDCALL FreePrivateData(REFGUID guidTag);
	HRESULT STDCALL GetUniquenessValue(LPDWORD lpValue);
	HRESULT STDCALL ChangeUniquenessValue(Void);
	
	/*** Moved Texture7 methods here ***/
	HRESULT STDCALL SetPriority(DWORD dwPriority);
	HRESULT STDCALL GetPriority(LPDWORD lpdwPriority);
	HRESULT STDCALL SetLOD(DWORD dwMaxLOD);
	HRESULT STDCALL GetLOD(LPDWORD lpdwMaxLOD);

	//////////////////////////////////////////////////////////////////////////

#if DDRAW_PROXY
	LPDIRECTDRAWSURFACE7 FAR getOriginalInterface() {return m_iddrawSurface7;}
#else
	enum ImageFormat
	{
		ImageBMP,
		ImageDDS,
	};

	static const ImageFormat DefaultImageFormat = ImageBMP;

	Bool acquireAccess();
	Bool releaseAccess();

	Bool isPrimarySurface() const;
	Bool isBackbufferSurface() const;
	Bool isOffscreenSurface() const;
	Bool isPalettized() const;

	LPDDPIXELFORMAT getPixelFormat();
	const LPDDPIXELFORMAT getPixelFormat() const;

	Int32u getWidth() const;
	Int32u getHeight() const;
	Int32u getBpp() const;
	Int32u getSizeInBytes() const;

	Int32u getBackbufferCount() const;

	Bool hasFlags(DWORD dwFlags) const;
	Bool hasCaps(DWORD dwCaps) const;

	Bool hasPixelsChanged() const; // pixels has been changes due to blitting or locking
	HRESULT getInitResult() const { return m_initResult; }
	void DDrawEmuTestDetachPixels() { m_ddSurfaceDesc2.lpSurface = NULL; }

	DWORD getColorMask() const;
	BOOL unpackColor(DWORD dwColor, Int32f& r, Int32f& g, Int32f& b, Int32f& a) const;

	LPDDCOLORKEY getColorKey(DWORD dwFlags);
	BOOL setColorKey(DWORD dwFlags, LPDDCOLORKEY lpDDColorKey);

	Bool saveToFile(const Char* fileName, ImageFormat imageFormat = DefaultImageFormat, const Char* fileNamePrefix = NULL, const Char* fileNameSuffix = NULL);
	
	BOOL isSurfaceLocked() const;
	BOOL updateSurfaceRegion(const LPRECT lpRect, const LPVOID lpSurface);
	LPVOID lockSurfaceRegion(const LPRECT lpRect, DWORD dwFlags);
	BOOL unlockSurfaceRegion(const LPRECT lpRect);

	struct Framebuffer;
	Framebuffer* getCurrentFramebuffer();
	const Framebuffer* getCurrentFramebuffer() const;

	Bool createFramebuffer();
	Bool validateFramebuffer();
	Bool validateSystemMemory(); // used to update Bitmap, in Lock and GetDC calls
	Bool validateVideoMemory();

	void renderFrameIfPrimary();

	HRESULT renderSurface(LPRECT lpDestRect, LPDIRECTDRAWSURFACE7 lpDDSrcSurface, LPRECT lpSrcRect, DWORD dwFlags, LPDDBLTFX lpDDBltFx);
	HRESULT renderToFramebuffer(Int32u framebufferId);

#if DDRAW_DIRECT3D && !DDRAW_OPENGL
	Bool createD3D9Resources();
	void destroyD3D9Resources();
	Bool uploadD3D9TextureTo(IDirect3DTexture9* targetTexture, const LPDDCOLORKEY lpSrcColorKey, Bool bPreserveAlpha, Bool bPreserveIndex);
	Bool downloadD3D9Texture(Bool bPreserveAlpha, Bool bPreserveIndex);
	Bool drawD3D9Blit(CDirectDrawSurface7* sourceSurface, IDirect3DTexture9* sourceTexture, const RECT& rSrcRect, const RECT& rDestRect, const RECT* lpClipRects, DWORD dwClipRectCount, Bool bSrcKey);
	Bool drawD3D9ColorFill(const RECT& rDestRect, DWORD color);
	Bool presentD3D9();
#endif // DDRAW_DIRECT3D

#endif // DDRAW_PROXY

	HRESULT initializeInternal(LPDIRECTDRAW lpDD, LPDDSURFACEDESC2 lpDDSurfaceDesc2);
	CDirectDrawSurface7* getInterfacePointer();
	static CDirectDrawSurface7* interfaceCast(LPDIRECTDRAWSURFACE7 lpDDSurface);

	DDrawDeclarePointerTables(LPDIRECTDRAWSURFACE7);

private:

#if DDRAW_PROXY
	LPDIRECTDRAWSURFACE7 FAR m_iddrawSurface7;
#else
	enum SurfaceBlitFlags
	{
		FlagIndexMode	= (1 << 0),
		FlagColorMode	= (1 << 1),

		FlagSrcKey	= (1 << 2),
		FlagDestKey	= (1 << 3),

		FlagIndexSrcKeyMode		= (FlagIndexMode | FlagSrcKey),
		FlagIndexDestKeyMode	= (FlagIndexMode | FlagDestKey),
		FlagColorSrcKeyMode		= (FlagColorMode | FlagSrcKey),
		FlagColorDestKeyMode	= (FlagColorMode | FlagDestKey),
	};

	CDirectDraw7* m_directDraw;
	CDirectDrawPalette* m_palette;
	CDirectDrawClipper* m_clipper;
	CDirectDrawSurface1* m_wrapperSurface1;
	CDirectDrawSurface2* m_wrapperSurface2;
	CDirectDrawSurface3* m_wrapperSurface3;
	CDirectDrawSurface4* m_wrapperSurface4;
	CDirectDrawSurface7* m_backbuffer;
	CDirectDrawSurface7* m_backbufferPrevious;
	Bool m_beingDestroyed;
	HRESULT m_initResult;
	Bool m_ownsBackbuffers;
	CDirectDrawSurface7* m_flippingChain;

	struct ListEntry
	{
		CDirectDrawSurface7* previous;
		CDirectDrawSurface7* next;
	} m_listEntry;

	struct Framebuffer
	{
		HDC hDC;
		HBITMAP hBitmap;
		HBITMAP hOriginalBitmap;

	#if DDRAW_OPENGL
		GLuint glTextureId;
		GLenum glTextureFormat;
		GLenum glTextureInternalFormat;
		GLenum glTextureType;
		GLuint glFramebufferId;
		GLuint glRenderbufferId;

	#if DDRAW_GL_USE_PIXEL_BUFFER
		GLuint glPixelbufferId;
	#endif // DDRAW_GL_USE_PIXEL_BUFFER

	#elif DDRAW_DIRECT3D
		IDirect3DTexture9* lpTexture;
		IDirect3DTexture9* lpUploadTexture;
		IDirect3DSurface9* lpRenderTarget;
		IDirect3DSurface9* lpStagingSurface;
	#endif // DDRAW_OPENGL

		volatile BOOL bRefreshSystemMemory; // see validatePixelsInSystemMemory()
		volatile BOOL bRefreshVideoMemory;
	} m_framebuffer;

	struct AccessLock
	{
		CRITICAL_SECTION csLockGuard;
		volatile LONG lLockCounter;
		volatile DWORD dwLockOwner;
	} m_accessLock;

	DDSURFACEDESC2 m_ddSurfaceDesc2;
	volatile DWORD m_dwUniquenessValue;
	mutable volatile DWORD m_dwLastUniquenessValue;

	DWORD m_dwPriority;
	DWORD m_dwMaxLOD;

	struct LockInfo
	{
		volatile BOOL bIsLocked;
		RECT rRegion;
		LPRECT lpRegion; // pointer to original (passed into Lock method)
		LPVOID lpSurface;
		DWORD dwSize;
		DWORD dwFlags;

		#if DDRAW_OPENGL && DDRAW_GL_USE_PIXEL_BUFFER
			GLenum glPboTarget;
			GLenum glPboUsage;
			GLenum glPboAccess;
		#endif // DDRAW_OPENGL
	} m_lockInfo;

	struct PrivateData
	{
		PrivateData* nextEntry;

		GUID guidTag;
		LPVOID lpData;
		DWORD dwSize;
		DWORD dwFlags;
	};

	PrivateData* m_privateData;

#endif // DDRAW_PROXY

	CDDrawBaseClass* m_parentObject;

	friend class CDirectDraw7;
	friend class CDirectDrawSurface1;
	friend class CDirectDrawSurface2;
	friend class CDirectDrawSurface3;
	friend class CDirectDrawSurface4;
};

