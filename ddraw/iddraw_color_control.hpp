#pragma once

#include <ddraw/iddraw_base.hpp>
#include <dxemu/dxemu_interface_wrapper.hpp>

//////////////////////////////////////////////////////////////////////////

class CDirectDraw7;

class CDirectDrawColorControl : DDrawIntefaceInheritance2(DirectDrawColorControl)
{
public:
#if DDRAW_PROXY
	CDirectDrawColorControl(LPDIRECTDRAWCOLORCONTROL lpDDColorControl);
#else
	CDirectDrawColorControl(CDirectDraw7* directDraw);
#endif // DDRAW_PROXY

	virtual ~CDirectDrawColorControl(Void);

	/*** IUnknown methods ***/
	HRESULT STDCALL QueryInterface(REFIID riid, LPVOID FAR * ppvObj);
	ULONG STDCALL AddRef(Void);
	ULONG STDCALL Release(Void);

	/*** IDirectDrawGammaRamp methods ***/
	HRESULT STDCALL GetColorControls(LPDDCOLORCONTROL lpColorControl);
	HRESULT STDCALL SetColorControls(LPDDCOLORCONTROL lpColorControl);

	//////////////////////////////////////////////////////////////////////////

#if DDRAW_PROXY
	LPDIRECTDRAWCOLORCONTROL FAR getOriginalInterface() {return m_iddrawGammaControl;}
#endif // DDRAW_PROXY

	HRESULT initializeInternal(LPDIRECTDRAW lpDD/*, DWORD dwFlags*/);

	DDrawDeclarePointerTables(LPDIRECTDRAWCOLORCONTROL);

private:
#if DDRAW_PROXY
	LPDIRECTDRAWCOLORCONTROL FAR m_iddrawGammaControl;
#else
#endif // DDRAW_PROXY
};