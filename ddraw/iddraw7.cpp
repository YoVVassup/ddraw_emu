#include <ddraw/iddraw7.hpp>

#include <ddraw/iddraw1.hpp>
#include <ddraw/iddraw2.hpp>
#include <ddraw/iddraw4.hpp>

#include <ddraw/iddraw_surface1.hpp>
#include <ddraw/iddraw_surface2.hpp>
#include <ddraw/iddraw_surface3.hpp>
#include <ddraw/iddraw_surface4.hpp>
#include <ddraw/iddraw_surface7.hpp>

#include <ddraw/iddraw_palette.hpp>

#include <ddraw/iddraw_clipper.hpp>

#include <ddraw/gl_render_context.hpp>

#if DDRAW_DIRECT3D
#include <d3d9.h>
#endif // DDRAW_DIRECT3D

#include <resource.h>
#include <commctrl.h>

//////////////////////////////////////////////////////////////////////////

#define WM_DDRAW_BASE (WM_USER + 537)
#define WM_DDRAW_INIT (WM_DDRAW_BASE + 1)

#define IDC_MAIN_STATUS 159
#define IDC_PROGRESS_BAR 168

#define WM_DDRAW_ID UINT_PTR("DDRAW")

//////////////////////////////////////////////////////////////////////////

#if DDRAW_PROXY

#else
	const DWORD CDirectDraw7::WindowInfo::StatusBar::DefaultParts[] = {50, 30, 20};
	
	#if DDRAW_OPENGL

	#elif DDRAW_DIRECT3D
		HMODULE CDirectDraw7::RenderDevice::hD3DLibrary = NULL;
		LPDIRECT3D9 CDirectDraw7::RenderDevice::lpD3D = NULL;
	#endif // DDRAW_DIRECT3D

		CDirectDraw7* CDirectDraw7::m_instance = NULL;
		WNDPROC CDirectDraw7::s_originalWndProc = NULL;
#endif // DDRAW_PROXY

//////////////////////////////////////////////////////////////////////////

#if DDRAW_PROXY
CDirectDraw7::CDirectDraw7(LPDIRECTDRAW7 lpDirectDraw, CDDrawBaseClass* parentObject)
#else
CDirectDraw7::CDirectDraw7(CDDrawBaseClass* parentObject)
#endif // DDRAW_PROXY
{
	DDrawInterfaceConstructorProlog(IDirectDraw7);

#if DDRAW_PROXY
	m_iddraw7 = lpDirectDraw;
	m_parentObject = parentObject;
#else

	assert(m_instance == NULL); // Only one instance per process is allowed
	m_instance = this;

	m_parentObject = parentObject;

	Utils::eraseMemory(&m_window, sizeof(m_window));
	Utils::eraseMemory(&m_display, sizeof(m_display));
	Utils::eraseMemory(&m_renderInfo, sizeof(m_renderInfo));
	Utils::eraseMemory(&m_renderDeviceList, sizeof(m_renderDeviceList));

	for (Int32u i = 0; i < GetArrayLength(m_renderDeviceList); i++)
	{
		RenderDevice& renderDevice = m_renderDeviceList[i];
		InitMutex(&renderDevice.csLockGuard);
	}

	m_bHasDisplayMode = FALSE;
	m_bHasCooperativeLevel = FALSE;

	Utils::eraseMemory(&m_ddDriverCaps, sizeof(m_ddDriverCaps));
	Utils::eraseMemory(&m_ddHELCaps, sizeof(m_ddHELCaps));

	Utils::eraseMemory(&m_surfaceList, sizeof(m_surfaceList));
	InitMutex(&m_surfaceList.csLockGuard);

	m_primarySurface = NULL;
	m_destroying = FALSE;

	initializeInternal(NULL);
#endif // DDRAW_PROXY
}

CDirectDraw7::~CDirectDraw7(Void)
{
	DDrawDebugLog("~CDirectDraw7 entry this=%p", this);
#if !DDRAW_PROXY
	m_destroying = TRUE;
#endif // !DDRAW_PROXY
	DDrawTypeIDestructorProlog(IDirectDraw7);

#if DDRAW_PROXY

#else

	DDrawDebugLog("~CDirectDraw7 destroy surfaces");
	// destroy all existing surfaces
	LockMutex(&m_surfaceList.csLockGuard);

		CDirectDrawSurface7* surface = m_surfaceList.firstEntry;
	while (surface != NULL)
	{
		CDirectDrawSurface7* next = surface->m_listEntry.next;

		if (!surface->m_beingDestroyed)
			delete surface;

		surface = next;
	}

	UnlockMutex(&m_surfaceList.csLockGuard);
	DeleteMutex(&m_surfaceList.csLockGuard);

	DDrawDebugLog("~CDirectDraw7 render device");
	// destroy render device
	#if DDRAW_OPENGL

		for (Int32u i = 0; i < GetArrayLength(m_renderDeviceList); i++)
		{
			RenderDevice& renderDevice = m_renderDeviceList[i];

			LockMutex(&renderDevice.csLockGuard);

			delete renderDevice.renderContext;

			UnlockMutex(&renderDevice.csLockGuard);
			DeleteMutex(&renderDevice.csLockGuard);
		}

	#elif DDRAW_DIRECT3D
		for (Int32u i = 0; i < GetArrayLength(m_renderDeviceList); i++)
		{
			RenderDevice& renderDevice = m_renderDeviceList[i];
			if (renderDevice.lpD3DDevice != NULL)
			{
				renderDevice.lpD3DDevice->Release();
				renderDevice.lpD3DDevice = NULL;
			}
			renderDevice.bInitialized = FALSE;
			DeleteMutex(&renderDevice.csLockGuard);
		}
	#endif // DDRAW_DIRECT3D

	DDrawDebugLog("~CDirectDraw7 release dc");
	if (m_window.hRenderWnd != NULL && ::IsWindow(m_window.hRenderWnd))
	{
		::ReleaseDC(m_window.hRenderWnd, m_window.hDC);
		::DestroyWindow(m_window.hRenderWnd);
	}
	m_window.hDC = NULL;
	m_window.hRenderWnd = NULL;

	if (m_window.hWnd != NULL && ::IsWindow(m_window.hWnd))
	{
		HANDLE hProp = ::GetPropA(m_window.hWnd, "DxEmuOriginalWndProc");
		if (hProp != NULL)
		{
			WNDPROC original = reinterpret_cast<WNDPROC>(hProp);
			if (original == NULL)
				original = m_window.wndProc;
			if (original != NULL)
			{
				::SetWindowLongPtr(m_window.hWnd, GWL_WNDPROC, reinterpret_cast<LONG_PTR>(original));
				DDrawWinCheckError();
			}
			::RemovePropA(m_window.hWnd, "DxEmuOriginalWndProc");
		}
		else if (m_window.wndProc != NULL)
		{
			::SetWindowLongPtr(m_window.hWnd, GWL_WNDPROC, reinterpret_cast<LONG_PTR>(m_window.wndProc));
			DDrawWinCheckError();
		}
	}
	if (m_parentObject != NULL)
	{
		m_parentObject->onDirectDrawDestroyed();
	}

	DDrawDebugLog("~CDirectDraw7 clearing instance");
	m_instance = NULL;
	DDrawDebugLog("~CDirectDraw7 instance cleared");

	DDrawDebugLog("~CDirectDraw7 instance cleared2");

#endif // DDRAW_PROXY
}

HRESULT CDirectDraw7::initializeInternal(GUID FAR *lpGUID)
{
	HRESULT hResult;

#if DDRAW_PROXY
	hResult = DDERR_UNSUPPORTED;
#else

	m_ddDriverCaps.dwSize = sizeof(m_ddDriverCaps);
	//m_ddDriverCaps.dwCaps = 0x95C07FC1;
	m_ddDriverCaps.dwCaps = DDSCAPS_OVERLAY | DDSCAPS_OFFSCREENPLAIN;
	m_ddDriverCaps.dwCaps |= DDSCAPS_VIDEOMEMORY | /*DDSCAPS_3DDEVICE |*/ DDSCAPS_TEXTURE | DDSCAPS_SYSTEMMEMORY | DDSCAPS_PRIMARYSURFACE | DDSCAPS_PALETTE;
	m_ddDriverCaps.dwCaps |= DDSCAPS_MIPMAP;
	m_ddDriverCaps.dwCaps |= DDSCAPS_OPTIMIZED | DDSCAPS_LOCALVIDMEM | DDSCAPS_ALLOCONLOAD;

	m_ddHELCaps.dwSize = sizeof(m_ddHELCaps);

	initializeDisplayMode();
	setFrameRateLimit(100);

	WindowInfo::StatusBar& statusBar = m_window.statusBar;
	for (statusBar.dwPartsCount = 0; statusBar.dwPartsCount < GetArrayLength(WindowInfo::StatusBar::DefaultParts); statusBar.dwPartsCount++)
		statusBar.dwPartsPercent[statusBar.dwPartsCount] = WindowInfo::StatusBar::DefaultParts[statusBar.dwPartsCount];

	hResult = DD_OK;
#endif // DDRAW_PROXY

	return hResult;
}

CDirectDraw7* CDirectDraw7::getInterfacePointer()
{
	return ((m_parentObject != NULL) ? static_cast<CDirectDraw7*>(m_parentObject) : this);
}

CDirectDraw7* CDirectDraw7::interfaceCast(LPDIRECTDRAW7 lpDD)
{
	CDirectDraw7* directDraw = NULL;
	//CDDrawBaseClass* baseClass = dynamic_cast<CDDrawBaseClass*>(lpDD);
	CDDrawBaseClass* baseClass = static_cast<CDDrawBaseClass*>(static_cast<CDirectDraw7*>(lpDD));

	if (baseClass != NULL)
	{
		switch (baseClass->getInterfaceType())
		{
			case DxEmu::TypeIDirectDraw1:
			{
				directDraw = reinterpret_cast<CDirectDraw1*>(lpDD)->getChildObject();
				break;
			}
			case DxEmu::TypeIDirectDraw2:
			{
				directDraw = reinterpret_cast<CDirectDraw2*>(lpDD)->getChildObject();
				break;
			}
			case DxEmu::TypeIDirectDraw4:
			{
				directDraw = reinterpret_cast<CDirectDraw4*>(lpDD)->getChildObject();
				break;
			}
			case DxEmu::TypeIDirectDraw7:
			{
				directDraw = reinterpret_cast<CDirectDraw7*>(lpDD);
				break;
			}
		}
	}

	return directDraw;
}

