#include <dinput/dinput_main.hpp>
#include <apihijack.h>

//////////////////////////////////////////////////////////////////////////

static HMODULE g_hLibrary = NULL;
static HWND g_hWnd = NULL;
static LPDIRECTINPUTDEVICE g_lpDIMouseDevice = NULL;
static LPDIRECTINPUTDEVICE g_lpDIKeyboardDevice = NULL;

//////////////////////////////////////////////////////////////////////////

// http://msdn.microsoft.com/en-us/library/windows/desktop/ee417816%28v=vs.85%29.aspx

#define DInputFunctionProlog(...) DxEmuFunctionProlog(DirectInput, __VA_ARGS__)
#define DInputFunctionEpilog(...) DxEmuFunctionEpilog(DirectInput, __VA_ARGS__)

#define DInputMethodProlog(...) DxEmuFunctionProlog(DirectInput, __VA_ARGS__)
#define DInputMethodEpilog(...) DxEmuFunctionEpilog(DirectInput, __VA_ARGS__)


//////////////////////////////////////////////////////////////////////////
// Functions

DxEmuDeclareAndDefineFunctionPointer(DirectInput8Create, HRESULT, HINSTANCE hInstance, DWORD dwVersion, REFIID riid, LPVOID *ppvOut, LPUNKNOWN pUnkOuter);
DxEmuDeclareAndDefineFunctionPointer(DirectInputCreateA, HRESULT, HINSTANCE hInstance, DWORD dwVersion, LPDIRECTINPUTA *ppDI, LPUNKNOWN pUnkOuter);
DxEmuDeclareAndDefineFunctionPointer(DirectInputCreateW, HRESULT, HINSTANCE hInstance, DWORD dwVersion, LPDIRECTINPUTW *ppDI, LPUNKNOWN pUnkOuter);
DxEmuDeclareAndDefineFunctionPointer(DirectInputCreateEx, HRESULT, HINSTANCE hInstance, DWORD dwVersion, REFIID riid, LPVOID *ppvOut, LPUNKNOWN pUnkOuter);

//////////////////////////////////////////////////////////////////////////
// DirectInput interface

DxEmuDeclareAndDefineMethodPointer(DirectInput, CreateDeviceA, HRESULT, LPDIRECTINPUTA ppDI, REFGUID rguid, LPDIRECTINPUTDEVICE * lplpDirectInputDevice, LPUNKNOWN pUnkOuter);

//////////////////////////////////////////////////////////////////////////
// DirectInputDevice interface

DxEmuDeclareAndDefineMethodPointer(DirectInputDevice, SetCooperativeLevel, HRESULT, LPDIRECTINPUTDEVICE lpDirectInputDevice, HWND hWnd,DWORD dwFlags);
DxEmuDeclareAndDefineMethodPointer(DirectInputDevice, GetDeviceState, HRESULT, DWORD cbData, LPVOID lpvData);

//////////////////////////////////////////////////////////////////////////

HRESULT WINAPI DxEmuMakeFunctionName(DirectInput8Create)(HINSTANCE hInstance, DWORD dwVersion, REFIID riid, LPVOID *ppvOut, LPUNKNOWN pUnkOuter)
{
	DInputFunctionProlog(hInstance, dwVersion, riid, ppvOut, pUnkOuter);

	HRESULT hResult = DxEmuFunctionToPointer(DirectInput8Create)(hInstance, dwVersion, riid, ppvOut, pUnkOuter);

	if ((hResult == DI_OK) && (*ppvOut != NULL))
	{
		// TODO:
		//LPDIRECTINPUT8A lpDD = reinterpret_cast<LPDIRECTINPUT8A>(*ppvOut);
		//DxEmuHookMethod(DirectInput, CreateDeviceA, lpDD, 3);
	}

	DInputFunctionEpilog(hResult);
}

HRESULT WINAPI DxEmuMakeFunctionName(DirectInputCreateA)(HINSTANCE hInstance, DWORD dwVersion, LPDIRECTINPUTA *ppDI, LPUNKNOWN pUnkOuter)
{
	DInputFunctionProlog(hInstance, dwVersion, ppDI, pUnkOuter);

	HRESULT hResult = DxEmuFunctionToPointer(DirectInputCreateA)(hInstance, dwVersion, ppDI, pUnkOuter);

	if ((hResult == DI_OK) && (*ppDI != NULL))
	{
		LPDIRECTINPUTA lpDD = *ppDI;
		DxEmuHookMethod(DirectInput, CreateDeviceA, lpDD, 3);
	}

	DInputFunctionEpilog(hResult);
}

HRESULT WINAPI DxEmuMakeFunctionName(DirectInputCreateW)(HINSTANCE hInstance, DWORD dwVersion, LPDIRECTINPUTW *ppDI, LPUNKNOWN pUnkOuter)
{
	DInputFunctionProlog(hInstance, dwVersion, ppDI, pUnkOuter);

	DInputFunctionEpilog(DIERR_UNSUPPORTED);
}

