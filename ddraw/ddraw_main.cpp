#include <ddraw/ddraw_main.hpp>

#include <ddraw/iddraw1.hpp>
#include <ddraw/iddraw2.hpp>
#include <ddraw/iddraw4.hpp>
#include <ddraw/iddraw7.hpp>
#include <ddraw/iddraw_surface7.hpp>

#include <ddraw/iddraw_clipper.hpp>
#include <dinput/dinput_main.hpp>

#include <commctrl.h>
#include <dbghelp.h>
#include "apihijack.h"

#include "resource.h"

//////////////////////////////////////////////////////////////////////////

#if DDRAW_PROXY
typedef HRESULT (WINAPI* PFNDIRECTDRAWCREATE)(GUID FAR *, LPDIRECTDRAW FAR *, IUnknown FAR *);
PFNDIRECTDRAWCREATE lpDirectDrawCreate = NULL;

typedef HRESULT (WINAPI* PFNDIRECTDRAWCREATEEX)(GUID FAR *, LPVOID *, REFIID, IUnknown FAR *);
PFNDIRECTDRAWCREATEEX lpDirectDrawCreateEx = NULL;

typedef HRESULT (WINAPI* PFNDIRECTDRAWCREATECLIPPER)(DWORD, LPDIRECTDRAWCLIPPER FAR *, IUnknown FAR *);
PFNDIRECTDRAWCREATECLIPPER lpDirectDrawCreateClipper = NULL;

typedef HRESULT (WINAPI* PFNDIRECTDRAWENUMERATEW)(LPDDENUMCALLBACKW, LPVOID);
PFNDIRECTDRAWENUMERATEW lpDirectDrawEnumerateW = NULL;

typedef HRESULT (WINAPI* PFNDIRECTDRAWENUMERATEA)(LPDDENUMCALLBACKA, LPVOID);
PFNDIRECTDRAWENUMERATEA lpDirectDrawEnumerateA = NULL;

typedef HRESULT (WINAPI* PFNDIRECTDRAWENUMERATEEXW)(LPDDENUMCALLBACKEXW, LPVOID, DWORD);
PFNDIRECTDRAWENUMERATEEXW lpDirectDrawEnumerateExW = NULL;

typedef HRESULT (WINAPI* PFNDIRECTDRAWENUMERATEEXA)(LPDDENUMCALLBACKEXA, LPVOID, DWORD);
PFNDIRECTDRAWENUMERATEEXA lpDirectDrawEnumerateExA = NULL;

typedef VOID (WINAPI* PFNACQUIREDDTHREADLOCK)(VOID);
PFNACQUIREDDTHREADLOCK lpAcquireDDThreadLock = NULL;

typedef VOID (WINAPI* PFNRELEASEDDTHREADLOCK)(VOID);
PFNRELEASEDDTHREADLOCK lpReleaseDDThreadLock = NULL;

typedef DWORD (WINAPI* PFND3DPARSEUNKNOWNCOMMAND)(LPVOID lpCmd, LPVOID *lpRetCmd);
PFND3DPARSEUNKNOWNCOMMAND lpD3DParseUnknownCommand = NULL;

typedef HRESULT (WINAPI *PFNDLLCANUNLOADNOW)(Void);
PFNDLLCANUNLOADNOW lpDllCanUnloadNow = NULL;

typedef HRESULT (WINAPI *PFNDLLGETCLASSOBJECT)(const CLSID &rclsid, const IID &riid, Void **ppv);
PFNDLLGETCLASSOBJECT lpDllGetClassObject = NULL;

typedef DWORD (WINAPI* PFNGETOLETHUNKDATA)(DWORD index);
PFNGETOLETHUNKDATA lpGetOLEThunkData = NULL;

typedef DWORD (WINAPI* PFNSETAPPCOMPATDATA)(DWORD index, DWORD data);
PFNSETAPPCOMPATDATA lpSetAppCompatData = NULL;

typedef DWORD (WINAPI* PFNCOMPLETECREATESYSMEMSURFACE)(DWORD arg1);
PFNCOMPLETECREATESYSMEMSURFACE lpCompleteCreateSysmemSurface = NULL;

typedef HRESULT (WINAPI* PFNDDGETATTACHEDSURFACELCL)(DWORD arg1, DWORD arg2, DWORD arg3);
PFNDDGETATTACHEDSURFACELCL lpDDGetAttachedSurfaceLcl = NULL;

typedef DWORD (WINAPI* PFNDDINTERNALLOCK)(DWORD arg1, DWORD arg2);
PFNDDINTERNALLOCK lpDDInternalLock = NULL;

typedef DWORD (WINAPI* PFNDDINTERNALUNLOCK)(DWORD arg1);
PFNDDINTERNALUNLOCK lpDDInternalUnlock = NULL;

typedef HRESULT (WINAPI* PFNDSOUNDHELP)(DWORD arg1, DWORD arg2, DWORD arg3);
PFNDSOUNDHELP lpDSoundHelp = NULL;

typedef HRESULT (WINAPI* PFNGETDDSURFACELOCAL)(DWORD arg1, DWORD arg2, DWORD arg3);
PFNGETDDSURFACELOCAL lpGetDDSurfaceLocal = NULL;

typedef HRESULT (WINAPI* PFNGETSURFACEFROMDC)(DWORD arg1, DWORD arg2, DWORD arg3);
PFNGETSURFACEFROMDC lpGetSurfaceFromDC = NULL;

typedef HRESULT (WINAPI* PFNREGISTERSPECIALCASE)(DWORD arg1, DWORD arg2, DWORD arg3, DWORD arg4);
PFNREGISTERSPECIALCASE lpRegisterSpecialCase = NULL;

//////////////////////////////////////////////////////////////////////////

