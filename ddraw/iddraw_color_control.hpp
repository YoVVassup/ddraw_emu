#pragma once

#include <ddraw/iddraw_base.hpp>
#include <dxemu/dxemu_interface_wrapper.hpp>

//////////////////////////////////////////////////////////////////////////

class CDirectDraw7;
class CDirectDrawSurface7;

class CDirectDrawColorControl : DDrawIntefaceInheritance2(DirectDrawColorControl)
{
public:
#if DDRAW_PROXY
	CDirectDrawColorControl(LPDIRECTDRAWCOLORCONTROL lpDDColorControl, CDDrawBaseClass* parentObject = NULL);
#else
	CDirectDrawColorControl(CDirectDraw7* directDraw, CDDrawBaseClass* parentObject = NULL);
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
	CDirectDrawColorControl* FAR getInterfacePointer() {return this;} // there are no parents!

	DDrawDeclarePointerTables(LPDIRECTDRAWCOLORCONTROL);

private:
#if DDRAW_PROXY
	LPDIRECTDRAWCOLORCONTROL FAR m_iddrawGammaControl;
#else
	CDirectDraw7* m_directDraw;
	CDirectDrawSurface7* m_surface;
	
#endif // DDRAW_PROXY

	CDDrawBaseClass* m_parentObject;
	/*volatile*/ Void* m_sourceAddress;

	friend class CDirectDrawSurface7;
};