HRESULT STDCALL CDirectDraw7::QueryInterface(REFIID riid, LPVOID FAR * ppvObject)
{
	DDrawMethodProlog(riid, ppvObject);
	
	DxEmu::InterfaceType interfaceType = DxEmu::guidToInterfaceType(DxEmu::ModuleDirectDraw, riid);
	DDrawDebugLog("Requesting interface: %s", DxEmu::interfaceTypeToString(interfaceType));

	LPGUID lpInterface = const_cast<const LPGUID>(&riid);
	DDrawDebugLogObject(lpInterface);

	Bool isDirectDraw;
	if ((interfaceType >= DxEmu::TypeIDirectDraw1) && (interfaceType <= DxEmu::TypeIDirectDraw4))
	{
		lpInterface = const_cast<const LPGUID>(&IID_IDirectDraw7);
		isDirectDraw = True;
	}
	else if (interfaceType == DxEmu::TypeIDirectDraw7)
	{
		isDirectDraw = True;
	} else isDirectDraw = False;

	HRESULT hResult;

#if DDRAW_PROXY
	hResult = DDrawCallMethod(QueryInterface)(*lpInterface, ppvObject); 

	if ((isDirectDraw) && (hResult == NOERROR))
	{
		CDirectDraw7* directDraw = getInterfacePointer();
		*ppvObject = reinterpret_cast<LPDIRECTDRAW7>(directDraw);

		//DDrawDebugLog("output: %p-%p-%p", directDraw, *ppvObject, reinterpret_cast<LPDIRECTDRAW7>(directDraw));
	}
#else
	if (ppvObject != NULL)
	{
		*ppvObject = NULL;
		if (isDirectDraw)
		{
			hResult = DD_OK;

			switch (interfaceType)
			{
				case DxEmu::TypeIDirectDraw1:
				{
					if ((m_parentObject != NULL) && (m_parentObject->getInterfaceType() == interfaceType))
						*ppvObject = m_parentObject;
					else *ppvObject = new CDirectDraw1(this);
					increaseReference();
					break;
				}
				case DxEmu::TypeIDirectDraw2:
				{
					if ((m_parentObject != NULL) && (m_parentObject->getInterfaceType() == interfaceType))
						*ppvObject = m_parentObject;
					else *ppvObject = new CDirectDraw2(this);
					increaseReference();
					break;
				}
				case DxEmu::TypeIDirectDraw4:
				{
					if ((m_parentObject != NULL) && (m_parentObject->getInterfaceType() == interfaceType))
						*ppvObject = m_parentObject;
					else *ppvObject = new CDirectDraw4(this);
					increaseReference();
					break;
				}
				case DxEmu::TypeIDirectDraw7:
				{
					*ppvObject = this;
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

#endif // DDRAW_PROXY

	DDrawMethodEpilog(hResult);
}

ULONG STDCALL CDirectDraw7::AddRef(Void)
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

ULONG STDCALL CDirectDraw7::Release(Void)
{
	DDrawMethodProlog(0);
	
	ULONG lResult;

#if DDRAW_PROXY
	lResult = DDrawCallMethod(Release)();

	if (lResult == 0) 
	{
		m_iddraw7 = NULL;		
		delete getInterfacePointer();
	}
#else
	lResult = decreaseReference();
#endif // DDRAW_PROXY

	DDrawMethodEpilog(lResult);
}

HRESULT STDCALL CDirectDraw7::Compact(Void)
{
	DDrawMethodProlog(0);

	HRESULT hResult;

#if DDRAW_PROXY
	hResult = DDrawCallMethod(Compact)();
#else
	hResult = DDERR_UNSUPPORTED;
#endif // DDRAW_PROXY

	DDrawMethodEpilog(hResult);
}

HRESULT STDCALL CDirectDraw7::CreateClipper(DWORD dwFlags, LPDIRECTDRAWCLIPPER FAR *lplpDDClipper, IUnknown FAR *pUnkOuter)
{
	DDrawMethodProlog(dwFlags, lplpDDClipper, pUnkOuter);

	HRESULT hResult;

#if DDRAW_PROXY
	hResult = DDrawCallMethod(CreateClipper)(dwFlags, lplpDDClipper, pUnkOuter);
#else

	if (lplpDDClipper != NULL)
	{
		CDirectDrawClipper* clipper = allocateClipper();
		*lplpDDClipper = reinterpret_cast<LPDIRECTDRAWCLIPPER>(clipper);

		hResult = DD_OK;
	} else hResult = DDERR_INVALIDPARAMS;
	
#endif // DDRAW_PROXY

	DDrawMethodEpilog(hResult);
}

HRESULT STDCALL CDirectDraw7::CreatePalette(DWORD dwFlags, LPPALETTEENTRY lpDDColorArray, LPDIRECTDRAWPALETTE FAR *lplpDDPalette, IUnknown FAR *pUnkOuter)
{
	DDrawMethodProlog(dwFlags, lpDDColorArray, lplpDDPalette, pUnkOuter);

	DDrawDebugLogFlags(FlagsPaletteCaps, dwFlags);

	HRESULT hResult;

#if DDRAW_PROXY
	LPDIRECTDRAWPALETTE lpDDPalette = NULL;

	hResult = DDrawCallMethod(CreatePalette)(dwFlags, lpDDColorArray, &lpDDPalette, pUnkOuter);

	CDirectDrawPalette* palette = new CDirectDrawPalette(lpDDPalette);
	*lplpDDPalette = palette;

	CDirectDrawPalette::insertPointer(palette, lpDDPalette);
#else

	if (lplpDDPalette != NULL)
	{
		CDirectDrawPalette* palette = allocatePalette(dwFlags, lpDDColorArray);
		*lplpDDPalette = reinterpret_cast<LPDIRECTDRAWPALETTE>(palette);

		hResult = DD_OK;
	} else hResult = DDERR_INVALIDPARAMS;

#endif // DDRAW_PROXY

	DDrawMethodEpilog(hResult);
}

HRESULT STDCALL CDirectDraw7::CreateSurface(LPDDSURFACEDESC2 lpDDSurfaceDesc2, LPDIRECTDRAWSURFACE7 FAR *lplpDDSurface, IUnknown FAR *pUnkOuter)
{
	DDrawMethodProlog(lpDDSurfaceDesc2, lplpDDSurface, pUnkOuter);
	DDrawPrepareSurfaceDesc2(lpDDSurfaceDesc2);

	DDrawDebugLogObject(lpDDSurfaceDesc2);

	HRESULT hResult;

#if DDRAW_PROXY
	if ((lpDDSurfaceDesc2->ddsCaps.dwCaps & (DDSCAPS_ALLOCONLOAD | DDSCAPS_TEXTURE)) == (DDSCAPS_ALLOCONLOAD | DDSCAPS_TEXTURE))
	{
		DDrawDebugLog("Fixing palette?");
		lpDDSurfaceDesc2->dwFlags |= DDSD_CKSRCBLT;
		lpDDSurfaceDesc2->ddckCKSrcBlt.dwColorSpaceLowValue = 0x000000;
		lpDDSurfaceDesc2->ddckCKSrcBlt.dwColorSpaceHighValue = 0x000000;
	}

	// create ddraw surface
	LPDIRECTDRAWSURFACE7 FAR lpDDPrimarySurface = NULL;
	
	hResult = DDrawCallMethod(CreateSurface)(lpDDSurfaceDesc2, &lpDDPrimarySurface, pUnkOuter);
	
	// create surface
	CDirectDrawSurface7* primarySurface = allocateSurface(lpDDPrimarySurface);
	*lplpDDSurface = reinterpret_cast<LPDIRECTDRAWSURFACE7>(primarySurface->getInterfacePointer());
	
	// lpDDSurfaceDesc2->lpSurface = reinterpret_cast<LPVOID>(CDirectDrawSurface7::interfaceToClassPointer(reinterpret_cast<LPDIRECTDRAWSURFACE7>(lpDDSurfaceDesc2->lpSurface)));

	CDirectDrawSurface7::insertPointer(primarySurface->getInterfacePointer(), lpDDPrimarySurface);

	// create back surfaces
	for (Int32u i = 0; i < lpDDSurfaceDesc2->dwBackBufferCount; i++)
	{
		DDrawDebugLog("Creating backBuffer %d", i);

		LPDIRECTDRAWSURFACE7 FAR lpDDBackSurface = NULL;
		DDSCAPS2 ddSurfaceCaps = {0};

		ddSurfaceCaps.dwCaps = DDSCAPS_BACKBUFFER;

		lpDDPrimarySurface->GetAttachedSurface(&ddSurfaceCaps, &lpDDBackSurface);
		//hResult = lpDDBackSurface->GetSurfaceDesc(&ddSurfaceDesc2);
		//ddSurfaceDesc2.lpSurface = reinterpret_cast<LPVOID>(CDirectDrawSurface7::interfaceToClassPointer(reinterpret_cast<LPDIRECTDRAWSURFACE7>(ddSurfaceDesc2.lpSurface)));
		//hResult = lpDDBackSurface->SetSurfaceDesc(&ddSurfaceDesc2, 0);

		CDirectDrawSurface7* backSurface = allocateSurface(lpDDBackSurface);

		CDirectDrawSurface7::insertPointer(backSurface->getInterfacePointer(), lpDDBackSurface);
	}
#else

	if ((lpDDSurfaceDesc2 == NULL) || (lplpDDSurface == NULL))
	{
		hResult = DDERR_INVALIDPARAMS;
	}
	else if (lpDDSurfaceDesc2->dwSize != sizeof(DDSURFACEDESC2))
	{
		hResult = DDERR_INVALIDPARAMS;
	}
	else if (((lpDDSurfaceDesc2->dwFlags & DDSD_WIDTH) && (lpDDSurfaceDesc2->dwWidth == 0)) ||
		((lpDDSurfaceDesc2->dwFlags & DDSD_HEIGHT) && (lpDDSurfaceDesc2->dwHeight == 0)))
	{
		hResult = DDERR_INVALIDPARAMS;
	}
	else if ((lpDDSurfaceDesc2->dwFlags & DDSD_PIXELFORMAT) == DDSD_PIXELFORMAT &&
		(lpDDSurfaceDesc2->ddpfPixelFormat.dwRGBBitCount != 8) &&
		(lpDDSurfaceDesc2->ddpfPixelFormat.dwRGBBitCount != 16) &&
		(lpDDSurfaceDesc2->ddpfPixelFormat.dwRGBBitCount != 24) &&
		(lpDDSurfaceDesc2->ddpfPixelFormat.dwRGBBitCount != 32))
	{
		hResult = DDERR_INVALIDPIXELFORMAT;
	}
	else
	{
		initializeWindow();

		HRESULT surfaceResult = DDERR_OUTOFMEMORY;
		CDirectDrawSurface7* surface = allocateSurface(lpDDSurfaceDesc2, &surfaceResult);
		if (surface == NULL)
		{
			*lplpDDSurface = NULL;
			hResult = surfaceResult;
		}
		else
		{
			*lplpDDSurface = reinterpret_cast<LPDIRECTDRAWSURFACE7>(surface->getInterfacePointer());
			void** vt = *reinterpret_cast<void***>(*lplpDDSurface);
			DDrawDebugLog("CreateSurface returned surface=%p iface=%p vtbl=%p slot24=%p", surface, *lplpDDSurface, vt, vt[24]);

			if (surface->isPrimarySurface())
			{
				assert(m_primarySurface == NULL);
				m_primarySurface = surface;

			#if DDRAW_USE_RENDER_THREAD
				m_renderInfo.directDraw = this;
				m_renderInfo.terminated = False;
				m_renderInfo.hThread = ::CreateThread(NULL, 0, renderProcedure, &m_renderInfo, CREATE_SUSPENDED, &m_renderInfo.dwThreadId);
			
				::ResumeThread(m_renderInfo.hThread);
			#endif // DDRAW_USE_RENDER_THREAD
			}

			hResult = DD_OK;
		}
	}

#endif // DDRAW_PROXY

	DDrawFinishSurfaceDesc2(lpDDSurfaceDesc2);
	DDrawMethodEpilog(hResult);
}

HRESULT STDCALL CDirectDraw7::DuplicateSurface(LPDIRECTDRAWSURFACE7 lpDDSurface, LPDIRECTDRAWSURFACE7 FAR *lplpDupDDSurface)
{
	DDrawMethodProlog(lpDDSurface, lplpDupDDSurface);

	DDrawDebugLogObject(lpDDSurface);

	HRESULT hResult;

#if DDRAW_PROXY
	lpDDSurface = CDirectDrawSurface7::classToInterfacePointer(lpDDSurface);

	LPDIRECTDRAWSURFACE7 FAR lpDupDDSurface = NULL;
	
	hResult = DDrawCallMethod(DuplicateSurface)(lpDDSurface, &lpDupDDSurface);
	
	CDirectDrawSurface7* duplicatedSurface = allocateSurface(lpDupDDSurface);
	*lplpDupDDSurface = reinterpret_cast<LPDIRECTDRAWSURFACE7>(duplicatedSurface->getInterfacePointer());

	CDirectDrawSurface7::insertPointer(duplicatedSurface->getInterfacePointer(), lpDupDDSurface);
#else
	hResult = DDERR_UNSUPPORTED;
#endif // DDRAW_PROXY

	DDrawMethodEpilog(hResult);
}

HRESULT STDCALL CDirectDraw7::EnumDisplayModes(DWORD dwFlags, LPDDSURFACEDESC2 lpDDSurfaceDesc2, LPVOID lpContext, LPDDENUMMODESCALLBACK2 lpEnumModesCallback)
{
	DDrawMethodProlog(dwFlags, lpDDSurfaceDesc2, lpContext, lpEnumModesCallback);
	DDrawPrepareSurfaceDesc2(lpDDSurfaceDesc2);
	DDrawPrepareEnumDisplayModes(lpEnumModesCallback, lpContext);

	DDrawDebugLogFlags(FlagsEnumDisplayModes, dwFlags);
	DDrawDebugLogObject(lpDDSurfaceDesc2);

	HRESULT hResult;

#if DDRAW_PROXY
	hResult = DDrawCallMethod(EnumDisplayModes)(dwFlags, lpDDSurfaceDesc2, lpContext, lpEnumModesCallback);
#else

	if (lpEnumModesCallback != NULL)
	{
		const DWORD dwCurrentRefreshRate = m_display.dwCurrentRefreshRate;

		for (DWORD iModeNum = 0; iModeNum < 128; iModeNum++)
		{
			DEVMODE devMode = {0};
			devMode.dmSize = sizeof(devMode);
			devMode.dmFields = DM_PELSWIDTH | DM_PELSHEIGHT | DM_BITSPERPEL | DM_DISPLAYFREQUENCY;

			if (::EnumDisplaySettings(NULL, iModeNum, &devMode) == FALSE)
				break;

			if ((dwFlags & DDEDM_REFRESHRATES) != DDEDM_REFRESHRATES)
			{
				// Choose only frequencies that are same as current...
				if (devMode.dmDisplayFrequency != dwCurrentRefreshRate)
					continue;
			}

			DDSURFACEDESC2 ddSurfaceDesc2 = {0};
			ddSurfaceDesc2.dwSize = sizeof(ddSurfaceDesc2);
			ddSurfaceDesc2.dwFlags = (DDSD_WIDTH | DDSD_HEIGHT | DDSD_PIXELFORMAT | DDSD_REFRESHRATE);

			ddSurfaceDesc2.dwWidth = devMode.dmPelsWidth;
			ddSurfaceDesc2.dwHeight = devMode.dmPelsHeight;
			// Emulate 16-bit desktop (DDrawCompat-style): report 16bpp modes.
			devMode.dmBitsPerPel = 16;
			DirectDraw::fillPixelFormat(devMode.dmBitsPerPel, &ddSurfaceDesc2.ddpfPixelFormat);
			ddSurfaceDesc2.dwRefreshRate = devMode.dmDisplayFrequency;

			DDrawDebugLog("Sending enumerated display mode to host application...");
			
			LPDDSURFACEDESC2 lpDDSurfaceDesc2 = &ddSurfaceDesc2;
			DDrawDebugLogObject(lpDDSurfaceDesc2);

			if (lpEnumModesCallback(lpDDSurfaceDesc2, lpContext) != DDENUMRET_OK)
				break;
		}

		hResult = DD_OK;
	} else hResult = DDERR_INVALIDPARAMS;
	
#endif // DDRAW_PROXY

	DDrawFinishEnumDisplayModes(lpEnumModesCallback, lpContext);
	DDrawFinishSurfaceDesc2(lpDDSurfaceDesc2);
	DDrawMethodEpilog(hResult);
}

HRESULT STDCALL CDirectDraw7::EnumSurfaces(DWORD dwFlags, LPDDSURFACEDESC2 lpDDSurfaceDesc2, LPVOID lpContext, LPDDENUMSURFACESCALLBACK7 lpEnumSurfacesCallback)
{
	DDrawMethodProlog(dwFlags, lpDDSurfaceDesc2, lpContext, lpEnumSurfacesCallback);
	DDrawPrepareSurfaceDesc2(lpDDSurfaceDesc2);
	DDrawPrepareEnumSurfaces(lpEnumSurfacesCallback, lpContext);

	DDrawDebugLogObject(lpDDSurfaceDesc2);

	HRESULT hResult;

#if DDRAW_PROXY
	hResult = DDrawCallMethod(EnumSurfaces)(dwFlags, lpDDSurfaceDesc2, lpContext, lpEnumSurfacesCallback);
#else
	hResult = DDERR_UNSUPPORTED;
#endif // DDRAW_PROXY

	DDrawFinishEnumSurfaces(lpEnumSurfacesCallback, lpContext);
	DDrawFinishSurfaceDesc2(lpDDSurfaceDesc2);
	DDrawMethodEpilog(hResult);
}

HRESULT STDCALL CDirectDraw7::FlipToGDISurface(Void)
{
	DDrawMethodProlog(0);

	HRESULT hResult;

#if DDRAW_PROXY
	hResult = DDrawCallMethod(FlipToGDISurface)();
#else
	hResult = DDERR_UNSUPPORTED;
#endif // DDRAW_PROXY

	DDrawMethodEpilog(hResult);
}

HRESULT STDCALL CDirectDraw7::GetCaps(LPDDCAPS lpDDDriverCaps, LPDDCAPS lpDDHELCaps)
{
	DDrawMethodProlog(lpDDDriverCaps, lpDDHELCaps);

	HRESULT hResult;

#if DDRAW_PROXY
	hResult = DDrawCallMethod(GetCaps)(lpDDDriverCaps, lpDDHELCaps);
	//lpDDDriverCaps->dwCaps &= ~(DDSCAPS_3DDEVICE);
	lpDDDriverCaps->dwCaps = 0;
#else

	if (lpDDDriverCaps != NULL)
	{
		DxEmuSafeStructCopy(lpDDDriverCaps, &m_ddDriverCaps, dwSize);
	}

	if (lpDDHELCaps != NULL)
	{
		DxEmuSafeStructCopy(lpDDHELCaps, &m_ddHELCaps, dwSize);
	}

	hResult = DD_OK;
#endif // DDRAW_PROXY

	DDrawMethodEpilog(hResult);
}

HRESULT STDCALL CDirectDraw7::GetDisplayMode(LPDDSURFACEDESC2 lpDDSurfaceDesc2)
{
	DDrawMethodProlog(lpDDSurfaceDesc2);
	DDrawPrepareSurfaceDesc2(lpDDSurfaceDesc2);

	HRESULT hResult;

#if DDRAW_PROXY
	hResult = DDrawCallMethod(GetDisplayMode)(lpDDSurfaceDesc2);
	DDrawDebugLog("Output...");
	DDrawDebugLogObject(lpDDSurfaceDesc2);
#else

	if (lpDDSurfaceDesc2 != NULL)
	{
		Utils::eraseMemory(lpDDSurfaceDesc2, lpDDSurfaceDesc2->dwSize);

		lpDDSurfaceDesc2->dwFlags = (DDSD_WIDTH | DDSD_HEIGHT | DDSD_PITCH | DDSD_REFRESHRATE | DDSD_PIXELFORMAT);
		lpDDSurfaceDesc2->dwWidth = m_display.dwCurrentWidth;
		lpDDSurfaceDesc2->dwHeight = m_display.dwCurrentHeight;
		lpDDSurfaceDesc2->dwRefreshRate = m_display.dwCurrentRefreshRate;

		DirectDraw::fillPixelFormat(m_display.dwCurrentBpp, &lpDDSurfaceDesc2->ddpfPixelFormat);	

		lpDDSurfaceDesc2->lPitch = CalculatePitch(lpDDSurfaceDesc2->dwWidth, lpDDSurfaceDesc2->ddpfPixelFormat.dwRGBBitCount);

		DDrawDebugLog("Display Mode[Width = %d; Height = %d; Bpp = %d; Pitch = %d; Refresh = %d]",
			lpDDSurfaceDesc2->dwWidth, lpDDSurfaceDesc2->dwHeight, lpDDSurfaceDesc2->ddpfPixelFormat.dwRGBBitCount, lpDDSurfaceDesc2->lPitch, lpDDSurfaceDesc2->dwRefreshRate);

		hResult = DD_OK;
	} else hResult = DDERR_INVALIDPARAMS;

#endif // DDRAW_PROXY

	DDrawFinishSurfaceDesc2(lpDDSurfaceDesc2);
	DDrawMethodEpilog(hResult);
}

HRESULT STDCALL CDirectDraw7::GetFourCCCodes(LPDWORD lpNumCodes, LPDWORD lpCodes)
{
	DDrawMethodProlog(lpNumCodes, lpCodes);
	
	HRESULT hResult;

#if DDRAW_PROXY
	hResult = DDrawCallMethod(GetFourCCCodes)(lpNumCodes, lpCodes);
#else

	if (lpNumCodes != NULL)
	{
		*lpNumCodes = 0; // TODO:
		hResult = DD_OK;
	} else hResult = DDERR_INVALIDPARAMS;
	
#endif // DDRAW_PROXY

	DDrawMethodEpilog(hResult);
}

HRESULT STDCALL CDirectDraw7::GetGDISurface(LPDIRECTDRAWSURFACE7 FAR *lplpGDIDDSSurface)
{
	DDrawMethodProlog(lplpGDIDDSSurface);
	
	HRESULT hResult;

#if DDRAW_PROXY
	hResult = DDrawCallMethod(GetGDISurface)(lplpGDIDDSSurface);

	*lplpGDIDDSSurface = CDirectDrawSurface7::interfaceToClassPointer(*lplpGDIDDSSurface);
#else
	hResult = DDERR_UNSUPPORTED;
#endif // DDRAW_PROXY

	DDrawMethodEpilog(hResult);
}

HRESULT STDCALL CDirectDraw7::GetMonitorFrequency(LPDWORD lpdwFrequency)
{
	DDrawMethodProlog(lpdwFrequency);
	
	HRESULT hResult;

#if DDRAW_PROXY
	hResult = DDrawCallMethod(GetMonitorFrequency)(lpdwFrequency);
#else
	if (lpdwFrequency != NULL)
	{
		*lpdwFrequency = m_display.dwCurrentRefreshRate;
		hResult = DD_OK;
	} else hResult = DDERR_INVALIDPARAMS;
	
#endif // DDRAW_PROXY

	DDrawMethodEpilog(hResult);
}

HRESULT STDCALL CDirectDraw7::GetScanLine(LPDWORD lpdwScanLine)
{
	DDrawMethodProlog(lpdwScanLine);
	
	HRESULT hResult;

#if DDRAW_PROXY
	hResult = DDrawCallMethod(GetScanLine)(lpdwScanLine);
#else
	hResult = DDERR_UNSUPPORTED;
#endif // DDRAW_PROXY

	DDrawMethodEpilog(hResult);
}

HRESULT STDCALL CDirectDraw7::GetVerticalBlankStatus(LPBOOL lpbIsInVB)
{
	DDrawMethodProlog(lpbIsInVB);
	
	HRESULT hResult;

#if DDRAW_PROXY
	hResult = DDrawCallMethod(GetVerticalBlankStatus)(lpbIsInVB);
#else
	if (lpbIsInVB != NULL)
	{
		*lpbIsInVB = TRUE; // TODO:
		hResult = DD_OK;
	} else hResult = DDERR_INVALIDPARAMS;

#endif // DDRAW_PROXY

	DDrawMethodEpilog(hResult);
}

HRESULT STDCALL CDirectDraw7::Initialize(GUID FAR *lpGUID)
{
	DDrawMethodProlog(lpGUID);
	
	HRESULT hResult;

#if DDRAW_PROXY
	hResult = DDrawCallMethod(Initialize)(lpGUID);
#else
	hResult = initializeInternal(lpGUID);
#endif // DDRAW_PROXY

	DDrawMethodEpilog(hResult);
}

HRESULT STDCALL CDirectDraw7::RestoreDisplayMode(Void)
{
	DDrawMethodProlog(0);
	
	HRESULT hResult;

#if DDRAW_PROXY
	hResult = DDrawCallMethod(RestoreDisplayMode)();
#else

	restartDisplayMode();
	hResult = DD_OK;

#endif // DDRAW_PROXY

	DDrawMethodEpilog(hResult);
}

HRESULT STDCALL CDirectDraw7::SetCooperativeLevel(HWND hWnd, DWORD dwFlags)
{
	DDrawMethodProlog(hWnd, dwFlags);

	DDrawDebugLogObject(hWnd);
	DDrawDebugLogFlags(FlagsCoopLevel, dwFlags);

	HRESULT hResult;

#if DDRAW_PROXY
	hResult = DDrawCallMethod(SetCooperativeLevel)(hWnd, dwFlags); 
#else

	if (m_window.bInitialized == FALSE)
	{
		m_window.hWnd = hWnd;
		m_window.dwCoopLevelFlags = dwFlags;
		hResult = DD_OK;
	} else hResult = DDERR_INVALIDPARAMS;
	
#endif // DDRAW_PROXY

	DDrawMethodEpilog(hResult);
}

HRESULT STDCALL CDirectDraw7::SetDisplayMode(DWORD dwWidth, DWORD dwHeight, DWORD dwBPP, DWORD dwRefreshRate, DWORD dwFlags)
{
	DDrawMethodProlog(dwWidth, dwHeight, dwBPP, dwRefreshRate, dwFlags);

	HRESULT hResult;

#if DDRAW_PROXY
	hResult = DDrawCallMethod(SetDisplayMode)(dwWidth, dwHeight, dwBPP, dwRefreshRate, dwFlags);
#else
	changeDisplayMode(dwWidth, dwHeight, dwBPP, dwRefreshRate, dwFlags);
	hResult = DD_OK;
#endif // DDRAW_PROXY

	DDrawMethodEpilog(hResult);
}

HRESULT STDCALL CDirectDraw7::WaitForVerticalBlank(DWORD dwFlags, HANDLE hEvent)
{
	DDrawMethodProlog(dwFlags, hEvent);
	
	HRESULT hResult;

#if DDRAW_PROXY
	hResult = DDrawCallMethod(WaitForVerticalBlank)(dwFlags, hEvent);
#else
	hResult = DD_OK;
#endif // DDRAW_PROXY

	DDrawMethodEpilog(hResult);
}

HRESULT STDCALL CDirectDraw7::GetAvailableVidMem(LPDDSCAPS2 lpDDSCaps2, LPDWORD lpdwTotal, LPDWORD lpdwFree)
{
	DDrawMethodProlog(lpDDSCaps2, lpdwTotal, lpdwFree);
	DDrawPrepareSurfaceCaps2(lpDDSCaps2);

	DDrawDebugLogObject(lpDDSCaps2);

	HRESULT hResult;

#if DDRAW_PROXY
	hResult = DDrawCallMethod(GetAvailableVidMem)(lpDDSCaps2, lpdwTotal, lpdwFree);
#else

#if DDRAW_OPENGL
	acquireRenderDevice();

	if (lpdwFree != NULL)
	{
		GLint texMemory[4] = {0};
		glGetIntegerv(GL_TEXTURE_FREE_MEMORY_ATI, texMemory);

		if (texMemory[0] != 0)
		{
			GLint vboMemory = 0;
			//glGetIntegerv(GL_VBO_FREE_MEMORY_ATI, &vboMemory);

			GLint rboMemory = 0;
			//glGetIntegerv(GL_RENDERBUFFER_FREE_MEMORY_ATI, &rboMemory);

			const Int64u totalMemory = (texMemory[0] + vboMemory + rboMemory) * 1024;
			*lpdwFree = ((totalMemory < ULONG_MAX) ? DWORD(totalMemory) : ULONG_MAX);
		}
		else
		{
			#define GL_GPU_MEM_INFO_CURRENT_AVAILABLE_MEM_NVX 0x9049
			
			GLint gpuMemory = 0;
			glGetIntegerv(GL_GPU_MEM_INFO_CURRENT_AVAILABLE_MEM_NVX, &gpuMemory);

			if (gpuMemory != 0)
			{
				Int64u totalMemory = (gpuMemory * 1024);
				*lpdwFree = ((totalMemory < ULONG_MAX) ? DWORD(totalMemory) : ULONG_MAX);
			} else *lpdwFree = 0;
		}
	}

	if (lpdwTotal != NULL)
	{
		if (wglGetGPUIDsAMD != NULL)
		{
			Int64u totalMemory = 0;

		#if 1
			UINT gpuID[16] = {0};
			UINT gpuCount = wglGetGPUIDsAMD(GetArrayLength(gpuID), gpuID);
			
			for (Int32u i = 0; i < gpuCount; i++)
			{
				UINT gpuMemory = 0;
				wglGetGPUInfoAMD(gpuID[i], WGL_GPU_RAM_AMD, GL_UNSIGNED_INT, sizeof(gpuMemory), &gpuMemory);
				totalMemory += gpuMemory;
			}
		#else 
			UINT gpuID = wglGetContextGPUIDAMD(m_renderDevice.hRCList[RenderDevice::PrimaryContextIndex]);
			UINT gpuMemory = 0;

			wglGetGPUInfoAMD(gpuID, WGL_GPU_RAM_AMD, GL_UNSIGNED_INT, sizeof(gpuMemory), &gpuMemory);
			totalMemory += gpuMemory;
		#endif 

			if (totalMemory != 0)
			{
				totalMemory *= (1024 * 1024);
				*lpdwTotal = ((totalMemory < ULONG_MAX) ? DWORD(totalMemory) : ULONG_MAX);
			} else *lpdwTotal = 0;
		}
		else
		{
			#define GL_GPU_MEM_INFO_TOTAL_AVAILABLE_MEM_NVX 0x9048
			
			GLint gpuMemory = 0;
			glGetIntegerv(GL_GPU_MEM_INFO_TOTAL_AVAILABLE_MEM_NVX, &gpuMemory);

			if (gpuMemory != 0)
			{
				Int64u totalMemory = (gpuMemory * 1024);
				*lpdwTotal = ((totalMemory < ULONG_MAX) ? DWORD(totalMemory) : ULONG_MAX);
			} else *lpdwTotal = 0;
		}
	}

	releaseRenderDevice();
#endif // DDRAW_OPENGL

	// In case something has failed...
	if ((lpdwTotal != NULL) && (*lpdwTotal == 0))
		*lpdwTotal = DWORD((1024 * 1024) * 1024); // 1GiB

	if ((lpdwFree != NULL) && (*lpdwFree == 0))
		*lpdwFree = DWORD((1024 * 1024) * 512); // 512MiB

	hResult = DD_OK;
#endif // DDRAW_PROXY

	DDrawFinishSurfaceCaps2(lpDDSCaps2);
	DDrawMethodEpilog(hResult);
}

HRESULT STDCALL CDirectDraw7::GetSurfaceFromDC(HDC hDC, LPDIRECTDRAWSURFACE7 *lplpDDSurface)
{
	DDrawMethodProlog(hDC, lplpDDSurface);
	
	HRESULT hResult;

#if DDRAW_PROXY
	hResult = DDrawCallMethod(GetSurfaceFromDC)(hDC, lplpDDSurface);
	
	*lplpDDSurface = CDirectDrawSurface7::interfaceToClassPointer(*lplpDDSurface);
#else

	if (lplpDDSurface != NULL)
	{
		hResult = DDERR_NOTFOUND;
		*lplpDDSurface = NULL;

#if DDRAW_OPENGL
		CDirectDrawSurface7* surface = m_surfaceList.firstEntry;
		while (surface != NULL)
		{
			if (surface->m_framebuffer.hDC == hDC)
			{
				*lplpDDSurface = reinterpret_cast<LPDIRECTDRAWSURFACE7>(surface);
				hResult = DD_OK;
				break;
			}
			
			surface = surface->m_listEntry.next;
		}
#else
			hResult = DDERR_UNSUPPORTED;
#endif // DDRAW_OPENGL
	} else hResult = DDERR_INVALIDPARAMS;
	
#endif // DDRAW_PROXY

	DDrawMethodEpilog(hResult);
}

HRESULT STDCALL CDirectDraw7::RestoreAllSurfaces(Void)
{
	DDrawMethodProlog(0);
	
	HRESULT hResult;

#if DDRAW_PROXY
	hResult = DDrawCallMethod(RestoreAllSurfaces)();
#else
	hResult = DD_OK;
#endif // DDRAW_PROXY

	DDrawMethodEpilog(hResult);
}

HRESULT STDCALL CDirectDraw7::TestCooperativeLevel(Void)
{
	DDrawMethodProlog(0);
	
	HRESULT hResult;

#if DDRAW_PROXY
	hResult = DDrawCallMethod(TestCooperativeLevel)();
#else
	hResult = DD_OK;
#endif // DDRAW_PROXY

	DDrawMethodEpilog(hResult);
}

HRESULT STDCALL CDirectDraw7::GetDeviceIdentifier(LPDDDEVICEIDENTIFIER2 lpdddi, DWORD dwFlags)
{
	DDrawMethodProlog(lpdddi, dwFlags);

	HRESULT hResult;

#if DDRAW_PROXY
	hResult = DDrawCallMethod(GetDeviceIdentifier)(lpdddi, dwFlags);
#else
	hResult = DDERR_UNSUPPORTED;
#endif // DDRAW_PROXY

	DDrawMethodEpilog(hResult);
}

HRESULT STDCALL CDirectDraw7::StartModeTest(LPSIZE lpModesToTest, DWORD dwNumEntries, DWORD dwFlags)
{
	DDrawMethodProlog(lpModesToTest, dwNumEntries, dwFlags);
	
	HRESULT hResult;

#if DDRAW_PROXY
	hResult = DDrawCallMethod(StartModeTest)(lpModesToTest, dwNumEntries, dwFlags);
#else
	hResult = DDERR_UNSUPPORTED;
#endif // DDRAW_PROXY

	DDrawMethodEpilog(hResult);
}

HRESULT STDCALL CDirectDraw7::EvaluateMode(DWORD dwFlags, DWORD *pSecondsUntilTimeout)
{
	DDrawMethodProlog(dwFlags, pSecondsUntilTimeout);
	
	HRESULT hResult;

#if DDRAW_PROXY
	hResult = DDrawCallMethod(EvaluateMode)(dwFlags, pSecondsUntilTimeout);
#else
	hResult = DDERR_UNSUPPORTED;
#endif // DDRAW_PROXY

	DDrawMethodEpilog(hResult);
}

//////////////////////////////////////////////////////////////////////////

#if DDRAW_PROXY
#define _ThisParams lpDDSurface
CDirectDrawSurface7* CDirectDraw7::allocateSurface(LPDIRECTDRAWSURFACE7 lpDDSurface)
#else
#define _ThisParams this, lpDDSurfaceDesc2
CDirectDrawSurface7* CDirectDraw7::allocateSurface(LPDDSURFACEDESC2 lpDDSurfaceDesc2, HRESULT* lpHResult)
#endif // DDRAW_PROXY
{
#if DDRAW_PROXY
	if (m_parentObject == NULL)
		return new CDirectDrawSurface7(_ThisParams);

	CDirectDrawSurface7* output = NULL;
	switch (m_parentObject->getInterfaceType())
	{
		case DxEmu::TypeIDirectDraw1:
		{
			CDirectDrawSurface1* instance = new CDirectDrawSurface1(_ThisParams);
			output = instance->getChildObject();
			break;
		}
		case DxEmu::TypeIDirectDraw2:
		{
			CDirectDrawSurface2* instance = new CDirectDrawSurface2(_ThisParams);
			output = instance->getChildObject();
			break;
		}
		/*case DxEmu::TypeIDirectDraw3:
		{
			CDirectDrawSurface3* instance = new CDirectDrawSurface3(_ThisParams);
			output = instance->getChildObject();
			break;
		}*/
		case DxEmu::TypeIDirectDraw4:
		{
			CDirectDrawSurface4* instance = new CDirectDrawSurface4(_ThisParams);
			output = instance->getChildObject();
			break;
		}
		case DxEmu::TypeIDirectDraw7:
		{
			output = new CDirectDrawSurface7(_ThisParams);
			break;
		}	
	}
	#undef _ThisParams

	if (output == NULL)
		DDrawErrorLog("Cannot allocate surface!");

	return output;
#else
	CDDrawBaseClass* wrapper = NULL;
	CDirectDrawSurface7* output = NULL;

	if (m_parentObject == NULL)
	{
		output = new CDirectDrawSurface7(_ThisParams);
	}
	else
	{
		switch (m_parentObject->getInterfaceType())
		{
			case DxEmu::TypeIDirectDraw1:
			{
				CDirectDrawSurface1* instance = new CDirectDrawSurface1(_ThisParams);
				wrapper = instance;
				output = instance->getChildObject();
				break;
			}
			case DxEmu::TypeIDirectDraw2:
			{
				CDirectDrawSurface2* instance = new CDirectDrawSurface2(_ThisParams);
				wrapper = instance;
				output = instance->getChildObject();
				break;
			}
			/*case DxEmu::TypeIDirectDraw3:
			{
				CDirectDrawSurface3* instance = new CDirectDrawSurface3(_ThisParams);
				wrapper = instance;
				output = instance->getChildObject();
				break;
			}*/
			case DxEmu::TypeIDirectDraw4:
			{
				CDirectDrawSurface4* instance = new CDirectDrawSurface4(_ThisParams);
				wrapper = instance;
				output = instance->getChildObject();
				break;
			}
			case DxEmu::TypeIDirectDraw7:
			{
				output = new CDirectDrawSurface7(_ThisParams);
				break;
			}	
		}
	}
	#undef _ThisParams

	const HRESULT initResult = (output != NULL) ? output->getInitResult() : DDERR_GENERIC;
	if (FAILED(initResult))
	{
		if (lpHResult != NULL)
			*lpHResult = initResult;
		delete output;
		delete wrapper;
		DDrawErrorLog("Cannot allocate surface!");
		return NULL;
	}

	if (lpHResult != NULL)
		*lpHResult = DD_OK;

	insertSurfaceToList(output);
	return output;
#endif // DDRAW_PROXY
}

#if !DDRAW_PROXY
CDirectDrawPalette* CDirectDraw7::allocatePalette(DWORD dwFlags, LPPALETTEENTRY lpDDColorArray)
{
	return new CDirectDrawPalette(this, dwFlags, lpDDColorArray);
}

CDirectDrawClipper* CDirectDraw7::allocateClipper()
{
	return new CDirectDrawClipper(this);
}
#endif // !DDRAW_PROXY

HRESULT STDCALL CDirectDraw7::enumDisplayModesCallback(LPDDSURFACEDESC2 lpDDSurfaceDesc2, LPVOID lpContext)
{
	DDrawDebugLog("Redirecting display modes enumeration callback [lpDDSurfaceDesc2 = 0x%p; lpContext = 0x%p", lpDDSurfaceDesc2, lpContext);

	// This is called by DirectDraw
	EnumDisplayModesContext* context = reinterpret_cast<EnumDisplayModesContext*>(lpContext);

	// convert LPDDSURFACEDESC2 to DDSURFACEDESC
	DDSURFACEDESC ddSurfaceDesc;

	if (!context->sender->hasSurfaceDesc2())
	{
		DirectDraw::convertSurfaceDesc(&ddSurfaceDesc, lpDDSurfaceDesc2);
		lpDDSurfaceDesc2 = reinterpret_cast<LPDDSURFACEDESC2>(&ddSurfaceDesc);
	}

	// call original context
	const HRESULT hResult = context->lpEnumDisplayModesCallback(lpDDSurfaceDesc2, context->lpContext);
	if (hResult != DDENUMRET_OK)
	{
		DDrawDebugLog("Application is requesting termination of enumeration loop [hResult = 0x%.8X]", hResult);
	}

	return hResult;
}

HRESULT STDCALL CDirectDraw7::enumSurfacesCallback(LPDIRECTDRAWSURFACE7 lpDDSurface, LPDDSURFACEDESC2 lpDDSurfaceDesc2, LPVOID lpContext)
{
	DDrawDebugLog("Redirecting surfaces enumeration callback [lpDDSurface = 0x%p; lpDDSurfaceDesc2 = 0x%p; lpContext = 0x%p", lpDDSurface, lpDDSurfaceDesc2, lpContext);

	// This is called by DirectDraw
	EnumSurfacesContext* context = reinterpret_cast<EnumSurfacesContext*>(lpContext);

	// convert LPDDSURFACEDESC2 to DDSURFACEDESC
	DDSURFACEDESC ddSurfaceDesc;

	if (!context->sender->hasSurfaceDesc2())
	{
		DirectDraw::convertSurfaceDesc(&ddSurfaceDesc, lpDDSurfaceDesc2);
		lpDDSurfaceDesc2 = reinterpret_cast<LPDDSURFACEDESC2>(&ddSurfaceDesc);
	}

#if DDRAW_PROXY
	// convert surface
	CDirectDrawSurface7* surface = reinterpret_cast<CDirectDrawSurface7*>(CDirectDrawSurface7::interfaceToClassPointer(lpDDSurface));
	assert(surface != NULL);

	lpDDSurface = reinterpret_cast<LPDIRECTDRAWSURFACE7>(surface->getInterfacePointer());
#else

#endif // DDRAW_PROXY
	
	// call original context
	const HRESULT hResult = context->lpEnumSurfacesCallback(lpDDSurface, lpDDSurfaceDesc2, context->lpContext);
	if (hResult != DDENUMRET_OK)
	{
		DDrawDebugLog("Application is requesting termination of enumeration loop [hResult = 0x%.8X]", hResult);
	}

	return hResult;
}

#if !DDRAW_PROXY

CDirectDraw7* CDirectDraw7::getCurrentInstance()
{
	return m_instance;
}

Bool CDirectDraw7::insertSurfaceToList(CDirectDrawSurface7* surface)
{
	if (surface == NULL)
		return False;

	surface->acquireAccess();

	LockMutex(&m_surfaceList.csLockGuard);

	if (m_surfaceList.firstEntry == NULL)
	{
		m_surfaceList.firstEntry = surface;
		m_surfaceList.lastEntry = surface;
	}
	else
	{
		m_surfaceList.lastEntry->m_listEntry.next = surface;
		surface->m_listEntry.previous = m_surfaceList.lastEntry;
		m_surfaceList.lastEntry = surface;
	}

	UnlockMutex(&m_surfaceList.csLockGuard);

	surface->releaseAccess();

	return True;
}

Bool CDirectDraw7::removeSurfaceFromList(CDirectDrawSurface7* surface)
{
	if (surface == NULL)
		return False;

	surface->acquireAccess();

	LockMutex(&m_surfaceList.csLockGuard);

	CDirectDrawSurface7::ListEntry& listEntry = surface->m_listEntry;

	if (listEntry.previous != NULL)
		listEntry.previous->m_listEntry.next = listEntry.next;
	else if (m_surfaceList.firstEntry == surface)
		m_surfaceList.firstEntry = listEntry.next;

	if (listEntry.next != NULL)
		listEntry.next->m_listEntry.previous = listEntry.previous;
	else if (m_surfaceList.lastEntry == surface)
		m_surfaceList.lastEntry = listEntry.previous;

	listEntry.previous = NULL;
	listEntry.next = NULL;

	UnlockMutex(&m_surfaceList.csLockGuard);

	surface->releaseAccess();

	return True;
}

void CDirectDraw7::markSurfacesUsingPalette(CDirectDrawPalette* palette)
{
#if DDRAW_PROXY
	(void)palette;
#elif DDRAW_DIRECT3D
	if (palette == NULL || m_destroying)
		return;

	LockMutex(&m_surfaceList.csLockGuard);
	CDirectDrawSurface7* surface = m_surfaceList.firstEntry;
	while (surface != NULL)
	{
		if (surface->m_palette == palette)
			surface->m_framebuffer.bRefreshVideoMemory = True;
		surface = surface->m_listEntry.next;
	}
	UnlockMutex(&m_surfaceList.csLockGuard);
#else
	// GL surfaces store palette indices, so no refresh is needed.
	(void)palette;
#endif
}

void CDirectDraw7::requestRedraw()
{
	m_window.bForceRedraw = TRUE;
}

#if DDRAW_DIRECT3D
LPDIRECT3DDEVICE9 CDirectDraw7::getD3D9Device()
{
	return getRenderDevice(PrimaryDeviceIndex).lpD3DDevice;
}

Bool CDirectDraw7::getD3D9PresentParams(DWORD* windowed, DWORD* width, DWORD* height, DWORD* refreshRate)
{
	if (!acquireRenderDevice(PrimaryDeviceIndex))
		return FALSE;

	auto& renderDevice = getRenderDevice(PrimaryDeviceIndex);
	if (windowed != NULL)
		*windowed = renderDevice.d3dPresentParams.Windowed;
	if (width != NULL)
		*width = renderDevice.d3dPresentParams.BackBufferWidth;
	if (height != NULL)
		*height = renderDevice.d3dPresentParams.BackBufferHeight;
	if (refreshRate != NULL)
		*refreshRate = renderDevice.d3dPresentParams.FullScreen_RefreshRateInHz;

	releaseRenderDevice();
	return TRUE;
}
#endif

Bool CDirectDraw7::initializeWindow()
{
	if (m_window.bInitialized == TRUE)
		return True;

	const DxEmu::ApplicationInfo& applicationInfo = DxEmu::ApplicationInfo::getInstance();
	const DxEmu::Config& config = applicationInfo.config;

	if (m_window.hWnd == NULL)
	{
		DDrawDebugLog("Searching for main window...");

		HWND hLastWnd = NULL;
		HWND hWnd = DxEmu::findMainWindow(&hLastWnd);

		if (hWnd == NULL)
		{
			DDrawErrorLog("Cannot find main window!");
			hWnd = hLastWnd;
		}

		DDrawDebugLog("Main window found...");
		DDrawDebugLogObject(hWnd);

		m_window.hWnd = hWnd;
	} 

	::GetWindowText(m_window.hWnd, m_window.szCaption, GetArrayLength(m_window.szCaption));
	
	if (::GetCapture() != NULL)
	{
		DDrawDebugLog("Releasing mouse capture...");
		::ReleaseCapture();
	}

	//DDrawDebugLog("Setting window procedure...");
	if (::GetWindowLongPtr(m_window.hWnd, GWL_USERDATA) != NULL)
		DDrawErrorLog("Window has attached user's data pointer!");

	//m_window.userData.securityMarker = WindowInfo::UserData::SecurityMarker;
	//m_window.userData.directDraw = this;
	m_window.wndProc = reinterpret_cast<WNDPROC>(::GetWindowLongPtr(m_window.hWnd, GWL_WNDPROC)); DDrawWinCheckError();
	s_originalWndProc = m_window.wndProc;
	if (m_window.wndProc != NULL)
		::SetPropA(m_window.hWnd, "DxEmuOriginalWndProc", reinterpret_cast<HANDLE>(m_window.wndProc));
	//m_window.userData.lpUserData = reinterpret_cast<LPVOID>(::GetWindowLongPtr(m_window.hWnd, GWL_USERDATA)); DDrawWinCheckError();
	
	//::SetWindowLongPtr(m_window.hWnd, GWL_USERDATA, reinterpret_cast<LONG>(&m_window.userData)); DDrawWinCheckError();
	::SetWindowLongPtr(m_window.hWnd, GWL_WNDPROC, reinterpret_cast<LONG>(windowProcedure)); DDrawWinCheckError();
	
#if 1
	DDrawDebugLog("Setting window class style...");
	m_window.dwClassStyle = ::GetClassLongPtr(m_window.hWnd, GCL_STYLE); DDrawWinCheckError();
	{
		const DWORD dwOriginal = m_window.dwClassStyle;
		m_window.dwClassStyle &= ~(CS_CLASSDC | CS_PARENTDC);
		m_window.dwClassStyle |= CS_VREDRAW | CS_HREDRAW | CS_DROPSHADOW;
		const DWORD dwRequested = m_window.dwClassStyle;

		::SetClassLongPtr(m_window.hWnd, GCL_STYLE, m_window.dwClassStyle); DDrawWinCheckError();

		m_window.dwClassStyle = ::GetClassLongPtr(m_window.hWnd, GCL_STYLE);
		DDrawDebugLog("Style[Original = 0x%.8X; Requested = 0x%.8X; Current = 0x%.8X]", dwOriginal, dwRequested, m_window.dwClassStyle);
		// The game window class has no CS_OWNDC. OpenGL renders into the overlay window instead,
		// which has its own CS_OWNDC class (see initializeRenderOverlay).
	}
#endif

	const HINSTANCE hInstance = applicationInfo.hInstance;

	// Arrow cursor from the module resources. In in-game mode it is used only
	// when the game's window class has no cursor; a game cursor stays intact.
	m_window.hCursor = ::LoadCursor(hInstance, MAKEINTRESOURCE(IDC_CURSOR1)); DDrawWinCheckError();
#if !DDRAW_INGAME_RENDER
	::SetClassLongPtr(m_window.hWnd, GCL_HCURSOR, reinterpret_cast<LONG_PTR>(m_window.hCursor)); DDrawWinCheckError();
#else
	if ((m_window.hCursor != NULL) && (::GetClassLongPtr(m_window.hWnd, GCL_HCURSOR) == 0))
	{
		::SetClassLongPtr(m_window.hWnd, GCL_HCURSOR, reinterpret_cast<LONG_PTR>(m_window.hCursor)); DDrawWinCheckError();
	}
#endif

#if !DDRAW_INGAME_RENDER

	if (config.application.debug.enabled)
	{
		const HMENU hMenu = ::GetMenu(m_window.hWnd);
		m_window.hMenu = ::LoadMenu(hInstance, MAKEINTRESOURCE(IDR_MAIN_MENU)); DDrawWinCheckError();
		
		if (hMenu != NULL)
		{
			// TODO: Merge?
		} else ::SetMenu(m_window.hWnd, m_window.hMenu); DDrawWinCheckError();

		m_window.statusBar.hWnd = ::CreateWindowEx(0, STATUSCLASSNAME, NULL,
			(WS_CHILD | WS_BORDER | WS_CLIPCHILDREN),
			CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT,
			m_window.hWnd, reinterpret_cast<HMENU>(IDC_MAIN_STATUS), hInstance, NULL);

		::SendMessage(m_window.statusBar.hWnd, SB_SETBKCOLOR, 0, static_cast<LPARAM>(WindowInfo::StatusBar::BackColor));

		m_window.progressBar.hWnd = ::CreateWindowEx(0, PROGRESS_CLASS, NULL,
			(WS_CHILD | WS_BORDER | PBS_MARQUEE | PBS_SMOOTH | WS_EX_TRANSPARENT),
			CW_USEDEFAULT, CW_USEDEFAULT, 100, 20,
			m_window.statusBar.hWnd, reinterpret_cast<HMENU>(IDC_PROGRESS_BAR), hInstance, NULL);

		::SendMessage(m_window.progressBar.hWnd, PBM_SETBARCOLOR, 0, static_cast<LPARAM>(WindowInfo::ProgressBar::BarColor));
		//::SendMessage(m_window.progressBar.hWnd, PBM_SETPOS, 90, 0);
		::SendMessage(m_window.progressBar.hWnd, PBM_SETMARQUEE, TRUE, 30);
		//ShowWindow(m_window.progressBar.hWnd, SW_SHOWNORMAL);
		//UpdateWindow(m_window.progressBar.hWnd);
	}
#endif // DDRAW_INGAME_RENDER
	
	initializeRenderOverlay();
	setWindowGeometry(DefaultWindowCoord, DefaultWindowCoord, DefaultWindowCoord, DefaultWindowCoord);
	updateRenderOverlay();
	initializeRenderingDevice();

	::SendMessage(m_window.hWnd, WM_DDRAW_INIT, 0, WM_DDRAW_INIT); DDrawWinCheckError();
	m_window.bInitialized = TRUE;
	return True;
}

Bool CDirectDraw7::initializeRenderingDevice()
{
	if (m_renderDeviceList[0].bInitialized == TRUE)
		return True;

	if (m_window.hRenderWnd == NULL || !::IsWindow(m_window.hRenderWnd))
	{
		DDrawErrorLog("Render overlay not available!");
		return False;
	}

#if DDRAW_OPENGL

	// Note: After all the changes to our window, it's possible that GetDC will fail for several times, until the changes take effect.
	if ((m_window.hDC = ::GetDC(m_window.hRenderWnd)) == 0)
	{
		DDrawDebugLog("Waiting for device context...");

		for (Int32u i = 0; i < 666; i++)
		{
			if ((m_window.hDC = ::GetDC(m_window.hRenderWnd)) != 0)
				break;

			MSG msg;
			if (::GetMessageA(&msg, 0, 0, 0) != 0)
			{
				::TranslateMessage(&msg);
				::DispatchMessage(&msg);
			}

			::Sleep(1);
		}

		if (m_window.hDC == 0)
			DDrawErrorLog("Cannot access to window's device context!");
	}

	DDrawDebugLog("Creating primary OpenGL context...");

	GLRenderContext::FormatDescriptor formatDescriptor = {0};
	formatDescriptor.compatibilityMode = True; // TODO:
	formatDescriptor.doubleBuffered = True;
	formatDescriptor.directRendering = True;
	formatDescriptor.colorBufferDepth = RenderDevice::ColorDepth;
	formatDescriptor.depthBufferDepth = RenderDevice::DepthSize;
	formatDescriptor.stencilBufferDepth = RenderDevice::StencilSize;

	GLRenderContext* renderContext = new GLRenderContext;
	m_renderDeviceList[0].renderContext = renderContext;

	renderContext->create(m_window.hRenderWnd, m_window.hDC, formatDescriptor);

	DirectDraw::fillPixelFormat(m_window.hDC, 0, &m_display.ddInitialPixelFormat);

	for (Int32u i = 1; i < GetArrayLength(m_renderDeviceList); i++)
	{
		DDrawDebugLog("Creating secondary OpenGL context #%d...", (i - 1));

		GLRenderContext* previousContext = m_renderDeviceList[i - 1].renderContext;
		GLRenderContext* currentContext = new GLRenderContext;
		m_renderDeviceList[i].renderContext = currentContext;

		currentContext->create(*previousContext);
	}

	for (Int32u i = 0; i < GetArrayLength(m_renderDeviceList); i++)
	{
		RenderDevice& renderDevice = m_renderDeviceList[i];

		GLRenderContext* renderContext = renderDevice.renderContext;
		renderContext->bind();

		glDisable(GL_ALPHA_TEST);
		glDisable(GL_BLEND);
		glDisable(GL_DEPTH_TEST);
		glDisable(GL_FOG);
		glDisable(GL_LIGHTING);
		glDisable(GL_LOGIC_OP);
		glDisable(GL_STENCIL_TEST);
		
		glDisable(GL_TEXTURE_1D);

		/*glPixelTransferi(GL_MAP_COLOR, GL_FALSE);
		glPixelTransferi(GL_RED_SCALE, 1);
		glPixelTransferi(GL_RED_BIAS, 0);
		glPixelTransferi(GL_GREEN_SCALE, 1);
		glPixelTransferi(GL_GREEN_BIAS, 0);
		glPixelTransferi(GL_BLUE_SCALE, 1);
		glPixelTransferi(GL_BLUE_BIAS, 0);
		glPixelTransferi(GL_ALPHA_SCALE, 1);
		glPixelTransferi(GL_ALPHA_BIAS, 0);*/

		glShadeModel(GL_SMOOTH); DDrawGLCheckError();

		// 			glEnable(GL_BLEND); DDrawGLCheckError();
		// 			glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); DDrawGLCheckError();

// 		glEnable(GL_DEPTH_TEST); DDrawGLCheckError();
// 		glDepthFunc(GL_LEQUAL); DDrawGLCheckError();

		// 			glEnable(GL_ALPHA_TEST); DDrawGLCheckError();
		// 			glAlphaFunc(GL_GREATER, 0.0f); DDrawGLCheckError();

		glClearDepth(1.0f); DDrawGLCheckError();
		glClearColor(0.0f, 0.0f, 0.0f, 1.0f); DDrawGLCheckError();
		glColor4ub(255, 255, 255, 255); DDrawGLCheckError();

		renderContext->unbind();
		renderDevice.bInitialized = TRUE;
	}

	updateViewport();

#elif DDRAW_DIRECT3D

	// Load d3d9.dll once.
	if (RenderDevice::hD3DLibrary == NULL)
		RenderDevice::hD3DLibrary = ::LoadLibraryA("d3d9.dll");

	if (RenderDevice::hD3DLibrary == NULL)
	{
		DDrawErrorLog("Unable to load d3d9.dll!");
		return False;
	}

	typedef IDirect3D9* (WINAPI *Direct3DCreate9Proc)(UINT);
	Direct3DCreate9Proc createD3D = reinterpret_cast<Direct3DCreate9Proc>(
		::GetProcAddress(RenderDevice::hD3DLibrary, "Direct3DCreate9"));

	if (createD3D == NULL)
	{
		DDrawErrorLog("Direct3DCreate9 not found!");
		return False;
	}

	if (RenderDevice::lpD3D == NULL)
		RenderDevice::lpD3D = createD3D(D3D_SDK_VERSION);

	if (RenderDevice::lpD3D == NULL)
	{
		DDrawErrorLog("Direct3DCreate9 failed!");
		return False;
	}

	if ((m_window.hDC = ::GetDC(m_window.hRenderWnd)) == 0)
	{
		DDrawDebugLog("Waiting for device context...");
		for (Int32u i = 0; i < 666; i++)
		{
			if ((m_window.hDC = ::GetDC(m_window.hRenderWnd)) != 0)
				break;
			::Sleep(1);
		}
	}

	IDirect3D9* d3d = RenderDevice::lpD3D;
	RenderDevice& renderDevice = m_renderDeviceList[0];

	if (FAILED(d3d->GetAdapterDisplayMode(D3DADAPTER_DEFAULT, &renderDevice.d3dDisplayMode)))
	{
		DDrawErrorLog("GetAdapterDisplayMode failed!");
		return False;
	}

	ZeroMemory(&renderDevice.d3dPresentParams, sizeof(renderDevice.d3dPresentParams));
	renderDevice.d3dPresentParams.SwapEffect = D3DSWAPEFFECT_DISCARD;
	renderDevice.d3dPresentParams.PresentationInterval = D3DPRESENT_INTERVAL_IMMEDIATE;
	renderDevice.d3dPresentParams.EnableAutoDepthStencil = FALSE;
	renderDevice.d3dPresentParams.hDeviceWindow = m_window.hRenderWnd;
	updateD3D9PresentParams(renderDevice);

	renderDevice.bTrippleBuffer = FALSE;
	renderDevice.bMultisample = FALSE;

	const char* forceRef = getenv("DDRAW_D3D9_REF");
	const bool useRefDevice = (forceRef != NULL && forceRef[0] != '\0');

	DWORD behaviorFlags = D3DCREATE_MIXED_VERTEXPROCESSING;
	D3DDEVTYPE deviceType = useRefDevice ? D3DDEVTYPE_REF : D3DDEVTYPE_HAL;
	DWORD createFlags = useRefDevice ? D3DCREATE_SOFTWARE_VERTEXPROCESSING : behaviorFlags;

	HRESULT hResult = d3d->CreateDevice(
		D3DADAPTER_DEFAULT,
		deviceType,
		m_window.hRenderWnd,
		createFlags,
		&renderDevice.d3dPresentParams,
		&renderDevice.lpD3DDevice);

	if (FAILED(hResult) && !useRefDevice)
	{
		DDrawDebugLog("Hardware device creation failed, trying software vertex processing...");
		hResult = d3d->CreateDevice(
			D3DADAPTER_DEFAULT,
			D3DDEVTYPE_HAL,
			m_window.hRenderWnd,
			D3DCREATE_SOFTWARE_VERTEXPROCESSING,
			&renderDevice.d3dPresentParams,
			&renderDevice.lpD3DDevice);
	}

	if (FAILED(hResult) && !useRefDevice)
	{
		DDrawDebugLog("HAL device creation failed, trying the reference rasterizer (WARP/REF)...");
		hResult = d3d->CreateDevice(
			D3DADAPTER_DEFAULT,
			D3DDEVTYPE_REF,
			m_window.hRenderWnd,
			D3DCREATE_SOFTWARE_VERTEXPROCESSING,
			&renderDevice.d3dPresentParams,
			&renderDevice.lpD3DDevice);
	}

	if (FAILED(hResult) || renderDevice.lpD3DDevice == NULL)
	{
		DDrawErrorLog("CreateDevice failed: 0x%08X", hResult);
		return False;
	}

	renderDevice.lpD3DDevice->SetRenderState(D3DRS_LIGHTING, FALSE);
	renderDevice.lpD3DDevice->SetRenderState(D3DRS_ZENABLE, FALSE);
	renderDevice.lpD3DDevice->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);

	renderDevice.bInitialized = TRUE;

	updateViewport();

	return True;
#endif // DDRAW_OPENGL

	return True;
}

Bool CDirectDraw7::updateViewport()
{
#if !DDRAW_OPENGL
	auto& renderDevice = getRenderDevice(PrimaryDeviceIndex);
	if (renderDevice.lpD3DDevice == NULL)
		return False;

	D3DVIEWPORT9 viewport;
	viewport.X = 0;
	viewport.Y = 0;
	viewport.Width = m_window.backbuffer.dwWidth;
	viewport.Height = m_window.backbuffer.dwHeight;
	viewport.MinZ = 0.0f;
	viewport.MaxZ = 1.0f;
	renderDevice.lpD3DDevice->SetViewport(&viewport);

	D3DMATRIX identity;
	ZeroMemory(&identity, sizeof(identity));
	identity._11 = 1.0f; identity._22 = 1.0f; identity._33 = 1.0f; identity._44 = 1.0f;
	renderDevice.lpD3DDevice->SetTransform(D3DTS_PROJECTION, &identity);
	renderDevice.lpD3DDevice->SetTransform(D3DTS_VIEW, &identity);
	renderDevice.lpD3DDevice->SetTransform(D3DTS_WORLD, &identity);

	return True;
#else
	// TODO: We should have some global mutex for this!
	const HDC hCurrentDC = ::wglGetCurrentDC();
	const HGLRC hCurrentRC = ::wglGetCurrentContext();

	for (Int32u i = 0; i < GetArrayLength(m_renderDeviceList); i++)
	{
		RenderDevice& renderDevice = m_renderDeviceList[i];
		LockMutex(&renderDevice.csLockGuard);

		GLRenderContext* renderContext = renderDevice.renderContext;
		if (renderContext == NULL)
		{
			UnlockMutex(&renderDevice.csLockGuard);
			continue;
		}

		renderContext->bind();

		glViewport(0, 0, m_window.backbuffer.dwWidth, m_window.backbuffer.dwHeight); DDrawGLCheckError();

		glMatrixMode(GL_TEXTURE); DDrawGLCheckError();
		glLoadIdentity(); DDrawGLCheckError();

		glMatrixMode(GL_PROJECTION); DDrawGLCheckError();
		glLoadIdentity(); DDrawGLCheckError();

		glOrtho(0, m_window.backbuffer.dwWidth, 0, m_window.backbuffer.dwHeight, -1.0f, 1.0f); DDrawGLCheckError();
		//glOrtho(0, m_window.backbuffer.dwWidth, m_window.backbuffer.dwHeight, 0, -1.0f, 1.0f); DDrawGLCheckError();

		glMatrixMode(GL_MODELVIEW); DDrawGLCheckError();
		glLoadIdentity(); DDrawGLCheckError();

		/*glEnable(GL_SCISSOR_TEST); DDrawGLCheckError();
		glScissor(0, 0, m_window.backbuffer.dwWidth, m_window.backbuffer.dwHeight); DDrawGLCheckError();
		*/
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT); DDrawGLCheckError(); DDrawGLCheckError();
		
		UnlockMutex(&renderDevice.csLockGuard);
	}

	if (hCurrentRC != NULL)
		::wglMakeCurrent(hCurrentDC, hCurrentRC);

	return True;
#endif // DDRAW_OPENGL
}

Bool CDirectDraw7::isWindowedMode() const
{
	const DxEmu::ApplicationInfo& applicationInfo = DxEmu::ApplicationInfo::getInstance();
	const DxEmu::Config& config = applicationInfo.config;

	if (config.window.forceWindowed)
		return True;

	if (config.window.forceFullscreen)
		return False;

	return ((m_window.dwCoopLevelFlags & DDSCL_NORMAL) == DDSCL_NORMAL);
}

Bool CDirectDraw7::updateWindowCoords()
{
	// TODO: It's too complicated.. isn't it?

	RECT rWindowArea = {0};
	::GetWindowRect(m_window.hWnd, &rWindowArea);

	m_window.iPosX = rWindowArea.left;
	m_window.iPosY = rWindowArea.top;
	m_window.dwWidth = GetRectWidth(&rWindowArea);
	m_window.dwHeight = GetRectHeight(&rWindowArea);

	RECT rClientArea = {0};
	::GetClientRect(m_window.hWnd, &rClientArea); DDrawWinCheckError();

	/*if (m_window.statusBar.hWnd != NULL)
	{
		RECT rStatusArea;
		GetClientRect(m_window.statusBar.hWnd, &rStatusArea);
		rClientArea.bottom -= GetRectHeight(&rStatusArea);
	}*/

	m_window.backbuffer.dwWidth = GetRectWidth(&rClientArea);
	m_window.backbuffer.dwHeight = GetRectHeight(&rClientArea);

	POINT rTopLeft = {0};
	::ClientToScreen(m_window.hWnd, &rTopLeft);

	m_window.backbuffer.iAdjX = rTopLeft.x;
	m_window.backbuffer.iAdjY = rTopLeft.y;
	m_window.pCenterPos.x = rTopLeft.x + ((m_window.backbuffer.dwWidth / 2) - m_window.backbuffer.iAdjX);
	m_window.pCenterPos.y = rTopLeft.y + ((m_window.backbuffer.dwHeight / 2) - m_window.backbuffer.iAdjY);

	return True;
}

Bool CDirectDraw7::setWindowGeometry(INT iPosX, INT iPosY, DWORD dwWidth, DWORD dwHeight)
{
	DDrawDebugLog("Changing window geometry...");

	updateWindowStyles();

	const DxEmu::ApplicationInfo& applicationInfo = DxEmu::ApplicationInfo::getInstance();
	const DxEmu::Config& config = applicationInfo.config;

	const BOOL bIncludeMenu = (::GetMenu(m_window.hWnd) != NULL);
	BOOL bAdjustGeometry = FALSE;
	RECT rClientArea;

	if (config.window.forceGeometry)
	{
		rClientArea.left = config.window.forcedXPos;
		rClientArea.top = config.window.forcedYPos;
		rClientArea.right = rClientArea.left + config.window.forcedWidth;
		rClientArea.bottom = rClientArea.top + config.window.forcedHeight;
	}
	else
	{
		if ((m_window.dwCoopLevelFlags & DDSCL_FULLSCREEN) == DDSCL_FULLSCREEN)
		{
			rClientArea.left = 0;
			rClientArea.top = 0;
			rClientArea.right = m_display.dwCurrentWidth;
			rClientArea.bottom = m_display.dwCurrentHeight;

			bAdjustGeometry = (config.window.forceWindowed ? TRUE: FALSE);
		}
		else
		{
			::GetClientRect(m_window.hWnd, &rClientArea);
			
			if ((dwWidth != 0) && (dwWidth != DefaultWindowCoord))
				rClientArea.right = dwWidth;

			if ((dwHeight != 0) && (dwHeight != DefaultWindowCoord))
				rClientArea.bottom = dwHeight;

			//if (bIncludeMenu == TRUE)
			//	rClientArea.bottom += GetSystemMetrics(SM_CYMENU);
			
			bAdjustGeometry = TRUE;
		}
	}

	RECT rWindowArea = rClientArea;
	::AdjustWindowRectEx(&rWindowArea, m_window.dwStyle, bIncludeMenu, m_window.dwStyleEx);

	if (bAdjustGeometry == TRUE)
	{
		RECT rDesktopArea;
		MONITORINFOEX monitorInfo;
		monitorInfo.cbSize = sizeof(monitorInfo);

		if (::GetMonitorInfo(::MonitorFromWindow(m_window.hWnd, MONITOR_DEFAULTTOPRIMARY), &monitorInfo))
			rDesktopArea = monitorInfo.rcWork;
		else ::GetWindowRect(::GetDesktopWindow(), &rDesktopArea);

		if (iPosX == DefaultWindowCoord)
		{
			dwWidth = GetRectWidth(&rWindowArea);
			iPosX = (GetRectWidth(&rDesktopArea) / 2) - (dwWidth / 2);

			rWindowArea.left = iPosX;
			rWindowArea.right = rWindowArea.left + dwWidth;
		}

		if (iPosY == DefaultWindowCoord)
		{
			dwHeight = GetRectHeight(&rWindowArea);
			iPosY = (GetRectHeight(&rDesktopArea) / 2) - (dwHeight / 2);

			rWindowArea.top = iPosY;
			rWindowArea.bottom = rWindowArea.top + dwHeight;
		}
#if 0
		if (!config.window.forceGeometry)
		{
			if (rWindowArea.left < rDesktopArea.left)
			{
				rWindowArea.right += abs(rWindowArea.left);
				rWindowArea.left = rDesktopArea.left;
			}

			if (rWindowArea.right > rDesktopArea.right)
				rWindowArea.right = rDesktopArea.right;

			if (rWindowArea.top < rDesktopArea.top)
			{
				rWindowArea.bottom += abs(rWindowArea.top);
				rWindowArea.top = rDesktopArea.top;
			}

			if (rWindowArea.bottom > rDesktopArea.bottom)
				rWindowArea.bottom = rDesktopArea.bottom;
		}
#endif
	}
	
	sendMsgWindowPos(rWindowArea.left, rWindowArea.top, GetRectWidth(&rWindowArea), GetRectHeight(&rWindowArea), SWP_FRAMECHANGED/* | SWP_SHOWWINDOW*/);

#if !DDRAW_INGAME_RENDER
	if (m_window.statusBar.hWnd != NULL)
	{
		WindowInfo::StatusBar& statusBar = m_window.statusBar;
		::SendMessage(statusBar.hWnd, WM_SIZE, 0, 0);
		::ShowWindow(statusBar.hWnd, SW_SHOWNORMAL);
		setStatusBarParts();

		RECT rStatusArea;
		::GetClientRect(statusBar.hWnd, &rStatusArea);

		DWORD dwBorders[3] = {0};
		::SendMessage(statusBar.hWnd, SB_GETBORDERS, 0, reinterpret_cast<LPARAM>(dwBorders));

		const DWORD dwX = (WindowInfo::ProgressBar::StatusBarPart > 0) ? (statusBar.dwPartsList[WindowInfo::ProgressBar::StatusBarPart - 1] + dwBorders[1]) : dwBorders[1];
		const DWORD dwY = (dwBorders[0] + 2);
		const DWORD dwWidth = (statusBar.dwPartsList[WindowInfo::ProgressBar::StatusBarPart] - dwX); //- (dwBorders[1] * 2);
		const DWORD dwHeight = GetRectHeight(&rStatusArea) - (dwBorders[0] + 3);

		::SetWindowPos(m_window.progressBar.hWnd, 0, dwX, dwY, dwWidth, dwHeight, SWP_NOZORDER | SWP_SHOWWINDOW);
	}
#endif // DDRAW_INGAME_RENDER

	updateWindowCoords();
	setWindowTransparency(100);
	updateWindowCaption();

	Char buffer[128];
	sprintf_s(buffer, sizeof(buffer), "[%dx%d]", m_window.backbuffer.dwWidth, m_window.backbuffer.dwHeight);
	setStatusBarText(0, buffer);

	//::InvalidateRect(m_window.hWnd, NULL, TRUE);
	//::UpdateWindow(m_window.hWnd);
	::RedrawWindow(m_window.hWnd, NULL, NULL, RDW_ERASE | RDW_FRAME | RDW_INVALIDATE | RDW_ALLCHILDREN);
	return True;
}

Bool CDirectDraw7::sendMsgWindowPos(INT iPosX, INT iPosY, DWORD dwWidth, DWORD dwHeight, DWORD dwFlags)
{
#if 0
	WINDOWPOS windowPos = {m_window.hWnd, NULL, iPosX, iPosY, dwWidth, dwHeight, dwFlags};

	::SendMessage(m_window.hWnd, WM_WINDOWPOSCHANGED, WM_DDRAW_ID, reinterpret_cast<LPARAM>(&windowPos));
#else
	m_window.uExpectedMsg = WM_WINDOWPOSCHANGING;
	dwFlags |= (SWP_NOACTIVATE | SWP_NOZORDER);
	::SetWindowPos(m_window.hWnd, 0, iPosX, iPosY, dwWidth, dwHeight, dwFlags);
#endif

	return True;
}

Bool CDirectDraw7::initializeDisplayMode()
{
	DEVMODE devMode = {0};
	devMode.dmSize = sizeof(devMode);
	devMode.dmFields = (DM_PELSWIDTH | DM_PELSHEIGHT | DM_BITSPERPEL | DM_DISPLAYFREQUENCY);

	const BOOL bEnumerated = ::EnumDisplaySettings(NULL, ENUM_REGISTRY_SETTINGS, &devMode);
	if (bEnumerated == TRUE)
	{
		m_display.dwInitialWidth = devMode.dmPelsWidth;
		m_display.dwInitialHeight = devMode.dmPelsHeight;
		m_display.dwInitialBpp = devMode.dmBitsPerPel;
		m_display.dwInitialRefreshRate = devMode.dmDisplayFrequency;
		DirectDraw::fillPixelFormat(m_display.dwInitialBpp, &m_display.ddInitialPixelFormat);

		onDisplayModeChange(m_display.dwInitialWidth, m_display.dwInitialHeight, m_display.dwInitialBpp, m_display.dwInitialRefreshRate);
	} else DDrawErrorLog("Unable to obtain current display settings!");

	return True;
}

Bool CDirectDraw7::changeDisplayMode(DWORD dwWidth, DWORD dwHeight, DWORD dwBPP, DWORD dwRefreshRate, DWORD dwFlags)
{
	DDrawDebugLog("Changing display settings...");

	const DxEmu::ApplicationInfo& applicationInfo = DxEmu::ApplicationInfo::getInstance();
	const DxEmu::Config& config = applicationInfo.config;

	if (config.window.forceGeometry)
	{
		dwWidth = config.window.forcedWidth;
		dwHeight = config.window.forcedHeight;
	}
	else if ((dwWidth == 0) || (dwHeight == 0))
	{
		dwWidth = ::GetSystemMetrics(config.window.multiMonitor ? SM_CXVIRTUALSCREEN : SM_CXFULLSCREEN);
		dwHeight = ::GetSystemMetrics(config.window.multiMonitor ? SM_CYVIRTUALSCREEN : SM_CYFULLSCREEN);
	}

	if (config.window.forcedBpp != 0)
		dwBPP = config.window.forcedBpp;
	else if (dwBPP == 0)
		dwBPP = m_display.dwInitialBpp;

	if (!config.window.forceWindowed)
	{
		DEVMODE devMode = {0};
		devMode.dmSize = sizeof(devMode);
		devMode.dmFields = (DM_PELSWIDTH | DM_PELSHEIGHT | DM_BITSPERPEL);
		devMode.dmPelsWidth = dwWidth;
		devMode.dmPelsHeight = dwHeight;
		devMode.dmBitsPerPel = dwBPP;
		
		if (dwRefreshRate != 0)
		{
			devMode.dmFields |= DM_DISPLAYFREQUENCY;
			devMode.dmDisplayFrequency = dwRefreshRate;
		}

		const LONG lResult = ::ChangeDisplaySettings(&devMode, CDS_FULLSCREEN);
		DDrawErrorLog("ChangeDisplaySettings(16) returned %ld", lResult);
		if (lResult != DISP_CHANGE_SUCCESSFUL)
			DDrawErrorLog("Unable to change display settings!");
	}
	
	onDisplayModeChange(dwWidth, dwHeight, dwBPP, dwRefreshRate);

#if DDRAW_DIRECT3D && !DDRAW_OPENGL
	if (m_renderDeviceList[0].bInitialized && m_renderDeviceList[0].lpD3DDevice != NULL)
	{
		RenderDevice& renderDevice = m_renderDeviceList[0];
		if (acquireRenderDevice(0))
		{
			resetD3D9Device(renderDevice);
			releaseRenderDevice();
		}
	}
#endif // DDRAW_DIRECT3D

	return True;
}

Bool CDirectDraw7::restartDisplayMode()
{
	const DWORD dwWidth = m_display.dwInitialWidth;
	const DWORD dwHeight = m_display.dwInitialHeight;
	const DWORD dwBPP = m_display.dwInitialBpp;
	const DWORD dwRefreshRate = m_display.dwInitialRefreshRate;

	const DxEmu::ApplicationInfo& applicationInfo = DxEmu::ApplicationInfo::getInstance();
	const DxEmu::Config& config = applicationInfo.config;

	if (!config.window.forceWindowed)
	{
		DEVMODE devMode = {0};
		devMode.dmSize = sizeof(devMode);
		devMode.dmFields = (DM_PELSWIDTH | DM_PELSHEIGHT | DM_BITSPERPEL | DM_DISPLAYFREQUENCY);

		devMode.dmPelsWidth = dwWidth;
		devMode.dmPelsHeight = dwHeight;
		devMode.dmBitsPerPel = dwBPP;
		devMode.dmDisplayFrequency = dwRefreshRate;

		const LONG lResult = ::ChangeDisplaySettings(&devMode, CDS_RESET);
		if (lResult != DISP_CHANGE_SUCCESSFUL)
			DDrawErrorLog("Unable to change display settings!");
	}

	onDisplayModeChange(dwWidth, dwHeight, dwBPP, dwRefreshRate);
	return True;
}

Bool CDirectDraw7::onDisplayModeChange(DWORD dwWidth, DWORD dwHeight, DWORD dwBPP, DWORD dwRefreshRate)
{
	m_display.dwCurrentWidth = dwWidth;
	m_display.dwCurrentHeight = dwHeight;
	m_display.dwCurrentBpp = dwBPP;

	if (dwRefreshRate != 0)
		m_display.dwCurrentRefreshRate = dwRefreshRate;

	DirectDraw::fillPixelFormat(m_display.dwCurrentBpp, &m_display.ddCurrentPixelFormat);

	// Pointer Ballistics for Windows XP: http://msdn.microsoft.com/en-us/windows/hardware/gg463319.aspx
	DDrawDebugLog("Calculating velocity of the pointing device...");
	const HWND hWnd = ::GetDesktopWindow();
	const HDC hDC = ::GetDC(hWnd);
	const DWORD dwLogicalPixelsX = ::GetDeviceCaps(hDC, LOGPIXELSX);
	const DWORD dwLogicalPixelsY = ::GetDeviceCaps(hDC, LOGPIXELSY);
	::ReleaseDC(hWnd, hDC);

	WindowInfo::CursorInfo& cursor = m_window.cursor;
	if (dwLogicalPixelsX > 0)
		cursor.fCurrentVelX = (FLOAT(m_display.dwCurrentRefreshRate) / dwLogicalPixelsX);
	
	if (dwLogicalPixelsY > 0)
		cursor.fCurrentVelY = (FLOAT(m_display.dwCurrentRefreshRate) / dwLogicalPixelsY);

	if (m_display.dwInitialRefreshRate == m_display.dwCurrentRefreshRate)
	{	// Ensure InitialVel is initialized and same as CurrentVel...
		cursor.fInitialVelX = cursor.fCurrentVelX;
		cursor.fInitialVelY = cursor.fCurrentVelY;
	}

	DDrawDebugLog("Current velocity [X = %.4f; Y = %.4f]", cursor.fCurrentVelX, cursor.fCurrentVelY);
	DDrawDebugLog("Display velocity [X = %.4f; Y = %.4f]", cursor.fInitialVelX, cursor.fInitialVelY);
	return True;
}

Bool CDirectDraw7::updateWindowStyles()
{
	DDrawDebugLog("Setting window styles...");

	const DxEmu::ApplicationInfo& applicationInfo = DxEmu::ApplicationInfo::getInstance();
	const DxEmu::Config& config = applicationInfo.config;

	const DWORD dwStyle = ::GetWindowLongPtr(m_window.hWnd, GWL_STYLE); DDrawWinCheckError();
	const DWORD dwStyleEx = ::GetWindowLongPtr(m_window.hWnd, GWL_EXSTYLE); DDrawWinCheckError();

	if ((dwStyle == m_window.dwStyle) && (dwStyleEx == m_window.dwStyleEx))
		return True;

	m_window.dwStyle = dwStyle;
	m_window.dwStyleEx = dwStyleEx;

	if (isWindowedMode())
	{
		// http://msdn.microsoft.com/en-us/library/windows/desktop/ms632600%28v=vs.85%29.aspx
		m_window.dwStyle &= ~(WS_POPUP | WS_DLGFRAME | WS_SIZEBOX);
		m_window.dwStyle |= (WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_OVERLAPPED);

	#if !DDRAW_INGAME_RENDER
		m_window.dwStyle |= WS_CLIPCHILDREN;
	#endif // DDRAW_INGAME_RENDER

		m_window.dwStyleEx &= ~(WS_EX_APPWINDOW | WS_EX_TOPMOST);
		m_window.dwStyleEx |= (WS_EX_WINDOWEDGE);

		// WS_SIZEBOX omitted: game crashes on resize.
	}
	else
	{
		m_window.dwStyle &= ~(WS_DLGFRAME | WS_SIZEBOX);
		m_window.dwStyle |= (WS_POPUP | WS_CLIPCHILDREN | WS_CLIPSIBLINGS | WS_MINIMIZEBOX | WS_SYSMENU);

		m_window.dwStyleEx &= ~(WS_EX_WINDOWEDGE);
		m_window.dwStyleEx |= (WS_EX_APPWINDOW);
	}

	if (((m_window.dwClassStyle & CS_OWNDC) != CS_OWNDC) && ((m_window.dwClassStyle & CS_CLASSDC) != CS_CLASSDC))
		m_window.dwStyleEx |= WS_EX_LAYERED;
	
	::SetWindowLongPtr(m_window.hWnd, GWL_STYLE, m_window.dwStyle); DDrawWinCheckError();
	::SetWindowLongPtr(m_window.hWnd, GWL_EXSTYLE, m_window.dwStyleEx); DDrawWinCheckError();

	// tell Windows to refresh our window's style (apply thinner frame).
	sendMsgWindowPos(0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_FRAMECHANGED);

	return True;
}

Bool CDirectDraw7::initializeRenderOverlay()
{
	if (m_window.hWnd == NULL)
		return False;

	if ((m_window.hRenderWnd != NULL) && ::IsWindow(m_window.hRenderWnd))
		return True;

	const DxEmu::ApplicationInfo& applicationInfo = DxEmu::ApplicationInfo::getInstance();
	const HINSTANCE hInstance = applicationInfo.hInstance;

	WNDCLASSEXA windowClass = {0};
	windowClass.cbSize = sizeof(windowClass);
	windowClass.style = CS_OWNDC | CS_HREDRAW | CS_VREDRAW;
	windowClass.lpfnWndProc = ::DefWindowProcA;
	windowClass.hInstance = hInstance;
	windowClass.hbrBackground = (HBRUSH)::GetStockObject(NULL_BRUSH);
	windowClass.lpszClassName = "DxEmuRenderOverlay";

	::RegisterClassExA(&windowClass);

	m_window.hRenderWnd = ::CreateWindowExA(
		WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW | WS_EX_LAYERED | WS_EX_TRANSPARENT,
		windowClass.lpszClassName,
		"DxEmu Render Overlay",
		WS_POPUP,
		0, 0, 1, 1,
		m_window.hWnd,
		NULL,
		hInstance,
		NULL);

	if (m_window.hRenderWnd == NULL)
	{
		DDrawErrorLog("Cannot create render overlay!");
		return False;
	}

	m_window.bOverlayPositioned = FALSE;

	if ((::GetClassLongPtr(m_window.hRenderWnd, GCL_STYLE) & CS_OWNDC) == 0)
		DDrawErrorLog("Render overlay lacks CS_OWNDC style!");

	::SetLayeredWindowAttributes(m_window.hRenderWnd, 0, 255, LWA_ALPHA);

	return True;
}

Bool CDirectDraw7::updateRenderOverlay()
{
	if ((m_window.hWnd == NULL) || (m_window.hRenderWnd == NULL) || !::IsWindow(m_window.hRenderWnd))
		return False;

	RECT clientRect = {0};
	::GetClientRect(m_window.hWnd, &clientRect);

	POINT topLeft = {0, 0};
	::ClientToScreen(m_window.hWnd, &topLeft);

	const INT width = clientRect.right - clientRect.left;
	const INT height = clientRect.bottom - clientRect.top;
	const HWND zOrder = HWND_TOP;
	const BOOL bTopmost = (zOrder == HWND_TOPMOST);

	// Skip the SetWindowPos call when the overlay already has this geometry.
	// WM_WINDOWPOSCHANGED arrives often with an unchanged client rectangle.
	if (m_window.bOverlayPositioned && (m_window.bOverlayTopmost == bTopmost) &&
		(m_window.rOverlayRect.left == topLeft.x) && (m_window.rOverlayRect.top == topLeft.y) &&
		(m_window.rOverlayRect.right == topLeft.x + width) && (m_window.rOverlayRect.bottom == topLeft.y + height))
		return True;

	if (!::SetWindowPos(m_window.hRenderWnd, zOrder, topLeft.x, topLeft.y, width, height,
		SWP_NOACTIVATE | SWP_SHOWWINDOW))
		return False;

	m_window.rOverlayRect.left = topLeft.x;
	m_window.rOverlayRect.top = topLeft.y;
	m_window.rOverlayRect.right = topLeft.x + width;
	m_window.rOverlayRect.bottom = topLeft.y + height;
	m_window.bOverlayTopmost = bTopmost;
	m_window.bOverlayPositioned = TRUE;

	return True;
}

Bool CDirectDraw7::updateWindowCaption()
{
	CHAR szBuffer[1024];

	sprintf_s(szBuffer, sizeof(szBuffer), "DDrawEmu: %s [%d-%d-%d-%d] | %s",
		m_window.szCaption, m_window.iPosX, m_window.iPosY, m_window.dwWidth, m_window.dwHeight, m_renderInfo.frameRate.currentString);

	::SetWindowText(m_window.hWnd, szBuffer);
	return True;
}

Bool CDirectDraw7::setStatusBarText(Int32u partIndex, const Char* text)
{
#if !DDRAW_INGAME_RENDER
	::SendMessage(m_window.statusBar.hWnd, SB_SETTEXT, MAKEWPARAM(partIndex, SBT_POPOUT), reinterpret_cast<LPARAM>(text));
#else

#endif // DDRAW_INGAME_RENDER

	return True;
}

Bool CDirectDraw7::setStatusBarParts()
{
	WindowInfo::StatusBar& statusBar = m_window.statusBar;

#if !DDRAW_INGAME_RENDER
	RECT rClientRect;
	::GetClientRect(statusBar.hWnd, &rClientRect);

	const DWORD dwWidth = GetRectWidth(&rClientRect);
	const FLOAT fPercent = (FLOAT(dwWidth) / 100);
	
	DWORD dwTotalWidth = 0;
	
	//statusBar.dwPartsCount = 0;
	for (Int32u i = 0; i < statusBar.dwPartsCount; /*(GetArrayLength(statusBar.dwPartsPercent) - 1);*/ i++)
	{
		statusBar.dwPartsList[i] = dwTotalWidth + INT(fPercent * statusBar.dwPartsPercent[i]);
		dwTotalWidth = statusBar.dwPartsList[i];
		//statusBar.dwPartsCount++;

		//if (statusBar.dwPartsPercent[i + 1] == 0)
		//	break;
	}

	statusBar.dwPartsList[statusBar.dwPartsCount] = dwWidth; // last one

	::SendMessage(statusBar.hWnd, SB_SETPARTS, static_cast<WPARAM>(statusBar.dwPartsCount), reinterpret_cast<LPARAM>(statusBar.dwPartsList));
#else

#endif // DDRAW_INGAME_RENDER

	return True;
}

Bool CDirectDraw7::setWindowTransparency(Int32u alpha)
{
	if ((m_window.dwStyleEx & WS_EX_LAYERED) == WS_EX_LAYERED)
		::SetLayeredWindowAttributes(m_window.hWnd, 0, BYTE((255 * alpha) / 100), LWA_ALPHA);

	return True;
}

Bool CDirectDraw7::setFrameRateLimit(Int32u maximumValue)
{
	RenderInfo::FrameRateInfo& frameRate = m_renderInfo.frameRate;

	LARGE_INTEGER liFrequency;
	::QueryPerformanceFrequency(&liFrequency);
	frameRate.counterFrequency = liFrequency.QuadPart;
	frameRate.counterDivisor = (frameRate.counterFrequency / 1000);// from sec to msec
	frameRate.initialCounter = 0;
	frameRate.previousCounter = 0;

	frameRate.currentValue = 0.0f;
	frameRate.forcedValue = maximumValue;
	frameRate.totalCount = 0;
	frameRate.totalTime = 0;
	frameRate.timePerFrame = (1000 / frameRate.forcedValue);

	return True;
}

LRESULT CALLBACK CDirectDraw7::mouseHookProcedure(INT nCode, WPARAM wParam, LPARAM lParam)
{
	if ((nCode < 0) || (nCode != HC_ACTION))
		return ::CallNextHookEx(NULL, nCode, wParam, lParam);

	DDrawDebugLog("Receiving hook...");

	LPMSLLHOOKSTRUCT hookData = reinterpret_cast<LPMSLLHOOKSTRUCT>(lParam);

	LRESULT hResult = 1;
	BOOL bProcessed = FALSE;
	
#if 0
	if (::PtInRect(&g_rWindowArea, hookData->pt))
	{
		ULong mouseIndex = g_mouseIndex++;
		MouseInfo& mouseInfo = g_mouseMessages[mouseIndex];
		if (g_mouseIndex >= GetArrayLength(g_mouseMessages))
			g_mouseIndex = 0;

		mouseInfo.pCursorPos = hookData->pt;
		mouseInfo.uCursorMsg = wParam;

		DDrawDebugLog("Cursor: %dx%d", mouseInfo.pCursorPos.x, mouseInfo.pCursorPos.y);
		bProcessed = TRUE;
	}
#endif

	if (bProcessed == FALSE)
		hResult = ::CallNextHookEx(NULL, nCode, wParam, lParam);

	return hResult;
}

LRESULT CALLBACK CDirectDraw7::windowProcedure(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
	DDrawDebugLog("Entering window procedure [hWnd = 0x%p; uMsg = 0x%.8u; wParam = 0x%.8u; lParam = 0x%.8u]",
		hWnd, uMsg, wParam, lParam);

	DxEmu::ApplicationInfo& applicationInfo = DxEmu::ApplicationInfo::getInstance();
	DxEmu::Config& config = applicationInfo.config;

	LRESULT hResult = 0;

	#define WndCallOriginal() \
		do \
		{ \
			if (windowInfo.wndProc != NULL) \
			{ \
				DDrawDebugLog("Calling host's window procedure..."); \
				hResult = windowInfo.wndProc(hWnd, uMsg, wParam, lParam); \
			} \
		} while (0)

	#define WndCallDefault() \
		do \
		{ \
			DDrawDebugLog("Calling default window procedure..."); \
			hResult = ::DefWindowProc(hWnd, uMsg, wParam, lParam); \
		} while (0)

// 	WindowInfo::UserData* windowData = reinterpret_cast<WindowInfo::UserData*>(::GetWindowLongPtr(hWnd, GWL_USERDATA));
// 	if ((windowData == NULL) || (windowData->securityMarker != WindowInfo::UserData::SecurityMarker))
// 	{
// 		DDrawErrorLog("Cannot process message, missing window data!");
// 		WndCallDefault();
// 		return hResult;
// 	}

	CDirectDraw7* directDraw = CDirectDraw7::getCurrentInstance();

	if ((directDraw == NULL) || (hWnd != directDraw->m_window.hWnd))
	{
		DDrawDebugLog("Not interested in the message...");
		WndCallDefault();
		return hResult;
	}
	
	//::SetWindowLongPtr(hWnd, GWL_USERDATA, reinterpret_cast<LONG>(windowData->lpUserData));

	BOOL bProcessed = FALSE;
	BOOL bOriginal = FALSE;

#if DXEMU_DEBUG_WM_LOG
	#define WMCase(Msg) case Msg: { DDrawDebugLog("Processing message %s...", #Msg);
#else
	#define WMCase(Msg) case Msg: {
#endif

	WindowInfo& windowInfo = directDraw->m_window;
	switch (uMsg)
	{
		WMCase(WM_NULL)
			bProcessed = TRUE;
			hResult = (bProcessed ? 0 : -1);
			break;
		}
		WMCase(WM_SIZE)
			DxEmu::debugLog("DirectDraw", "WM_SIZE: wParam=%u lParam=%ld IsIconic=%d", (unsigned)wParam, (long)lParam, ::IsIconic(hWnd));
			if (wParam == SIZE_MINIMIZED)
			{
				directDraw->m_window.bMinimized = TRUE;
			}
			else if (wParam == SIZE_RESTORED)
			{
				directDraw->m_window.bMinimized = FALSE;
				directDraw->m_window.bForceRedraw = TRUE;
				::InvalidateRect(hWnd, NULL, TRUE);
				::UpdateWindow(hWnd);
			}
			// Forward WM_SIZE to the game (like DDrawCompat), so it can pause and
			// release/restore its surfaces correctly on minimize/restore.
			bProcessed = FALSE;
			hResult = 0;
			break;
		}

		WMCase(WM_ACTIVATEAPP)
			DxEmu::debugLog("DirectDraw", "WM_ACTIVATEAPP: wParam=%ld bMinimized=%d", (long)wParam, (int)directDraw->m_window.bMinimized);
			if (wParam == 0)
			{
				// App deactivated: do not pause rendering; keep the last frame on screen.
				directDraw->m_window.bForceRedraw = TRUE;
			}
			else
			{
				directDraw->m_window.bForceRedraw = TRUE;
				::InvalidateRect(hWnd, NULL, TRUE);
				::UpdateWindow(hWnd);
			}
			bProcessed = FALSE;
			hResult = 0;
			break;
		}

		WMCase(WM_ACTIVATE)
			DxEmu::debugLog("DirectDraw", "WM_ACTIVATE: wParam=0x%08X (lo=%u hi=%u) lParam=%ld bMinimized=%d", (unsigned)wParam, (unsigned)LOWORD(wParam), (unsigned)HIWORD(wParam), (long)lParam, (int)directDraw->m_window.bMinimized);
			if (LOWORD(wParam) != WA_INACTIVE)
			{
				directDraw->m_window.bMinimized = FALSE;
				directDraw->m_window.bForceRedraw = TRUE;
			}
			// Always forward to the game, like DDrawCompat does.
			bProcessed = FALSE;
			hResult = 0;
			break;
		}

		WMCase(WM_NCACTIVATE)
			DxEmu::debugLog("DirectDraw", "WM_NCACTIVATE: wParam=%ld lParam=%ld bMinimized=%d", (long)wParam, (long)lParam, (int)directDraw->m_window.bMinimized);
			bProcessed = FALSE;
			hResult = 0;
			break;
		}

		WMCase(WM_SYSCOMMAND)
			DxEmu::debugLog("DirectDraw", "WM_SYSCOMMAND: wParam=0x%08X lParam=%ld", (unsigned)wParam, (long)lParam);
			if ((wParam & 0xFFF0) == SC_MINIMIZE)
			{
				DxEmu::debugLog("DirectDraw", "SC_MINIMIZE received - handling directly");
				hResult = ::DefWindowProc(hWnd, uMsg, wParam, lParam);
				bProcessed = TRUE;
				break;
			}
			bProcessed = FALSE;
			hResult = 0;
			break;
		}
		WMCase(WM_DDRAW_INIT)
			assert(lParam == WM_DDRAW_INIT);

			//TrackMouseEvent
			if (windowInfo.hCursor != NULL)
				::SetCursor(windowInfo.hCursor);

			//::ShowCursor(TRUE);
			//::ClipCursor(NULL);

			::EnableWindow(windowInfo.hWnd, TRUE);

			//::SetCapture(windowInfo.hWnd);
			::InvalidateRect(windowInfo.hWnd, NULL, TRUE);
			::UpdateWindow(windowInfo.hWnd);

			//::SetWindowsHookEx(WH_MOUSE_LL, mouseHookProcedure, g_hInstance, 0);

			POINT& pWindowCenter = windowInfo.pCenterPos;
			::SetCursorPos(pWindowCenter.x, pWindowCenter.y);

			windowInfo.cursor.fPosX = FLOAT(pWindowCenter.x);
			windowInfo.cursor.fPosY = FLOAT(pWindowCenter.y);

		#if 0
			#ifndef HID_USAGE_PAGE_GENERIC
				#define HID_USAGE_PAGE_GENERIC ((USHORT) 0x01)
			#endif
			#ifndef HID_USAGE_GENERIC_MOUSE
				#define HID_USAGE_GENERIC_MOUSE ((USHORT) 0x02)
			#endif


			RAWINPUTDEVICE Rid[1];
			Rid[0].usUsagePage = HID_USAGE_PAGE_GENERIC; 
			Rid[0].usUsage = HID_USAGE_GENERIC_MOUSE; 
			Rid[0].dwFlags = RIDEV_INPUTSINK | RIDEV_NOLEGACY;   
			Rid[0].hwndTarget = windowInfo.hWnd;
			::RegisterRawInputDevices(Rid, 1, sizeof(Rid[0]));
		#endif

			bProcessed = TRUE;
			hResult = 0;
			break;
		}
		WMCase(WM_INPUT)
			
			// Taking Advantage of High-Definition Mouse Movement
			// http://msdn.microsoft.com/en-us/library/windows/desktop/ee418864%28v=vs.85%29.aspx
		
		#if 0
			// TODO: PhysicalToLogicalPoint and LogicalToPhysicalPoint 

			RAWINPUT rawInput;
			UINT dwSize = sizeof(rawInput);

			::GetRawInputData(reinterpret_cast<HRAWINPUT>(lParam), RID_INPUT, &rawInput, &dwSize, sizeof(RAWINPUTHEADER));
        
			if ((dwSize != 0) && (rawInput.header.dwType == RIM_TYPEMOUSE))
			{	
				RAWMOUSE& rawMouse = rawInput.data.mouse;

				FLOAT& fCursorXPos = windowInfo.cursor.fPosX;
				FLOAT& fCursorYPos = windowInfo.cursor.fPosY;

				if ((rawMouse.usFlags & MOUSE_ATTRIBUTES_CHANGED) == MOUSE_ATTRIBUTES_CHANGED)
				{
					DDrawDebugLog("Skipped...");
				}
				else if ((rawMouse.usFlags & MOUSE_MOVE_RELATIVE) == MOUSE_MOVE_RELATIVE)
				{
					//DDrawDebugLog("Relative...");
					if (rawMouse.lLastX != 0)
						fCursorXPos += ((FLOAT(rawMouse.lLastX) * windowInfo.cursor.fVelX) /*+ 0.5f*/);

					if (rawMouse.lLastY != 0)
						fCursorYPos += ((FLOAT(rawMouse.lLastY) * windowInfo.cursor.fVelY) /*+ 0.5f*/);
				}
				else if ((rawMouse.usFlags & MOUSE_MOVE_ABSOLUTE) == MOUSE_MOVE_ABSOLUTE)
				{
					//DDrawDebugLog("Absolute...");
					POINT& pWindowCenter = windowInfo.pCenterPos;
					fCursorXPos = FLOAT(pWindowCenter.x + rawMouse.lLastX);
					fCursorYPos = FLOAT(pWindowCenter.y + rawMouse.lLastY);
				}

				DDrawDebugLog("Cursor: [%f x %f]", fCursorXPos, fCursorYPos);
			}

			if ((wParam == RIM_INPUT) || (wParam == RIM_INPUTSINK))
				bOriginal = TRUE;
		#endif
			break;
		}
		WMCase(WM_KILLFOCUS)
			DxEmu::debugLog("DirectDraw", "WM_KILLFOCUS: wParam=%ld bMinimized=%d", (long)wParam, (int)directDraw->m_window.bMinimized);
			// Games use focus changes to enable or release keyboard input.
			bOriginal = TRUE;
			break;
		}
		WMCase(WM_SETFOCUS)
			DxEmu::debugLog("DirectDraw", "WM_SETFOCUS: wParam=%ld bMinimized=%d", (long)wParam, (int)directDraw->m_window.bMinimized);
			directDraw->m_window.bMinimized = FALSE;
			directDraw->m_window.bForceRedraw = TRUE;
			::InvalidateRect(hWnd, NULL, TRUE);
			bOriginal = TRUE;
			break;
		}
		WMCase(WM_LBUTTONDOWN)
			hResult = (bProcessed ? 0 : -1);
			break;
		}
		WMCase(WM_LBUTTONUP)
			hResult = (bProcessed ? 0 : -1);
			break;
		}
		WMCase(WM_RBUTTONDOWN)

			hResult = (bProcessed ? 0 : -1);
			break;
		}
		WMCase(WM_RBUTTONUP)

			hResult = (bProcessed ? 0 : -1);
			break;
		}
		WMCase(WM_MOUSEMOVE)

			windowInfo.cursor.fPosX = FLOAT(LOWORD(lParam));
			windowInfo.cursor.fPosY = FLOAT(HIWORD(lParam));

		#if DDRAW_DEBUG
			DDrawDebugLog("Cursor: [%f x %f]", windowInfo.cursor.fPosX, windowInfo.cursor.fPosY);
		#endif

			WndCallOriginal();
			bProcessed = TRUE;
			hResult = (bProcessed ? 0 : -1);
			break;
		}
		WMCase(WM_MOVE)

			bProcessed = TRUE;
			hResult = (bProcessed ? 0 : -1);
			break;
		}
		WMCase(WM_MOVING)

			bProcessed = TRUE;
			hResult = (bProcessed ? TRUE : FALSE);
			break;
		}
		WMCase(WM_NCCALCSIZE)

			if (wParam == TRUE)
			{
				LPNCCALCSIZE_PARAMS params = reinterpret_cast<LPNCCALCSIZE_PARAMS>(lParam);
				RECT oldClient = params->rgrc[2];
				RECT oldWindow = params->rgrc[1];
				RECT newWindow = params->rgrc[0];

				// Only adjust when the window rect hasn't changed (style-only change).
				const bool isStyleChange = (newWindow.left == oldWindow.left && newWindow.top == oldWindow.top &&
				                            newWindow.right == oldWindow.right && newWindow.bottom == oldWindow.bottom);

				if (isStyleChange)
				{
					// Let DefWindowProc calculate the new (thinner) client area.
					hResult = ::DefWindowProc(hWnd, uMsg, wParam, lParam);
					// Restore the original client size so rendering doesn't break.
					const INT oldWidth = oldClient.right - oldClient.left;
					const INT oldHeight = oldClient.bottom - oldClient.top;
					params->rgrc[0].right = params->rgrc[0].left + oldWidth;
					params->rgrc[0].bottom = params->rgrc[0].top + oldHeight;
					bProcessed = TRUE;
					break;
				}
			}

			WndCallDefault();
			bProcessed = TRUE;
			hResult = (bProcessed ? 0 : -1);
			break;
		}
		WMCase(WM_WINDOWPOSCHANGING)

			LPWINDOWPOS windowPos = reinterpret_cast<LPWINDOWPOS>(lParam);
			Bool allowMove = ((windowPos->flags & SWP_NOMOVE) != SWP_NOMOVE);
			Bool allowSize = ((windowPos->flags & SWP_NOSIZE) != SWP_NOSIZE);

			if (windowInfo.uExpectedMsg == WM_WINDOWPOSCHANGING)
			{
				windowInfo.uExpectedMsg = WM_WINDOWPOSCHANGED;
			}
			else
			{
							if (!config.window.allowMovement)
				allowMove = False;

			if (!config.window.allowProgrammaticResize)
				allowSize = False;
			}

			if (!allowMove)
				windowPos->flags |= SWP_NOMOVE;

			if (!allowSize)
				windowPos->flags |= SWP_NOSIZE;

			bProcessed = TRUE;
			hResult = (bProcessed ? 0 : -1);
			break;
		}
		WMCase(WM_WINDOWPOSCHANGED)

			LPWINDOWPOS windowPos = reinterpret_cast<LPWINDOWPOS>(lParam);
			Bool allowMove = ((windowPos->flags & SWP_NOMOVE) != SWP_NOMOVE);
			Bool allowSize = ((windowPos->flags & SWP_NOSIZE) != SWP_NOSIZE);

			if (windowInfo.uExpectedMsg == WM_WINDOWPOSCHANGED)
			{
				windowInfo.uExpectedMsg = 0;
			}
			else
			{
				if (!config.window.allowMovement)
					allowMove = False;

				if (!config.window.allowProgrammaticResize)
					allowSize = False;
			}


			if (allowMove)
			{
				directDraw->updateWindowCoords();
			} else windowPos->flags |= SWP_NOMOVE;

			if (allowSize)
			{
				if (!allowMove)
					directDraw->updateWindowCoords();

				directDraw->updateViewport();
			} else windowPos->flags |= SWP_NOSIZE;

			directDraw->updateRenderOverlay();

			bProcessed = TRUE;
			hResult = (bProcessed ? 0 : -1);
			break;
		}
		/*WMCase(WM_GETMINMAXINFO)
		 *
			bProcessed = TRUE;
			break;
		}*/
		/*WMCase(WM_NOTIFY)
		 *
			LPNMHDR nmHdr = reinterpret_cast<LPNMHDR>(lParam);
			
			switch (nmHdr->code)
			{
				case NM_CUSTOMDRAW:
				{
					bProcessed = TRUE;
					break;
				}
			}
			bProcessed = FALSE;
			break;
		}*/
		WMCase(WM_PAINT)

		#if 0  // !DDRAW_USE_RENDER_THREAD
			if (directDraw->m_primarySurface != NULL)
			{
				CDirectDrawSurface7* primarySurface = directDraw->m_primarySurface;
				
				if (!primarySurface->hasCaps(DDSCAPS_FLIP))
				{
					directDraw->renderFrame();
				}
				bProcessed = TRUE;
			} else bProcessed = FALSE;
		#endif // DDRAW_USE_RENDER_THREAD

			hResult = (bProcessed ? 0 : -1);
			break;
		}
		WMCase(WM_ERASEBKGND)

			bProcessed = TRUE; // Avoid erasing background...
			hResult = (bProcessed ? -1 : 0);
			break;
		}
		WMCase(WM_SETCURSOR)
	
			bProcessed = FALSE;
			hResult = (bProcessed ? TRUE : FALSE);
			break;
		}
	}
	#undef WMCase

	if ((bOriginal == TRUE) || (bProcessed == FALSE))
		WndCallOriginal();

	#undef WndCallOriginal
	#undef WndCallDefault

	//::SetWindowLongPtr(hWnd, GWL_USERDATA, reinterpret_cast<LONG>(windowData));
	DDrawDebugLog("Exiting window procedure with result %d.\n", hResult);
	return hResult;
}