HINSTANCE g_hDirectDraw = NULL;

#endif // DDRAW_PROXY

extern HINSTANCE g_hInstance;
static CHAR szDebugOutputBuffer[65536];
static DWORD dwDebugOutputLength = 0;


//////////////////////////////////////////////////////////////////////////

BOOL APIENTRY DllMain(HANDLE hModule, DWORD ulReason, LPVOID lpReserved)
{
	switch (ulReason)
	{
		case DLL_PROCESS_ATTACH:
			InitInstance(hModule);
			break;
		case DLL_PROCESS_DETACH:
			ExitInstance();
			break;
		case DLL_THREAD_ATTACH:
			break;
		case DLL_THREAD_DETACH:
			break;
	}

	return TRUE;
}

DxEmuDeclareAndDefineFunctionPointer(OutputDebugStringA, VOID, LPCSTR lpOutputString);
VOID WINAPI DxEmuMakeFunctionName(OutputDebugStringA)(LPCSTR lpOutputString)
{
	if (lpOutputString != NULL)
	{
		/*while (isspace(*lpOutputString))
		{
			lpOutputString++;
			if (*lpOutputString == '\0')
				return;
		}*/

		LPSTR lpBuffer = szDebugOutputBuffer + dwDebugOutputLength; 
		DWORD dwLength = Utils::min(Int32u((GetArrayLength(szDebugOutputBuffer) - dwDebugOutputLength) - 1), Utils::stringLength(lpOutputString));
		Utils::copyMemory(lpBuffer, lpOutputString, dwLength);

		LPSTR lpLinePtr = szDebugOutputBuffer;
		DWORD dwLineLength = 0;

		for (DWORD dwIndex = 0; dwIndex < dwLength; dwIndex++)
		{
			CHAR cValue = lpBuffer[dwIndex];
			if (cValue == '\r')
			{
				lpBuffer[dwIndex] = '\0';
			}
			else if (cValue == '\n')
			{
				lpBuffer[dwIndex] = '\0';

				LPSTR lpOutput;
				if (dwDebugOutputLength > 0)
				{
					lpOutput = szDebugOutputBuffer;
					dwLineLength += dwDebugOutputLength;
					dwDebugOutputLength = 0;
				} else lpOutput = lpLinePtr;

				if (dwLineLength > 0)
				{
					while ((dwLineLength > 0) && (isspace(*lpOutput)))
					{
						lpOutput++;
						dwLineLength--;
					}

					if (dwLineLength > 0)
						DxEmuDebugLog(DxEmu, "$DebugOutput %s", lpOutput);
				}

				lpLinePtr = lpOutput + (dwLineLength + 1);
				dwLineLength = 0;
			} else dwLineLength++;
		}

		dwDebugOutputLength += dwLineLength;
	}
}

DxEmuDeclareAndDefineFunctionPointer(OutputDebugStringW, VOID, LPCWSTR lpOutputString);
VOID WINAPI DxEmuMakeFunctionName(OutputDebugStringW)(LPCWSTR lpOutputString)
{
	if (lpOutputString != NULL)
	{
		CHAR szBuffer[2048]; szBuffer[0] = '\0';
		::WideCharToMultiByte(CP_ACP, 0, lpOutputString, -1, szBuffer, (sizeof(szBuffer) - sizeof(szBuffer[0])), NULL, NULL);
		szBuffer[GetArrayLength(szBuffer) - 1] = '\0';

		DxEmuFunctionToPointer(OutputDebugStringA)(szBuffer);
	}
}

DxEmuDeclareAndDefineFunctionPointer(GetTickCount, DWORD, VOID);
DWORD WINAPI DxEmuMakeFunctionName(GetTickCount)(VOID)
{
#if 1
	return DxEmuFunctionToPointer(GetTickCount)();
#else
	//DxEmuDebugLog(DxEmu, "Emulating GetTickCount...");

	HANDLE hCurrentThread = ::GetCurrentThread();
	DWORD_PTR dwAffinityMask = ::SetThreadAffinityMask(hCurrentThread, 0x00000001);

	static LARGE_INTEGER liFrequency;
	static BOOL bHasFrequency = ::QueryPerformanceFrequency(&liFrequency);

	LARGE_INTEGER liCurrentCount;
	::QueryPerformanceCounter(&liCurrentCount);

	::SetThreadAffinityMask(hCurrentThread, dwAffinityMask);

	if (!bHasFrequency)
		return DxEmuFunctionToPointer(GetTickCount)();

	static LARGE_INTEGER liInitialCount = liCurrentCount;

	LONGLONG llResult = ((liCurrentCount.QuadPart - liInitialCount.QuadPart) / liFrequency.QuadPart);
	return DWORD(llResult);
#endif
}

