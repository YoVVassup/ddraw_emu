#pragma once

#include <ddraw/iddraw_base.hpp>
#include <dxemu/dxemu_interface_wrapper.hpp>

#if DDRAW_OPENGL
	class GLRenderContext;
#endif // DDRAW_OPENGL

// http://msdn.microsoft.com/en-us/library/windows/desktop/gg426132%28v=vs.85%29.aspx

//////////////////////////////////////////////////////////////////////////

class CDirectDrawClipper;
class CDirectDrawPalette;
class CDirectDrawSurface7;

class CDirectDraw7 : DDrawIntefaceInheritance2(DirectDraw7)
{
public:
#if DDRAW_PROXY
	CDirectDraw7(LPDIRECTDRAW7 lpDirectDraw, CDDrawBaseClass* parentObject = NULL);
#else
	CDirectDraw7(CDDrawBaseClass* parentObject = NULL);
#endif // DDRAW_PROXY

	virtual ~CDirectDraw7(Void);

	//////////////////////////////////////////////////////////////////////////

	HRESULT STDCALL QueryInterface(REFIID riid, LPVOID FAR * ppvObject);
	ULONG STDCALL AddRef(Void);
	ULONG STDCALL Release(Void);
 
	HRESULT STDCALL Compact(Void);
	HRESULT STDCALL CreateClipper(DWORD dwFlags, LPDIRECTDRAWCLIPPER FAR *lplpDDClipper, IUnknown FAR *pUnkOuter);
	HRESULT STDCALL CreatePalette(DWORD dwFlags, LPPALETTEENTRY lpDDColorArray, LPDIRECTDRAWPALETTE FAR *lplpDDPalette, IUnknown FAR *pUnkOuter);
	HRESULT STDCALL CreateSurface(LPDDSURFACEDESC2 lpDDSurfaceDesc2, LPDIRECTDRAWSURFACE7 FAR *lplpDDSurface, IUnknown FAR *pUnkOuter);
	HRESULT STDCALL DuplicateSurface(LPDIRECTDRAWSURFACE7 lpDDSurface, LPDIRECTDRAWSURFACE7 FAR *lplpDupDDSurface);
	HRESULT STDCALL EnumDisplayModes(DWORD dwFlags, LPDDSURFACEDESC2 lpDDSurfaceDesc2, LPVOID lpContext, LPDDENUMMODESCALLBACK2 lpEnumModesCallback);
	HRESULT STDCALL EnumSurfaces(DWORD dwFlags, LPDDSURFACEDESC2 lpDDSurfaceDesc2, LPVOID lpContext, LPDDENUMSURFACESCALLBACK7 lpEnumSurfacesCallback);
	HRESULT STDCALL FlipToGDISurface(Void);
	HRESULT STDCALL GetCaps(LPDDCAPS lpDDDriverCaps, LPDDCAPS lpDDHELCaps);
	HRESULT STDCALL GetDisplayMode(LPDDSURFACEDESC2 lpDDSurfaceDesc2);
	HRESULT STDCALL GetFourCCCodes(LPDWORD lpNumCodes, LPDWORD lpCodes);
	HRESULT STDCALL GetGDISurface(LPDIRECTDRAWSURFACE7 FAR *lplpGDIDDSSurface);
	HRESULT STDCALL GetMonitorFrequency(LPDWORD lpdwFrequency);
	HRESULT STDCALL GetScanLine(LPDWORD lpdwScanLine);
	HRESULT STDCALL GetVerticalBlankStatus(LPBOOL lpbIsInVB);
	HRESULT STDCALL Initialize(GUID FAR *lpGUID);
	HRESULT STDCALL RestoreDisplayMode(Void);
	HRESULT STDCALL SetCooperativeLevel(HWND hWnd, DWORD dwFlags);
	HRESULT STDCALL SetDisplayMode(DWORD dwWidth, DWORD dwHeight, DWORD dwBPP, DWORD dwRefreshRate, DWORD dwFlags);
	HRESULT STDCALL WaitForVerticalBlank(DWORD dwFlags, HANDLE hEvent);

	/*** Added in the v2 interface ***/
	HRESULT STDCALL GetAvailableVidMem(LPDDSCAPS2 lpDDSCaps2, LPDWORD lpdwTotal, LPDWORD lpdwFree);

	/*** Added in the V4 Interface ***/
	HRESULT STDCALL GetSurfaceFromDC(HDC hDC, LPDIRECTDRAWSURFACE7 *lplpDDSurface);
	HRESULT STDCALL RestoreAllSurfaces(Void);
	HRESULT STDCALL TestCooperativeLevel(Void);
	HRESULT STDCALL GetDeviceIdentifier(LPDDDEVICEIDENTIFIER2 lpdddi, DWORD dwFlags);
	HRESULT STDCALL StartModeTest(LPSIZE lpModesToTest, DWORD dwNumEntries, DWORD dwFlags);
	HRESULT STDCALL EvaluateMode(DWORD dwFlags, DWORD *pSecondsUntilTimeout);