CDirectDraw7::RenderDevice& CDirectDraw7::getRenderDevice(Int32u index)
{
	return m_renderDeviceList[index - 1];
}

#if DDRAW_DIRECT3D && !DDRAW_OPENGL
void CDirectDraw7::destroySurfaceD3D9Resources()
{
	LockMutex(&m_surfaceList.csLockGuard);
	CDirectDrawSurface7* surface = m_surfaceList.firstEntry;
	while (surface != NULL)
	{
		surface->destroyD3D9Resources();
		surface = surface->m_listEntry.next;
	}
	UnlockMutex(&m_surfaceList.csLockGuard);
}

Bool CDirectDraw7::recreateSurfaceD3D9Resources()
{
	Bool result = True;
	LockMutex(&m_surfaceList.csLockGuard);
	CDirectDrawSurface7* surface = m_surfaceList.firstEntry;
	while (surface != NULL)
	{
		if (!surface->createD3D9Resources())
		{
			DDrawErrorLog("Unable to recreate D3D9 surface resources!");
			result = False;
		}
		surface = surface->m_listEntry.next;
	}
	UnlockMutex(&m_surfaceList.csLockGuard);
	return result;
}

Bool CDirectDraw7::resetD3D9Device(RenderDevice& renderDevice)
{
	if (renderDevice.lpD3DDevice == NULL)
		return False;

	destroySurfaceD3D9Resources();

	updateD3D9PresentParams(renderDevice);

	HRESULT hr = renderDevice.lpD3DDevice->Reset(&renderDevice.d3dPresentParams);
	if (FAILED(hr))
	{
		DDrawErrorLog("resetD3D9Device: Reset failed hr=0x%08X", (unsigned)hr);
		return False;
	}

	if (!recreateSurfaceD3D9Resources())
	{
		DDrawErrorLog("resetD3D9Device: recreateSurfaceD3D9Resources failed");
		return False;
	}

	updateViewport();
	return True;
}