DxEmuDeclareAndDefineFunctionPointer(CoCreateInstance, HRESULT, REFCLSID rclsid, LPUNKNOWN pUnkOuter, DWORD dwClsContext, REFIID riid, LPVOID FAR* ppv);
HRESULT WINAPI DxEmuMakeFunctionName(CoCreateInstance)(REFCLSID rclsid, LPUNKNOWN pUnkOuter, DWORD dwClsContext, REFIID riid, LPVOID FAR* ppv)
{
	DDrawFunctionProlog(rclsid, pUnkOuter, dwClsContext, riid, ppv);
	DDrawDebugLogObject(rclsid); // TODO: DxEmu!
	DDrawDebugLogObject(riid);

	// Reference: http://msdn.microsoft.com/en-us/library/windows/desktop/ms686615%28v=vs.85%29.aspx
	// Emulating CoCreateInstance: http://www.codeproject.com/KB/COM/Emul_CoCreateInstance.aspx

	HRESULT hResult = E_NOINTERFACE;
	BOOL bCallOriginal;

	DxEmu::ModuleType moduleType = DxEmu::ModuleUnknown;
	DxEmu::InterfaceClass interfaceClass = DxEmu::guidToInterfaceClass(rclsid, &moduleType);
	DxEmu::InterfaceType interfaceType = DxEmu::TypeIUnknown;

	if (interfaceClass != DxEmu::ClassIUnknown)
	{
		interfaceType = DxEmu::guidToInterfaceType(moduleType, riid);

		if (interfaceType != DxEmu::TypeIUnknown)
		{
			DxEmuDebugLog(DxEmu, "Requested known COM interface %s from class %s...",
				DxEmu::interfaceTypeToString(interfaceType), DxEmu::interfaceClassToString(interfaceClass));
		}
		else
		{
			DxEmuDebugLog(DxEmu, "Requested unknown COM interface from known class %s...",
				DxEmu::interfaceClassToString(interfaceClass));
		}
	}

	switch (moduleType)
	{
		case DxEmu::ModuleDirect3D7:
		{
			bCallOriginal = FALSE;
			break;
		}
		case DxEmu::ModuleDirectDraw:
		{
			bCallOriginal = FALSE;
			break;
		}
		case DxEmu::ModuleDirectInput:
		{
			bCallOriginal = FALSE;
			break;
		}
		case DxEmu::ModuleDirectShow:
		{
			bCallOriginal = FALSE;
			break;
		}
		default:
		{
			bCallOriginal = TRUE;
			break;
		}
	}

	if (bCallOriginal == TRUE)
		hResult = DxEmuFunctionToPointer(CoCreateInstance)(rclsid, pUnkOuter, dwClsContext, riid, ppv);

	DDrawFunctionEpilog(hResult);
}

HRESULT WINAPI DirectDrawCreate(GUID FAR *lpGUID, LPDIRECTDRAW FAR *lplpDD, IUnknown FAR *pUnkOuter)
{
#if 0
	DDrawFunctionProlog(lpGUID, lplpDD, pUnkOuter);

	LPDIRECTDRAW lpDD = NULL;
	HRESULT hResult = lpDirectDrawCreate(lpGUID, &lpDD, pUnkOuter);

	*lplpDD = reinterpret_cast<LPDIRECTDRAW>(new CDirectDraw1(reinterpret_cast<LPDIRECTDRAW7>(lpDD)));

	DDrawFunctionEpilog(hResult);
#else
	DDrawDebugLog("Redirecting DirectDrawCreate to DirectDrawCreateEx...");
	return DirectDrawCreateEx(lpGUID, reinterpret_cast<LPVOID*>(lplpDD), IID_IDirectDraw, pUnkOuter);
#endif
}

HRESULT WINAPI DirectDrawCreateEx(GUID FAR * lpGUID, LPVOID *lplpDD, REFIID iid, IUnknown FAR *pUnkOuter)
{
	DDrawFunctionProlog(lpGUID, lplpDD, iid, pUnkOuter);

	DxEmu::InterfaceType interfaceType = DxEmu::guidToInterfaceType(DxEmu::ModuleDirectDraw, iid);
	DDrawDebugLog("Requesting interface: %s", DxEmu::interfaceTypeToString(interfaceType));
	
	HRESULT hResult;

#if DDRAW_PROXY
	LPDIRECTDRAW7 FAR lpDD = NULL;
	hResult = lpDirectDrawCreateEx(lpGUID, reinterpret_cast<LPVOID*>(&lpDD), IID_IDirectDraw7, pUnkOuter);

	Void* lpOutput = NULL; 
	switch (interfaceType)
	{
		case DxEmu::TypeIDirectDraw1:
		{
			lpOutput = new CDirectDraw1(lpDD);
			break;
		}
		case DxEmu::TypeIDirectDraw2:
		{
			lpOutput = new CDirectDraw2(lpDD);
			break;
		}
		case DxEmu::TypeIDirectDraw4:
		{
			lpOutput = new CDirectDraw4(lpDD);
			break;
		}
		case DxEmu::TypeIDirectDraw7:
		{
			lpOutput = new CDirectDraw7(lpDD);
			break;
		}
	}

	*lplpDD = reinterpret_cast<LPVOID>(lpOutput);
#else
	static Bool initialized = False;
	static Bool openGLLoaderReady = False;
	if (!initialized)
	{
		initialized = True;

		INITCOMMONCONTROLSEX iccEx;
		iccEx.dwSize = sizeof(iccEx);
		iccEx.dwICC = (ICC_STANDARD_CLASSES | ICC_WIN95_CLASSES | ICC_PROGRESS_CLASS);

		::InitCommonControlsEx(&iccEx);

		#if DDRAW_OPENGL
			openGLLoaderReady = initializeOpenGLLoader();
			if (!openGLLoaderReady)
				DDrawErrorLog("Unable to initialize OpenGL extensions!");
		#elif DDRAW_DIRECT3D
			openGLLoaderReady = True;
		#endif
	}

	if (!openGLLoaderReady)
	{
		if (lplpDD != NULL)
			*lplpDD = NULL;
		hResult = DDERR_GENERIC;
	}
	else
	{
		switch (interfaceType)
		{
			case DxEmu::TypeIDirectDraw1:
			{
				*lplpDD = new CDirectDraw1();
				break;
			}
			case DxEmu::TypeIDirectDraw2:
			{
				*lplpDD = new CDirectDraw2();
				break;
			}
			case DxEmu::TypeIDirectDraw4:
			{
				*lplpDD = new CDirectDraw4();
				break;
			}
			case DxEmu::TypeIDirectDraw7:
			{
				*lplpDD = new CDirectDraw7();
				break;
			}
			default:
			{
				*lplpDD = NULL;
				break;
			}
		}

		hResult = ((*lplpDD != NULL) ? DD_OK : DDERR_UNSUPPORTED);
	}
	
#endif // DDRAW_PROXY

	DDrawFunctionEpilog(hResult);
}