HRESULT WINAPI DxEmuMakeFunctionName(DirectInputCreateEx)(HINSTANCE hInstance, DWORD dwVersion, REFIID riid, LPVOID *ppvOut, LPUNKNOWN pUnkOuter)
{
	DInputFunctionProlog(hInstance, dwVersion, riid, ppvOut, pUnkOuter);

	DInputFunctionEpilog(DIERR_UNSUPPORTED);
}

//////////////////////////////////////////////////////////////////////////

HRESULT WINAPI DxEmuMakeMethodName(DirectInput, CreateDeviceA)(LPDIRECTINPUTA ppDI, REFGUID rguid, LPDIRECTINPUTDEVICE * lplpDirectInputDevice, LPUNKNOWN pUnkOuter)
{
	DInputMethodProlog(ppDI, rguid, lplpDirectInputDevice, pUnkOuter);
	
	HRESULT hResult;

	hResult = DxEmuMethodToPointer(DirectInput, CreateDeviceA)(ppDI, rguid, lplpDirectInputDevice, pUnkOuter);
	if ((hResult == DI_OK) && (*lplpDirectInputDevice != NULL))
	{
		LPDIRECTINPUTDEVICE lpDirectInputDevice = *lplpDirectInputDevice;

		if (rguid == GUID_SysKeyboard)
		{
			g_lpDIKeyboardDevice = lpDirectInputDevice;
		}
		else if (rguid == GUID_SysMouse)
		{
			g_lpDIMouseDevice = lpDirectInputDevice;
		}

		DxEmuHookMethod(DirectInputDevice, SetCooperativeLevel, lpDirectInputDevice, 13);
	}

	DInputMethodEpilog(hResult);
}

HRESULT WINAPI DxEmuMakeMethodName(DirectInputDevice, SetCooperativeLevel)(LPDIRECTINPUTDEVICE lpDirectInputDevice, HWND hWnd, DWORD dwFlags)
{
	DInputMethodProlog(lpDirectInputDevice, hWnd, dwFlags);

	DWORD dwFlagsOrg = dwFlags;
	dwFlags = DISCL_BACKGROUND | DISCL_NONEXCLUSIVE;

	HRESULT hResult;

	hResult = DxEmuMethodToPointer(DirectInputDevice, SetCooperativeLevel)(lpDirectInputDevice, hWnd, dwFlags);
	if (hResult != DI_OK)
	{
		DInputDebugLog("Unable to modify cooperative level!");
		
		dwFlags = dwFlagsOrg;
		hResult = DxEmuMethodToPointer(DirectInputDevice, SetCooperativeLevel)(lpDirectInputDevice, hWnd, dwFlags);
	}

	g_hWnd = hWnd;
	DInputMethodEpilog(hResult);
}

HRESULT WINAPI DxEmuMakeMethodName(DirectInputDevice, GetDeviceState)(DWORD cbData, LPVOID lpvData)
{
	DInputMethodProlog(cbData, lpvData);

	HRESULT hResult;

	hResult = DxEmuMethodToPointer(DirectInputDevice, GetDeviceState)(cbData, lpvData);
	if (hResult != DI_OK)
	{
		// TODO: 
		// http://msdn.microsoft.com/en-us/library/windows/desktop/microsoft.directx_sdk.idirectinputdevice8.idirectinputdevice8.getdevicestate%28v=vs.85%29.aspx
	}

	DInputMethodEpilog(hResult);
}


//////////////////////////////////////////////////////////////////////////

Bool HookDirectInputLibrary()
{
	if (g_hLibrary != NULL)
		return True;

	static const CHAR* szLibraryNames[] = {"dinput8.dll", "dinput.dll"};

	const CHAR* lpLibraryName = NULL;
	for (Int32u i = 0; i < GetArrayLength(szLibraryNames); i++)
	{
		g_hLibrary = ::GetModuleHandle(szLibraryNames[i]);
		if (g_hLibrary != NULL)
		{
			lpLibraryName = szLibraryNames[i];
			break;
		}
	}

	if (lpLibraryName == NULL)
	{
		DInputDebugLog("No DirectInput library detected...");
		return False;
	}

	DLLHook libraryHook =
	{
		lpLibraryName,
		False, NULL,
		{
			// Name of original	   Name of proxy function
			DxEmuFunctionHookEntry(DirectInput8Create),
			DxEmuFunctionHookEntry(DirectInputCreateA),
			DxEmuFunctionHookEntry(DirectInputCreateW),
			DxEmuFunctionHookEntry(DirectInputCreateEx),
			DxEmuFunctionHookEnd()
		}
	};

	DInputDebugLog("Hooking library %s...", lpLibraryName);
	if (!HookLibrary(&libraryHook))
		DInputDebugLog("Unable to hook library!");

	return True;
}