void CDirectDraw7::updateD3D9PresentParams(RenderDevice& renderDevice)
{
	// Like DDrawCompat, present fullscreen in a borderless window (windowed swap
	// chain) when fullscreen is forced. This avoids exclusive fullscreen device
	// loss on focus loss/minimize, which caused stale/missing overlays.
	const DxEmu::ApplicationInfo& applicationInfo = DxEmu::ApplicationInfo::getInstance();
	const Bool borderlessFullscreen = applicationInfo.config.window.forceFullscreen ? TRUE : FALSE;
	const Bool windowed = (isWindowedMode() || borderlessFullscreen) ? TRUE : FALSE;
	renderDevice.d3dPresentParams.Windowed = windowed ? TRUE : FALSE;

	const DWORD width = windowed
		? ((m_window.backbuffer.dwWidth != 0) ? m_window.backbuffer.dwWidth : m_display.dwCurrentWidth)
		: ((m_display.dwCurrentWidth != 0) ? m_display.dwCurrentWidth : m_display.dwInitialWidth);
	const DWORD height = windowed
		? ((m_window.backbuffer.dwHeight != 0) ? m_window.backbuffer.dwHeight : m_display.dwCurrentHeight)
		: ((m_display.dwCurrentHeight != 0) ? m_display.dwCurrentHeight : m_display.dwInitialHeight);

	renderDevice.d3dPresentParams.BackBufferWidth = width;
	renderDevice.d3dPresentParams.BackBufferHeight = height;
	renderDevice.d3dPresentParams.BackBufferFormat = renderDevice.d3dDisplayMode.Format;
	renderDevice.d3dPresentParams.FullScreen_RefreshRateInHz = windowed ? 0 : m_display.dwCurrentRefreshRate;
}
#endif // DDRAW_DIRECT3D