	//////////////////////////////////////////////////////////////////////////


#if DDRAW_PROXY
	LPDIRECTDRAW7 FAR getOriginalInterface() {return m_iddraw7;}
#else
	static const Int32u DefaultWindowCoord = (1 << 31);

	static CDirectDraw7* getCurrentInstance();
	Bool isDestroying() const { return m_destroying; }

	Bool insertSurfaceToList(CDirectDrawSurface7* surface);
	Bool removeSurfaceFromList(CDirectDrawSurface7* surface);
	void markSurfacesUsingPalette(CDirectDrawPalette* palette);

	Bool initializeWindow();
	Bool initializeRenderingDevice();
	Bool updateViewport();

	Bool isWindowedMode() const;
	Bool updateWindowCoords();
	Bool setWindowGeometry(INT iPosX, INT iPosY, DWORD dwWidth, DWORD dwHeight);
	Bool sendMsgWindowPos(INT iPosX, INT iPosY, DWORD dwWidth, DWORD dwHeight, DWORD dwFlags);

	Bool initializeDisplayMode();
	Bool changeDisplayMode(DWORD dwWidth, DWORD dwHeight, DWORD dwBPP, DWORD dwRefreshRate, DWORD dwFlags);
	Bool restartDisplayMode();
	Bool onDisplayModeChange(DWORD dwWidth, DWORD dwHeight, DWORD dwBPP, DWORD dwRefreshRate);
	
	Bool updateWindowStyles();
	Bool initializeRenderOverlay();
	Bool updateRenderOverlay();
	Bool updateWindowCaption();
	Bool setStatusBarText(Int32u partIndex, const Char* text);
	Bool setStatusBarParts();
	Bool setWindowTransparency(Int32u alpha);
	Bool setFrameRateLimit(Int32u maximumValue);

	static LRESULT CALLBACK mouseHookProcedure(INT nCode, WPARAM wParam, LPARAM lParam);
	static LRESULT CALLBACK windowProcedure(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam);
	static DWORD WINAPI renderProcedure(LPVOID lpThreadParameter);

	Bool acquireRenderDevice(Int32u deviceIndex = 0);
	Bool releaseRenderDevice();

	struct RenderDevice;
	RenderDevice& getRenderDevice(Int32u deviceIndex);

#if DDRAW_DIRECT3D && !DDRAW_OPENGL
	void destroySurfaceD3D9Resources();
	Bool recreateSurfaceD3D9Resources();
	Bool resetD3D9Device(RenderDevice& renderDevice);
	void updateD3D9PresentParams(RenderDevice& renderDevice);
#endif // DDRAW_DIRECT3D

	Bool renderFrame();

#if DDRAW_OPENGL
	DWORD getFramebufferPixel();
#endif

	void requestRedraw();

	static const Int32u PrimaryDeviceIndex = 1;

#if DDRAW_DIRECT3D
	LPDIRECT3DDEVICE9 getD3D9Device();

	Bool getD3D9PresentParams(DWORD* windowed, DWORD* width, DWORD* height, DWORD* refreshRate);
#endif

#endif // DDRAW_PROXY

	HRESULT initializeInternal(GUID FAR *lpGUID);
	CDirectDraw7* getInterfacePointer();
	static CDirectDraw7* interfaceCast(LPDIRECTDRAW7 lpDD);

#if DDRAW_PROXY
	CDirectDrawSurface7* allocateSurface(LPDIRECTDRAWSURFACE7 lpDDSurface);
#else
	CDirectDrawSurface7* allocateSurface(LPDDSURFACEDESC2 lpDDSurfaceDesc2, HRESULT* lpHResult = NULL);
	CDirectDrawPalette* allocatePalette(DWORD dwFlags, LPPALETTEENTRY lpDDColorArray);
	CDirectDrawClipper* allocateClipper();
#endif // DDRAW_PROXY

	static HRESULT STDCALL enumDisplayModesCallback(LPDDSURFACEDESC2 lpDDSurfaceDesc2, LPVOID lpContext);
	static HRESULT STDCALL enumSurfacesCallback(LPDIRECTDRAWSURFACE7 lpDDSurface, LPDDSURFACEDESC2 lpDDSurfaceDesc2, LPVOID lpContext);

private:
	struct EnumDisplayModesContext
	{
		CDDrawBaseClass* sender;
		LPDDENUMMODESCALLBACK2 lpEnumDisplayModesCallback;
		LPVOID lpContext;
	};

	struct EnumSurfacesContext
	{
		CDDrawBaseClass* sender;
		LPDDENUMSURFACESCALLBACK7 lpEnumSurfacesCallback;
		LPVOID lpContext;
	};

private:
#if DDRAW_PROXY
	LPDIRECTDRAW7 FAR m_iddraw7;
#else
	struct WindowInfo
	{
		BOOL bInitialized;
		UINT uExpectedMsg;
		HWND hWnd;
		HWND hRenderWnd;
		HDC hDC;
		BOOL bOverlayPositioned;
		RECT rOverlayRect; // last geometry applied to the overlay window
		BOOL bOverlayTopmost;
		BOOL bMinimized;
		BOOL bForceRedraw;
		WNDPROC wndProc; // original