HRESULT WINAPI DirectDrawCreateClipper(DWORD dwFlags, LPDIRECTDRAWCLIPPER FAR *lplpDDClipper, IUnknown FAR *pUnkOuter)
{
	DDrawFunctionProlog(dwFlags, lplpDDClipper, pUnkOuter);
	
	HRESULT hResult;

#if DDRAW_PROXY
	LPDIRECTDRAWCLIPPER lpDDClipper = NULL;
	hResult = lpDirectDrawCreateClipper(dwFlags, &lpDDClipper, pUnkOuter);

	CDirectDrawClipper* clipper = new CDirectDrawClipper(lpDDClipper);
	CDirectDrawClipper::insertPointer(clipper, lpDDClipper);

	*lplpDDClipper = reinterpret_cast<LPDIRECTDRAWCLIPPER>(clipper);
#else
	CDirectDrawClipper* clipper = new CDirectDrawClipper(NULL);
	*lplpDDClipper = reinterpret_cast<LPDIRECTDRAWCLIPPER>(clipper);

	hResult = DD_OK;
#endif // DDRAW_PROXY

	DDrawFunctionEpilog(hResult);
}

HRESULT WINAPI DirectDrawEnumerateW(LPDDENUMCALLBACKW lpCallback, LPVOID lpContext)
{
	DDrawFunctionProlog(lpCallback, lpContext);

	HRESULT hResult;

#if DDRAW_PROXY
	hResult = lpDirectDrawEnumerateW(lpCallback, lpContext);
#else
	if (lpCallback != NULL)
	{
		WCHAR szDescription[] = L"Primary Display Driver";
		WCHAR szDriverName[] = L"display";
		lpCallback(NULL, szDescription, szDriverName, lpContext);
		hResult = DD_OK;
	}
	else hResult = DDERR_INVALIDPARAMS;
#endif // DDRAW_PROXY

	DDrawFunctionEpilog(hResult);
}

HRESULT WINAPI DirectDrawEnumerateA(LPDDENUMCALLBACKA lpCallback, LPVOID lpContext)
{
	DDrawFunctionProlog(lpCallback, lpContext);

	HRESULT hResult;

#if DDRAW_PROXY
	hResult = lpDirectDrawEnumerateA(lpCallback, lpContext);
#else
	if (lpCallback != NULL)
	{
		CHAR szDescription[] = "Primary Display Driver";
		CHAR szDriverName[] = "display";
		lpCallback(NULL, szDescription, szDriverName, lpContext);
		hResult = DD_OK;
	}
	else hResult = DDERR_INVALIDPARAMS;
#endif // DDRAW_PROXY

	DDrawFunctionEpilog(hResult);
}

HRESULT WINAPI DirectDrawEnumerateExW(LPDDENUMCALLBACKEXW lpCallback, LPVOID lpContext, DWORD dwFlags)
{
	DDrawFunctionProlog(lpCallback, lpContext, dwFlags);

	HRESULT hResult;

#if DDRAW_PROXY
	hResult = lpDirectDrawEnumerateExW(lpCallback, lpContext, dwFlags);
#else
	if (lpCallback != NULL)
	{
		WCHAR szDescription[] = L"Primary Display Driver";
		WCHAR szDriverName[] = L"display";
		HMONITOR hMonitor = ::MonitorFromWindow(::GetDesktopWindow(), MONITOR_DEFAULTTOPRIMARY);
		lpCallback(NULL, szDescription, szDriverName, lpContext, hMonitor);
		hResult = DD_OK;
	}
	else hResult = DDERR_INVALIDPARAMS;
#endif // DDRAW_PROXY

	DDrawFunctionEpilog(hResult);
}

HRESULT WINAPI DirectDrawEnumerateExA(LPDDENUMCALLBACKEXA lpCallback, LPVOID lpContext, DWORD dwFlags)
{
	DDrawFunctionProlog(lpCallback, lpContext, dwFlags);

	HRESULT hResult;

#if DDRAW_PROXY
	hResult = lpDirectDrawEnumerateExA(lpCallback, lpContext, dwFlags);
#else
	if (lpCallback != NULL)
	{
		CHAR szDescription[] = "Primary Display Driver";
		CHAR szDriverName[] = "display";
		HMONITOR hMonitor = ::MonitorFromWindow(::GetDesktopWindow(), MONITOR_DEFAULTTOPRIMARY);
		lpCallback(NULL, szDescription, szDriverName, lpContext, hMonitor);
		hResult = DD_OK;
	}
	else hResult = DDERR_INVALIDPARAMS;
#endif // DDRAW_PROXY

	DDrawFunctionEpilog(hResult);
}

VOID WINAPI AcquireDDThreadLock()
{
	DDrawFunctionProlog(0);

#if DDRAW_PROXY
	lpAcquireDDThreadLock();
#else

#endif // DDRAW_PROXY

	DDrawFunctionEpilogNoResult();
}

VOID WINAPI ReleaseDDThreadLock()
{
	DDrawFunctionProlog(0);

#if DDRAW_PROXY
	lpReleaseDDThreadLock();
#else

#endif // DDRAW_PROXY

	DDrawFunctionEpilogNoResult();
}

DWORD WINAPI D3DParseUnknownCommand(LPVOID lpCmd, LPVOID *lpRetCmd)
{
	DDrawFunctionProlog(lpCmd, lpRetCmd);

	DWORD dwResult;

#if DDRAW_PROXY
	dwResult = lpD3DParseUnknownCommand(lpCmd, lpRetCmd);
#else
	dwResult = 0;
#endif // DDRAW_PROXY
	
	DDrawFunctionEpilog(dwResult);
}