#if !DDRAW_PROXY
extern "C" BOOL STDCALL DDrawEmuTestResetD3D9Device()
{
#if DDRAW_DIRECT3D && !DDRAW_OPENGL
	CDirectDraw7* directDraw = CDirectDraw7::getCurrentInstance();
	if (directDraw == NULL)
		return FALSE;
	directDraw->initializeRenderingDevice();
	if (!directDraw->acquireRenderDevice(CDirectDraw7::PrimaryDeviceIndex))
		return FALSE;

	const Bool result = directDraw->resetD3D9Device(directDraw->getRenderDevice(CDirectDraw7::PrimaryDeviceIndex));
	directDraw->releaseRenderDevice();
	return result ? TRUE : FALSE;
#else
	return FALSE;
#endif
}

extern "C" BOOL STDCALL DDrawEmuTestGetD3D9PresentParams(DWORD* windowed, DWORD* width, DWORD* height, DWORD* refreshRate)
{
#if DDRAW_DIRECT3D && !DDRAW_OPENGL
	CDirectDraw7* directDraw = CDirectDraw7::getCurrentInstance();
	if (directDraw == NULL)
		return FALSE;

	return directDraw->getD3D9PresentParams(windowed, width, height, refreshRate);
#else
	return FALSE;
#endif
}

