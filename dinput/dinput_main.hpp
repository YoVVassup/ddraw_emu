#pragma once

#include <dinput/dinput_common.hpp>

//////////////////////////////////////////////////////////////////////////

HRESULT WINAPI DxEmuMakeFunctionName(DirectInput8Create)(HINSTANCE hInstance, DWORD dwVersion, REFIID riid, LPVOID *ppvOut, LPUNKNOWN pUnkOuter);
HRESULT WINAPI DxEmuMakeFunctionName(DirectInputCreateA)(HINSTANCE hInstance, DWORD dwVersion, LPDIRECTINPUTA *ppDI, LPUNKNOWN pUnkOuter);
HRESULT WINAPI DxEmuMakeFunctionName(DirectInputCreateW)(HINSTANCE hInstance, DWORD dwVersion, LPDIRECTINPUTW *ppDI, LPUNKNOWN pUnkOuter);
HRESULT WINAPI DxEmuMakeFunctionName(DirectInputCreateEx)(HINSTANCE hInstance, DWORD dwVersion, REFIID riid, LPVOID *ppvOut, LPUNKNOWN pUnkOuter);

//////////////////////////////////////////////////////////////////////////

HRESULT WINAPI DxEmuMakeMethodName(DirectInput, CreateDeviceA)(LPDIRECTINPUTA ppDI, REFGUID rguid, LPDIRECTINPUTDEVICE * lplpDirectInputDevice, LPUNKNOWN pUnkOuter);

//////////////////////////////////////////////////////////////////////////

HRESULT WINAPI DxEmuMakeMethodName(DirectInputDevice, SetCooperativeLevel)(LPDIRECTINPUTDEVICE lpDirectInputDevice, HWND hWnd, DWORD dwFlags);

//////////////////////////////////////////////////////////////////////////

Bool HookDirectInputLibrary();

//////////////////////////////////////////////////////////////////////////