DWORD WINAPI GetOLEThunkData(DWORD index)
{
	DDrawFunctionProlog(index);

	DWORD dwResult;

#if DDRAW_PROXY
	dwResult = (lpGetOLEThunkData != NULL) ? lpGetOLEThunkData(index) : 0;
#else
	dwResult = 0;
#endif // DDRAW_PROXY

	DDrawFunctionEpilog(dwResult);
}

DWORD WINAPI SetAppCompatData(DWORD index, DWORD data)
{
	DDrawFunctionProlog(index, data);

	DWORD dwResult;

#if DDRAW_PROXY
	dwResult = (lpSetAppCompatData != NULL) ? lpSetAppCompatData(index, data) : 0;
#else
	dwResult = 0;
#endif // DDRAW_PROXY

	DDrawFunctionEpilog(dwResult);
}

DWORD WINAPI CompleteCreateSysmemSurface(DWORD arg1)
{
	DDrawFunctionProlog(arg1);

	DWORD dwResult;

#if DDRAW_PROXY
	dwResult = (lpCompleteCreateSysmemSurface != NULL) ? lpCompleteCreateSysmemSurface(arg1) : 0;
#else
	dwResult = 0;
#endif // DDRAW_PROXY

	DDrawFunctionEpilog(dwResult);
}

HRESULT WINAPI DDGetAttachedSurfaceLcl(DWORD arg1, DWORD arg2, DWORD arg3)
{
	DDrawFunctionProlog(arg1, arg2, arg3);

	HRESULT hResult;

#if DDRAW_PROXY
	hResult = (lpDDGetAttachedSurfaceLcl != NULL) ? lpDDGetAttachedSurfaceLcl(arg1, arg2, arg3) : DDERR_UNSUPPORTED;
#else
	hResult = DDERR_UNSUPPORTED;
#endif // DDRAW_PROXY

	DDrawFunctionEpilog(hResult);
}

DWORD WINAPI DDInternalLock(DWORD arg1, DWORD arg2)
{
	DDrawFunctionProlog(arg1, arg2);

	DWORD dwResult;

#if DDRAW_PROXY
	dwResult = (lpDDInternalLock != NULL) ? lpDDInternalLock(arg1, arg2) : 0;
#else
	dwResult = 0;
#endif // DDRAW_PROXY

	DDrawFunctionEpilog(dwResult);
}

DWORD WINAPI DDInternalUnlock(DWORD arg1)
{
	DDrawFunctionProlog(arg1);

	DWORD dwResult;

#if DDRAW_PROXY
	dwResult = (lpDDInternalUnlock != NULL) ? lpDDInternalUnlock(arg1) : 0;
#else
	dwResult = 0;
#endif // DDRAW_PROXY

	DDrawFunctionEpilog(dwResult);
}

HRESULT WINAPI DSoundHelp(DWORD arg1, DWORD arg2, DWORD arg3)
{
	DDrawFunctionProlog(arg1, arg2, arg3);

	HRESULT hResult;

#if DDRAW_PROXY
	hResult = (lpDSoundHelp != NULL) ? lpDSoundHelp(arg1, arg2, arg3) : DDERR_UNSUPPORTED;
#else
	hResult = DDERR_UNSUPPORTED;
#endif // DDRAW_PROXY

	DDrawFunctionEpilog(hResult);
}

HRESULT WINAPI GetDDSurfaceLocal(DWORD arg1, DWORD arg2, DWORD arg3)
{
	DDrawFunctionProlog(arg1, arg2, arg3);

	HRESULT hResult;

#if DDRAW_PROXY
	hResult = (lpGetDDSurfaceLocal != NULL) ? lpGetDDSurfaceLocal(arg1, arg2, arg3) : DDERR_UNSUPPORTED;
#else
	hResult = DDERR_UNSUPPORTED;
#endif // DDRAW_PROXY

	DDrawFunctionEpilog(hResult);
}

HRESULT WINAPI GetSurfaceFromDC(DWORD arg1, DWORD arg2, DWORD arg3)
{
	DDrawFunctionProlog(arg1, arg2, arg3);

	HRESULT hResult;

#if DDRAW_PROXY
	hResult = (lpGetSurfaceFromDC != NULL) ? lpGetSurfaceFromDC(arg1, arg2, arg3) : DDERR_UNSUPPORTED;
#else
	hResult = DDERR_UNSUPPORTED;
#endif // DDRAW_PROXY

	DDrawFunctionEpilog(hResult);
}

HRESULT WINAPI RegisterSpecialCase(DWORD arg1, DWORD arg2, DWORD arg3, DWORD arg4)
{
	DDrawFunctionProlog(arg1, arg2, arg3, arg4);

	HRESULT hResult;

#if DDRAW_PROXY
	hResult = (lpRegisterSpecialCase != NULL) ? lpRegisterSpecialCase(arg1, arg2, arg3, arg4) : DDERR_UNSUPPORTED;
#else
	hResult = DDERR_UNSUPPORTED;
#endif // DDRAW_PROXY

	DDrawFunctionEpilog(hResult);
}

HRESULT WINAPI DllCanUnloadNow(Void)
{
	DDrawDebugLog("Entering function DllCanUnloadNow...");
	
	HRESULT hResult;

#if DDRAW_PROXY
	InitializeDirectDrawLibrary();

	hResult = lpDllCanUnloadNow();
#else
	hResult = DDERR_UNSUPPORTED;
#endif // DDRAW_PROXY

	return hResult;
}