extern "C" DWORD STDCALL DDrawEmuTestGetFramebufferPixel()
{
#if DDRAW_OPENGL && !DDRAW_PROXY
	CDirectDraw7* directDraw = CDirectDraw7::getCurrentInstance();
	if (directDraw == NULL)
		return 0;

	return directDraw->getFramebufferPixel();
#else
	return 0;
#endif
}
#else
extern "C" BOOL STDCALL DDrawEmuTestResetD3D9Device()
{
	return FALSE;
}

extern "C" BOOL STDCALL DDrawEmuTestGetD3D9PresentParams(DWORD* windowed, DWORD* width, DWORD* height, DWORD* refreshRate)
{
	(void)windowed; (void)width; (void)height; (void)refreshRate;
	return FALSE;
}

extern "C" DWORD STDCALL DDrawEmuTestGetFramebufferPixel()
{
	return 0;
}
#endif // !DDRAW_PROXY


Bool CDirectDraw7::acquireRenderDevice(Int32u deviceIndex)
{
	const DWORD dwThreadId = ::GetCurrentThreadId();
	DWORD dwAttemptCount = 0;
	DWORD dwMaxAttemptCount = SHRT_MAX;

	Int32u startIndex;
	if (deviceIndex > 0)
	{
		if ((deviceIndex - 1) >= GetArrayLength(m_renderDeviceList))
			deviceIndex = 1;
		
		startIndex = (deviceIndex - 1);
	} else startIndex = 0; 

	// determine if this thread has already some render device acquired
	for (Int32u i = startIndex; i < GetArrayLength(m_renderDeviceList); i++)
	{
		RenderDevice& renderDevice = m_renderDeviceList[i];
		if (renderDevice.dwOwnerThreadId == dwThreadId)
		{
			AtomicInc(&renderDevice.lLockCounter);
			return True;
		}
	}

	// find available render device
	do
	{
		for (Int32u i = startIndex; i < GetArrayLength(m_renderDeviceList); i++)
		{
			RenderDevice& renderDevice = m_renderDeviceList[i];
			if (renderDevice.dwOwnerThreadId != 0)
			{
				// already taken by another thread
				if (deviceIndex == 0)
					continue; // try next one
				else break; // user is requesting specific device
			}

			LockMutex(&renderDevice.csLockGuard);

#if DDRAW_OPENGL
			GLRenderContext* renderContext = renderDevice.renderContext;
			if (renderContext == NULL)
			{
				UnlockMutex(&renderDevice.csLockGuard);
				return False;
			}
#endif // DDRAW_OPENGL

#if !DDRAW_OPENGL
			if (renderDevice.lpD3DDevice == NULL)
			{
				UnlockMutex(&renderDevice.csLockGuard);
				return False;
			}
			HRESULT coop = renderDevice.lpD3DDevice->TestCooperativeLevel();
			DxEmu::debugLog("DirectDraw", "acquireRenderDevice: coop=0x%08X", (unsigned)coop);
			if (coop == D3DERR_DEVICELOST)
			{
				DDrawErrorLog("acquireRenderDevice: device lost, recreating device");
				destroySurfaceD3D9Resources();
				if (renderDevice.lpD3DDevice != NULL)
				{
					renderDevice.lpD3DDevice->Release();
					renderDevice.lpD3DDevice = NULL;
				}
				renderDevice.bInitialized = FALSE;
				Bool ok = initializeRenderingDevice();
				DDrawErrorLog("acquireRenderDevice: recreate ok=%d", (int)ok);
				if (!ok)
				{
					UnlockMutex(&renderDevice.csLockGuard);
					return False;
				}
				coop = D3D_OK;
			}
			// Attempt recovery on any non-OK state, not just DEVICENOTRESET.
			if (coop != D3D_OK)
			{
				DDrawErrorLog("acquireRenderDevice: attempting reset on coop=0x%08X", (unsigned)coop);
				if (!isWindowedMode())
				{
					if (SUCCEEDED(RenderDevice::lpD3D->GetAdapterDisplayMode(D3DADAPTER_DEFAULT, &renderDevice.d3dDisplayMode)))
					{
						m_display.dwCurrentWidth = renderDevice.d3dDisplayMode.Width;
						m_display.dwCurrentHeight = renderDevice.d3dDisplayMode.Height;
						m_display.dwCurrentRefreshRate = renderDevice.d3dDisplayMode.RefreshRate;
					}
				}
				if (!resetD3D9Device(renderDevice))
				{
					DDrawErrorLog("acquireRenderDevice: reset failed");
					UnlockMutex(&renderDevice.csLockGuard);
					return False;
				}
				DDrawErrorLog("acquireRenderDevice: reset succeeded");
			}
#endif // DDRAW_OPENGL

		#if !DDRAW_NO_LOCK_MSG
			if (/*(renderDevice.lLockCounter >= 1) || */((renderDevice.dwOwnerThreadId != 0) && (renderDevice.dwOwnerThreadId != dwThreadId)))
				DDrawErrorLog("Acquiring already acquired render device! [OwnerThreadId = 0x%p; CurrentThreadId = 0x%p]", renderDevice.dwOwnerThreadId, dwThreadId);
			else DDrawDebugLog("Acquiring render device [ThreadId = 0x%p]", dwThreadId);
		#endif // DDRAW_NO_LOCK_MSG

			renderDevice.dwOwnerThreadId = dwThreadId;
			AtomicInc(&renderDevice.lLockCounter);

#if DDRAW_OPENGL
			renderContext->bind();
#endif // DDRAW_OPENGL
			return True;
		}

		Sleep(1);
	} while ((++dwAttemptCount) < dwMaxAttemptCount);

	DDrawErrorLog("Unable to acquire render device!");
	return False;
}

