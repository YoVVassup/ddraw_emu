#pragma once

#include <ddraw/iddraw_base.hpp>
#include <dxemu/dxemu_interface_wrapper.hpp>

//////////////////////////////////////////////////////////////////////////

class CDirectDraw7;
class CDirectDrawSurface7;

class CDirectDrawGammaControl : DDrawIntefaceInheritance2(DirectDrawGammaControl)
{
public:
#if DDRAW_PROXY
	CDirectDrawGammaControl(LPDIRECTDRAWGAMMACONTROL lpDDGammaControl, CDDrawBaseClass* parentObject = NULL);
#else
	CDirectDrawGammaControl(CDirectDraw7* directDraw, CDDrawBaseClass* parentObject = NULL);
#endif // DDRAW_PROXY

	virtual ~CDirectDrawGammaControl(Void);

	/*** IUnknown methods ***/
	HRESULT STDCALL QueryInterface(REFIID riid, LPVOID FAR * ppvObj);
	ULONG STDCALL AddRef(Void);
	ULONG STDCALL Release(Void);

	/*** IDirectDrawGammaRamp methods ***/
	HRESULT STDCALL GetGammaRamp(DWORD dwFlags, LPDDGAMMARAMP lpRampData);
	HRESULT STDCALL SetGammaRamp(DWORD dwFlags, LPDDGAMMARAMP lpRampData);

	//////////////////////////////////////////////////////////////////////////

#if DDRAW_PROXY
	LPDIRECTDRAWGAMMACONTROL FAR getOriginalInterface() {return m_iddrawGammaControl;}
#endif // DDRAW_PROXY

	HRESULT initializeInternal(LPDIRECTDRAW lpDD/*, DWORD dwFlags*/);
	CDirectDrawGammaControl* FAR getInterfacePointer() {return this;} // there are no parents!

	DDrawDeclarePointerTables(LPDIRECTDRAWGAMMACONTROL);

private:
#if DDRAW_PROXY
	LPDIRECTDRAWGAMMACONTROL FAR m_iddrawGammaControl;
#else
	CDirectDraw7* m_directDraw;
	CDirectDrawSurface7* m_surface;
	
#endif // DDRAW_PROXY

	CDDrawBaseClass* m_parentObject;
	/*volatile*/ Void* m_sourceAddress;

	friend class CDirectDrawSurface7;
};