HRESULT WINAPI DllGetClassObject (const CLSID &rclsid, const IID &riid, Void **ppv)
{
	DDrawDebugLog("Entering function DllGetClassObject...");
	
	HRESULT hResult;

#if DDRAW_PROXY
	InitializeDirectDrawLibrary();

	hResult = lpDllGetClassObject(rclsid, riid, ppv);
#else
	hResult = DDERR_UNSUPPORTED;
#endif // DDRAW_PROXY

	return hResult;
}

static LONG WINAPI dxEmuUnhandledExceptionFilter(EXCEPTION_POINTERS* exceptionInfo)
{
	DxEmu::debugLog("DirectDraw", "Unhandled exception: 0x%.8X at 0x%p", exceptionInfo->ExceptionRecord->ExceptionCode, exceptionInfo->ExceptionRecord->ExceptionAddress);
	DxEmu::debugLog("DirectDraw", "Context: Eip=0x%p Ebp=0x%p Esp=0x%p Esi=0x%p Ecx=0x%p Eax=0x%p Edx=0x%p", (void*)exceptionInfo->ContextRecord->Eip, (void*)exceptionInfo->ContextRecord->Ebp, (void*)exceptionInfo->ContextRecord->Esp, (void*)exceptionInfo->ContextRecord->Esi, (void*)exceptionInfo->ContextRecord->Ecx, (void*)exceptionInfo->ContextRecord->Eax, (void*)exceptionInfo->ContextRecord->Edx);
	// Dump stack
	DxEmu::debugLog("DirectDraw", "Stack dump:");
	DWORD* esp = reinterpret_cast<DWORD*>(exceptionInfo->ContextRecord->Esp);
	for (int i = 0; i < 48; i++)
	{
		if (IsBadReadPtr(&esp[i], 4)) { DxEmu::debugLog("DirectDraw", "  esp+%d: <unreadable>", i*4); break; }
		char moduleName[MAX_PATH] = "?";
		HMODULE hMod = NULL;
		if (::GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS, reinterpret_cast<LPCSTR>(esp[i]), &hMod) && hMod)
			::GetModuleFileNameA(hMod, moduleName, MAX_PATH);
		DxEmu::debugLog("DirectDraw", "  esp+%02d: %p %s", i*4, (void*)esp[i], moduleName);
	}

	// Walk EBP chain from faulting context
	DWORD ebp = exceptionInfo->ContextRecord->Ebp;
	for (int i = 0; i < 16 && ebp != 0; i++)
	{
		if (IsBadReadPtr(reinterpret_cast<void*>(ebp), 8)) break;
		DWORD ret = *reinterpret_cast<DWORD*>(ebp + 4);
		DWORD nextEbp = *reinterpret_cast<DWORD*>(ebp);
		char moduleName[MAX_PATH] = "?";
		HMODULE hMod = NULL;
		if (::GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS, reinterpret_cast<LPCSTR>(ret), &hMod) && hMod)
			::GetModuleFileNameA(hMod, moduleName, MAX_PATH);
		DxEmu::debugLog("DirectDraw", "  ebp-chain %d: ret=%p base=%p %s", i, (void*)ret, hMod, moduleName);
		ebp = nextEbp;
	}
	HANDLE hProcess = ::GetCurrentProcess();
	::SymInitialize(hProcess, NULL, TRUE);
	STACKFRAME64 stackFrame = {0};
	DWORD machineType = IMAGE_FILE_MACHINE_I386;
	stackFrame.AddrPC.Offset = exceptionInfo->ContextRecord->Eip;
	stackFrame.AddrPC.Mode = AddrModeFlat;
	stackFrame.AddrFrame.Offset = exceptionInfo->ContextRecord->Ebp;
	stackFrame.AddrFrame.Mode = AddrModeFlat;
	stackFrame.AddrStack.Offset = exceptionInfo->ContextRecord->Esp;
	stackFrame.AddrStack.Mode = AddrModeFlat;
	for (int frame = 0; frame < 32; frame++)
	{
		if (!::StackWalk64(machineType, hProcess, ::GetCurrentThread(), &stackFrame, exceptionInfo->ContextRecord, NULL, ::SymFunctionTableAccess64, ::SymGetModuleBase64, NULL))
			break;
		if (stackFrame.AddrPC.Offset == 0)
			break;
		char symbolBuffer[sizeof(SYMBOL_INFO) + 256];
		PSYMBOL_INFO symbol = reinterpret_cast<PSYMBOL_INFO>(symbolBuffer);
		symbol->SizeOfStruct = sizeof(SYMBOL_INFO);
		symbol->MaxNameLen = 255;
		DWORD64 displacement = 0;
		if (::SymFromAddr(hProcess, stackFrame.AddrPC.Offset, &displacement, symbol))
			DxEmu::debugLog("DirectDraw", "  frame %d: %s+0x%llx (0x%p)", frame, symbol->Name, displacement, (void*)stackFrame.AddrPC.Offset);
		else
			DxEmu::debugLog("DirectDraw", "  frame %d: 0x%p", frame, (void*)stackFrame.AddrPC.Offset);
	}
	void* frames[64];
	USHORT frameCount = ::RtlCaptureStackBackTrace(0, 64, frames, NULL);
	for (USHORT i = 0; i < frameCount; i++)
	{
		char moduleName[MAX_PATH] = "?";
		HMODULE hModule = NULL;
		if (::GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS, reinterpret_cast<LPCSTR>(frames[i]), &hModule) && hModule)
		{
			::GetModuleFileNameA(hModule, moduleName, MAX_PATH);
			DxEmu::debugLog("DirectDraw", "  bt %u: %p base=%p %s", i, frames[i], hModule, moduleName);
		}
		else
			DxEmu::debugLog("DirectDraw", "  bt %u: %p %s", i, frames[i], moduleName);
	}
	::SymCleanup(hProcess);
	return EXCEPTION_CONTINUE_SEARCH;
}