Bool CDirectDraw7::releaseRenderDevice()
{
	const DWORD dwThreadId = ::GetCurrentThreadId();

	for (Int32u i = 0; i < GetArrayLength(m_renderDeviceList); i++)
	{
		RenderDevice& renderDevice = m_renderDeviceList[i];
		if (renderDevice.dwOwnerThreadId != dwThreadId)
			continue;

#if DDRAW_OPENGL
		GLRenderContext* renderContext = renderDevice.renderContext;
		if (renderContext == NULL)
			return False;
#endif // DDRAW_OPENGL

#if !DDRAW_NO_LOCK_MSG
		if ((renderDevice.lLockCounter <= 0) || (renderDevice.dwOwnerThreadId == 0))
			DDrawErrorLog("Releasing unacquired render device! [OwnerThreadId = 0x%p; CurrentThreadId = 0x%p]", renderDevice.dwOwnerThreadId, dwThreadId);
		else DDrawDebugLog("Releasing render device [ThreadId = 0x%p]", dwThreadId);
#endif // DDRAW_NO_LOCK_MSG

		if (AtomicDec(&renderDevice.lLockCounter) == 0)
		{
			renderDevice.dwOwnerThreadId = 0;
#if DDRAW_OPENGL
			renderContext->unbind();

#endif // DDRAW_OPENGL
			UnlockMutex(&renderDevice.csLockGuard);
		} else DDrawErrorLog("Multiple locks detected!");

		return True;
	}

	DDrawErrorLog("Unable to release render device!");
	return False;
}