		struct StatusBar
		{
			static const COLORREF BackColor = RGB(150, 170, 190);
			static const DWORD MaxParts = 8;
			static const DWORD DefaultParts[];
			
		#if !DDRAW_INGAME_RENDER
			HWND hWnd;
		#endif // DDRAW_INGAME_RENDER
			DWORD dwPartsPercent[MaxParts];
			DWORD dwPartsList[MaxParts];
			DWORD dwPartsCount;
		} statusBar;

		struct ProgressBar
		{
			static const COLORREF BarColor = RGB(220, 130, 40);
			static const DWORD StatusBarPart = 1;

		#if !DDRAW_INGAME_RENDER
			HWND hWnd;
		#endif // DDRAW_INGAME_RENDER
		} progressBar;

	#if !DDRAW_INGAME_RENDER
		HMENU hMenu;
	#endif // DDRAW_INGAME_RENDER
		HCURSOR hCursor;

		INT iPosX;
		INT iPosY;
		DWORD dwWidth;
		DWORD dwHeight;
		DWORD dwStyle;
		DWORD dwStyleEx;
		DWORD dwClassStyle;
		CHAR szCaption[1024];
		POINT pCenterPos;

		DWORD dwCoopLevelFlags;

		struct CursorInfo
		{
			FLOAT fPosX;
			FLOAT fPosY;
			FLOAT fInitialVelX;
			FLOAT fInitialVelY;
			FLOAT fCurrentVelX;
			FLOAT fCurrentVelY;
		} cursor;

		struct BackbufferInfo
		{
			INT iAdjX;
			INT iAdjY;
			DWORD dwWidth;
			DWORD dwHeight;
		} backbuffer;

	} m_window;

	struct DisplayInfo
	{
		DWORD dwInitialWidth;
		DWORD dwInitialHeight;
		DWORD dwInitialBpp;
		DWORD dwInitialRefreshRate;
		DDPIXELFORMAT ddInitialPixelFormat;

		DWORD dwCurrentWidth;
		DWORD dwCurrentHeight;
		DWORD dwCurrentBpp;
		DWORD dwCurrentRefreshRate;
		DDPIXELFORMAT ddCurrentPixelFormat;
	} m_display;

	struct RenderInfo
	{
		HANDLE hThread;
		DWORD dwThreadId;
		CDirectDraw7* directDraw;
		volatile Bool terminated;

		struct FrameRateInfo
		{
			Int64u counterFrequency;
			Int64u counterDivisor;
			Int64u initialCounter;
			Int64u previousCounter;

			Int32u forcedValue; // FPS Limit
			Int32f currentValue;

			Int32u timePerFrame;
			Int32u totalCount;
			Int32u totalTime;
			Int32u sliceTime;

			Char currentString[64];
		} frameRate;
	} m_renderInfo; // for rendering thread

public:
	struct RenderDevice
	{
	public:
		static const Int32u PrimaryDeviceIndex = 1;
		friend class CDirectDraw7;
		friend class CDirectDrawSurface7;
	private:
		static const Int32u SecondaryDeviceCount = 0;

		static const Int32u ColorDepth = 32;
		static const Int32u DepthSize = 16;
		static const Int32u StencilSize = 0;

		BOOL bInitialized;
	#if DDRAW_OPENGL
		GLRenderContext* renderContext;
		CRITICAL_SECTION csLockGuard;
		volatile LONG lLockCounter;
		volatile DWORD dwOwnerThreadId;
	#elif DDRAW_DIRECT3D
		static HMODULE hD3DLibrary;
		static LPDIRECT3D9 lpD3D;
		LPDIRECT3DDEVICE9 lpD3DDevice;
		CRITICAL_SECTION csLockGuard;
		volatile LONG lLockCounter;
		volatile DWORD dwOwnerThreadId;
		D3DDISPLAYMODE d3dDisplayMode;
		D3DPRESENT_PARAMETERS d3dPresentParams;
		BOOL bTrippleBuffer;
		BOOL bMultisample;
	#endif // DDRAW_OPENGL
	} m_renderDeviceList[1];

private:

	struct SurfaceList
	{
		CRITICAL_SECTION csLockGuard;
		CDirectDrawSurface7* firstEntry;
		CDirectDrawSurface7* lastEntry;
	} m_surfaceList;

	CDirectDrawSurface7* m_primarySurface;
	Bool m_destroying;

	BOOL m_bHasDisplayMode;
	BOOL m_bHasCooperativeLevel;

	DDCAPS_DX7 m_ddDriverCaps;
	DDCAPS_DX7 m_ddHELCaps;

	static CDirectDraw7* m_instance;
	static WNDPROC s_originalWndProc;
		
#endif // DDRAW_PROXY

	CDDrawBaseClass* m_parentObject;
	/*volatile*/ Void* m_sourceAddress;

	friend class CDirectDraw1;
	friend class CDirectDraw2;
	friend class CDirectDraw4;

	friend class CDirectDrawSurface7;
};