Void InitInstance(HANDLE hModule) 
{
	::SetUnhandledExceptionFilter(dxEmuUnhandledExceptionFilter);
	DxEmuDebugLog(DxEmu, "Entering function InitInstance...");

	::DisableThreadLibraryCalls(reinterpret_cast<HMODULE>(hModule));

	DxEmu::ApplicationInfo& applicationInfo = DxEmu::ApplicationInfo::getInstance();
	Utils::eraseMemory(&applicationInfo, sizeof(applicationInfo));

	applicationInfo.hInstance = reinterpret_cast<HINSTANCE>(hModule);

	DxEmu::Config& config = applicationInfo.config;
	config.loadFromFile(DxEmu::Config::FileName);
	
	::GetModuleFileName(NULL, applicationInfo.szModuleFileName, sizeof(applicationInfo.szModuleFileName));
	applicationInfo.szModuleFileName[GetArrayLength(applicationInfo.szModuleFileName) - 1] = '\0';

	DxEmuDebugLog(DxEmu, "Host application: %s", applicationInfo.szModuleFileName);

	strcpy_s(applicationInfo.szCommandLine, sizeof(applicationInfo.szCommandLine), ::GetCommandLine());
	DxEmuDebugLog(DxEmu, "Command line: %s", applicationInfo.szCommandLine);

	Utils::FileVersionInfo& fileVersionInfo = applicationInfo.fileVersionInfo;
	if (Utils::getFileVersionInfo(applicationInfo.szModuleFileName, fileVersionInfo))
	{
		DxEmuDebugLog(DxEmu, "Version[File = %s; Product = %s]", fileVersionInfo.fileVersionText, fileVersionInfo.productVersionText);
		DxEmuDebugLog(DxEmu, "VersionEx[File = %s; Product = %s; Name = %s; Description = %s]",
			fileVersionInfo.query.fileVersion, fileVersionInfo.query.productVersion, fileVersionInfo.query.productName, fileVersionInfo.query.fileDescription);
	}

	MODULEINFO& moduleInfo = applicationInfo.moduleInfo;
	::GetModuleInformation(::GetCurrentProcess(), NULL, &moduleInfo, sizeof(moduleInfo));
	DxEmuDebugLog(DxEmu, "Entry point: 0x%p; BaseOfDll: 0x%p; SizeOfImage: %u", moduleInfo.EntryPoint, moduleInfo.lpBaseOfDll, moduleInfo.SizeOfImage);

	if (config.application.forceSingleCore)
	{
		HANDLE hCurrentProcess = ::OpenProcess(PROCESS_ALL_ACCESS, FALSE, ::GetCurrentProcessId());
	
		DWORD dwProcessAffinityMask = 0;
		DWORD dwSystemAffinityMask = 0;
		::GetProcessAffinityMask(hCurrentProcess, &dwProcessAffinityMask, &dwSystemAffinityMask);

		if (dwProcessAffinityMask != 0)
		{
			DxEmuDebugLog(DxEmu, "Process affinity mask: 0x%.8X", dwProcessAffinityMask);
			for (DWORD dwProcessorIndex = 0; dwProcessorIndex < (sizeof(dwProcessAffinityMask) * 8); dwProcessorIndex++)
			{
				DWORD dwProcessorMask = (1 << dwProcessorIndex);
				if ((dwProcessAffinityMask & dwProcessorMask) == dwProcessorMask)
				{
					if (::SetProcessAffinityMask(hCurrentProcess, dwProcessorMask) != FALSE)
					{
						DxEmuDebugLog(DxEmu, "Forced process affinity mask: 0x%.8X", dwProcessorMask);
						break;
					} else DxEmuDebugLog(DxEmu, "Unable to set process affinity mask!");
				}
			}
		} else DxEmuDebugLog(DxEmu, "Unable to set process affinity mask!");

		::CloseHandle(hCurrentProcess);
	}

	STARTUPINFO& startupInfo = applicationInfo.startupInfo;
	startupInfo.cb = sizeof(startupInfo);
	::GetStartupInfo(&startupInfo);

	if ((startupInfo.dwFlags & STARTF_USESTDHANDLES) == STARTF_USESTDHANDLES)
		DxEmuDebugLog(DxEmu, "hStdInput = 0x%p; hStdOutput = 0x%p; hStdError = 0x%p", startupInfo.hStdInput, startupInfo.hStdOutput, startupInfo.hStdError);

#if DDRAW_PROXY
	g_hDirectDraw = NULL;
#else
	DLLHook kernel32Hook =
	{
		"Kernel32.dll",
		False, NULL,
		{
			// Name of original	   Name of proxy function
			DxEmuFunctionHookEntry(OutputDebugStringA),
			DxEmuFunctionHookEntry(OutputDebugStringW),
			//DxEmuFunctionHookEntry(GetTickCount),
			DxEmuFunctionHookEnd()
		}
	};

	//DxEmuMakeFunctionName(GetTickCount)();

	DLLHook ole32Hook =
	{
		"Ole32.dll",
		False, NULL,
		{
			// Name of original	   Name of proxy function
			DxEmuFunctionHookEntry(CoCreateInstance),
			DxEmuFunctionHookEnd()
		}
	};

	DLLHook* libraryHookList[] = {&kernel32Hook, &ole32Hook};

	for (Int32u i = 0; i < GetArrayLength(libraryHookList); i++)
	{
		DLLHook* libraryHook = libraryHookList[i];
		DxEmuDebugLog(DxEmu, "Hooking library %s...", libraryHook->libraryName);
		if (!HookLibrary(libraryHook))
			DxEmuDebugLog(DxEmu, "Unable to hook library!");
	}

	HookDirectInputLibrary();

	DDrawDebugLog("Raw memory usage of IDirectDraw7 interface: %d bytes", sizeof(CDirectDraw7));
	DDrawDebugLog("Raw memory usage of IDirectDrawSurface7 interface: %d bytes", sizeof(CDirectDrawSurface7));

#endif // DDRAW_PROXY
}