Bool CDirectDraw7::renderFrame()
{

	LARGE_INTEGER liCounterValue;
	::QueryPerformanceCounter(&liCounterValue);
	const Int64u counterValue = liCounterValue.QuadPart;

	RenderInfo::FrameRateInfo& frameRate = m_renderInfo.frameRate;

	if (frameRate.initialCounter != 0)
	{
		frameRate.sliceTime = Int32u((counterValue - frameRate.previousCounter) / frameRate.counterDivisor);
		frameRate.totalTime = Int32u((counterValue - frameRate.initialCounter) / frameRate.counterDivisor);
		
		if (frameRate.totalTime >= 1000)
		{
			frameRate.currentValue = Int32f(frameRate.totalCount);

			sprintf_s(frameRate.currentString, sizeof(frameRate.currentString), "FPS: %.2f (%dms)", frameRate.currentValue, frameRate.totalTime);
			setStatusBarText(2, frameRate.currentString);
			updateWindowCaption();

			frameRate.totalCount = 0;
			frameRate.initialCounter = counterValue;
		}

		if (m_window.bForceRedraw)
		{
			frameRate.previousCounter = counterValue;
		}
		else if (frameRate.sliceTime < frameRate.timePerFrame)
		{
			return 0;
		}
		else frameRate.previousCounter = counterValue;
	}
	else
	{
		frameRate.initialCounter = counterValue;
		frameRate.previousCounter = counterValue;
	}

	CDirectDrawSurface7* primarySurface = m_primarySurface;
	if (primarySurface == NULL)
		return True;

	// Self-correct a stuck minimized flag: if the window is no longer minimized,
	// clear the flag so rendering resumes (some restore paths do not send SIZE_RESTORED).
	if (m_window.bMinimized)
	{
		WINDOWPLACEMENT wp = { sizeof(wp) };
		if (::GetWindowPlacement(m_window.hWnd, &wp) &&
		    wp.showCmd != SW_SHOWMINIMIZED && wp.showCmd != SW_MINIMIZE)
		{
			m_window.bMinimized = FALSE;
			m_window.bForceRedraw = TRUE;
			DxEmu::debugLog("DirectDraw", "renderFrame: cleared stuck bMinimized (showCmd=%d)", (int)wp.showCmd);
			::InvalidateRect(m_window.hWnd, NULL, TRUE);
		}
	}

	// Skip rendering while minimized to avoid hammering a lost device.
	if (m_window.bMinimized)
	{
		DxEmu::debugLog("DirectDraw", "renderFrame: skipped (minimized)");
		return True;
	}

	primarySurface->acquireAccess();

	/*primarySurface->updateBitmapPixels();
	Graphics::Canvas* canvas = primarySurface->m_canvas;
	canvas->drawText(0, 0, frameRate.currentString);
	primarySurface->updateSurfaceRegion(NULL, NULL);*/

	if ((!primarySurface->isSurfaceLocked()) /*&& (primarySurface->hasPixelsChanged())*/)
	{
#if DDRAW_OPENGL
		// Hold the render device for the whole frame: one bind and one unbind per frame.
		if (acquireRenderDevice(PrimaryDeviceIndex))
		{
			primarySurface->renderToFramebuffer(0);

			auto& renderDevice = getRenderDevice(PrimaryDeviceIndex);
			GLRenderContext* renderContext = renderDevice.renderContext;
			renderContext->swapBuffers();

			releaseRenderDevice();
		}
#elif DDRAW_DIRECT3D
		if (acquireRenderDevice(PrimaryDeviceIndex))
		{
			auto& renderDevice = getRenderDevice(PrimaryDeviceIndex);
			HRESULT coop = renderDevice.lpD3DDevice ? renderDevice.lpD3DDevice->TestCooperativeLevel() : E_FAIL;
			DxEmu::debugLog("DirectDraw", "renderFrame: acquired device, coop=0x%08X", (unsigned)coop);
			if (renderDevice.lpD3DDevice != NULL && primarySurface->presentD3D9())
				renderDevice.lpD3DDevice->Present(NULL, NULL, NULL, NULL);

			releaseRenderDevice();
		}
		else
		{
			DxEmu::debugLog("DirectDraw", "renderFrame: acquireRenderDevice failed");
		}
#endif // DDRAW_OPENGL
}

	primarySurface->releaseAccess();

	frameRate.totalCount++;

	m_window.bForceRedraw = FALSE;

#if !DDRAW_INGAME_RENDER
	if (m_window.statusBar.hWnd != NULL)
		::RedrawWindow(m_window.statusBar.hWnd, NULL, NULL, RDW_ERASE | RDW_FRAME | RDW_INVALIDATE | RDW_ALLCHILDREN);

	if (m_window.progressBar.hWnd != NULL)
		::SendMessage(m_window.progressBar.hWnd, WM_PAINT, 0, 0);
#endif // DDRAW_INGAME_RENDER

	return True;
}

#if DDRAW_OPENGL
DWORD CDirectDraw7::getFramebufferPixel()
{
	CDirectDrawSurface7* primarySurface = m_primarySurface;
	if (primarySurface == NULL)
		return 0;

	if (!acquireRenderDevice(PrimaryDeviceIndex))
		return 0;

	GLubyte pixel[4] = {0,0,0,0};
	glReadBuffer(GL_FRONT);
	glReadPixels(0, 0, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, pixel);

	releaseRenderDevice();

	return (DWORD)pixel[0] | ((DWORD)pixel[1] << 8) | ((DWORD)pixel[2] << 16) | ((DWORD)pixel[3] << 24);
}
#endif // DDRAW_OPENGL

DWORD WINAPI CDirectDraw7::renderProcedure(LPVOID lpThreadParameter)
{
	// ::SetThreadPriority(::GetCurrentThread(),THREAD_PRIORITY_ABOVE_NORMAL);

	DDrawDebugLog("Entering rendering proceduce...");

	RenderInfo* renderInfo = reinterpret_cast<RenderInfo*>(lpThreadParameter);
	CDirectDraw7* directDraw = renderInfo->directDraw;

	if (directDraw == NULL)
		return -1;

	while (!renderInfo->terminated)
	{

		directDraw->renderFrame();
		Sleep(30);
	}
	DxEmu::debugLog("DirectDraw", "renderProcedure: exited loop");

	return 0;
}

#endif // DDRAW_PROXY