#if DDRAW_PROXY
Void InitializeDirectDrawLibrary(Void)
{
	if (g_hDirectDraw != NULL)
		return;

	DDrawDebugLog("Entering function InitializeDirectDrawLibrary");

	Char buffer[MAX_PATH];
	UINT uLength = ::GetSystemDirectory(buffer, sizeof(buffer));

	// Append dll name
	strcat_s((buffer + uLength), (sizeof(buffer) - uLength), "\\ddraw.dll");

	g_hDirectDraw = ::LoadLibrary(buffer);
	if (g_hDirectDraw == NULL)
	{
		DDrawErrorLog("Cannot load ddraw.dll!");
		return;
	}

	lpDirectDrawCreate = reinterpret_cast<PFNDIRECTDRAWCREATE>(GetProcAddress(g_hDirectDraw, "DirectDrawCreate"));
	lpDirectDrawCreateEx = reinterpret_cast<PFNDIRECTDRAWCREATEEX>(GetProcAddress(g_hDirectDraw, "DirectDrawCreateEx"));
	lpDirectDrawCreateClipper = reinterpret_cast<PFNDIRECTDRAWCREATECLIPPER>(GetProcAddress(g_hDirectDraw, "DirectDrawCreateClipper"));
	lpDirectDrawEnumerateW = reinterpret_cast<PFNDIRECTDRAWENUMERATEW>(GetProcAddress(g_hDirectDraw, "DirectDrawEnumerateW"));
	lpDirectDrawEnumerateA = reinterpret_cast<PFNDIRECTDRAWENUMERATEA>(GetProcAddress(g_hDirectDraw, "DirectDrawEnumerateA"));
	lpDirectDrawEnumerateExW = reinterpret_cast<PFNDIRECTDRAWENUMERATEEXW>(GetProcAddress(g_hDirectDraw, "DirectDrawEnumerateExW"));
	lpDirectDrawEnumerateExA = reinterpret_cast<PFNDIRECTDRAWENUMERATEEXA>(GetProcAddress(g_hDirectDraw, "DirectDrawEnumerateExA"));
	lpAcquireDDThreadLock = reinterpret_cast<PFNACQUIREDDTHREADLOCK>(GetProcAddress(g_hDirectDraw, "AcquireDDThreadLock"));
	lpReleaseDDThreadLock = reinterpret_cast<PFNRELEASEDDTHREADLOCK>(GetProcAddress(g_hDirectDraw, "ReleaseDDThreadLock"));
	lpD3DParseUnknownCommand = reinterpret_cast<PFND3DPARSEUNKNOWNCOMMAND>(GetProcAddress(g_hDirectDraw, "D3DParseUnknownCommand"));
	lpDllCanUnloadNow = reinterpret_cast<PFNDLLCANUNLOADNOW>(GetProcAddress(g_hDirectDraw, "DllCanUnloadNow"));
	lpDllGetClassObject = reinterpret_cast<PFNDLLGETCLASSOBJECT>(GetProcAddress(g_hDirectDraw, "DllGetClassObject"));
	lpGetOLEThunkData = reinterpret_cast<PFNGETOLETHUNKDATA>(GetProcAddress(g_hDirectDraw, "GetOLEThunkData"));
	lpSetAppCompatData = reinterpret_cast<PFNSETAPPCOMPATDATA>(GetProcAddress(g_hDirectDraw, "SetAppCompatData"));
	lpCompleteCreateSysmemSurface = reinterpret_cast<PFNCOMPLETECREATESYSMEMSURFACE>(GetProcAddress(g_hDirectDraw, "CompleteCreateSysmemSurface"));
	lpDDGetAttachedSurfaceLcl = reinterpret_cast<PFNDDGETATTACHEDSURFACELCL>(GetProcAddress(g_hDirectDraw, "DDGetAttachedSurfaceLcl"));
	lpDDInternalLock = reinterpret_cast<PFNDDINTERNALLOCK>(GetProcAddress(g_hDirectDraw, "DDInternalLock"));
	lpDDInternalUnlock = reinterpret_cast<PFNDDINTERNALUNLOCK>(GetProcAddress(g_hDirectDraw, "DDInternalUnlock"));
	lpDSoundHelp = reinterpret_cast<PFNDSOUNDHELP>(GetProcAddress(g_hDirectDraw, "DSoundHelp"));
	lpGetDDSurfaceLocal = reinterpret_cast<PFNGETDDSURFACELOCAL>(GetProcAddress(g_hDirectDraw, "GetDDSurfaceLocal"));
	lpGetSurfaceFromDC = reinterpret_cast<PFNGETSURFACEFROMDC>(GetProcAddress(g_hDirectDraw, "GetSurfaceFromDC"));
	lpRegisterSpecialCase = reinterpret_cast<PFNREGISTERSPECIALCASE>(GetProcAddress(g_hDirectDraw, "RegisterSpecialCase"));

	CDirectDrawSurface7::initPointerTables();
}

#endif // DDRAW_PROXY

Void ExitInstance()
{
	DxEmuDebugLog(DxEmu, "Entering function ExitInstance...");
	DxEmu::closeDebugLog();

#if DDRAW_PROXY
	if (g_hDirectDraw != NULL)
	{
		::FreeLibrary(g_hDirectDraw);
		g_hDirectDraw = NULL;  
	}
#else

#endif // DDRAW_PROXY
}


