#include <ddraw/iddraw_base.hpp>

//////////////////////////////////////////////////////////////////////////

CDDrawBaseClass::CDDrawBaseClass()
{
	for (Int32u i = 0; i < MaxInterfaceWrappers; i++)
		m_interfaceWrappers[i] = NULL;
}

CDDrawBaseClass::~CDDrawBaseClass()
{
	// Wrappers share the core object's reference count. The core owns them
	// and deletes them here, after the derived core destructor has finished.
	for (Int32u i = 0; i < MaxInterfaceWrappers; i++)
	{
		CDDrawBaseClass* wrapper = m_interfaceWrappers[i];
		m_interfaceWrappers[i] = NULL;
		delete wrapper;
	}
}

BOOL CDDrawBaseClass::hasSurfaceDesc2() const
{
	if (m_interfaceType < DxEmu::TypeIDirectDraw4)
		return False;

	if ((m_interfaceType >= DxEmu::TypeIDirectDrawSurface1) && (m_interfaceType < DxEmu::TypeIDirectDrawSurface4))
		return False;
	
	return True;
}

BOOL CDDrawBaseClass::hasSurfaceCaps2() const
{
	return hasSurfaceDesc2();
}

BOOL CDDrawBaseClass::hasSurfaceLockRect() const
{
	return hasSurfaceDesc2();
}

CDDrawBaseClass* CDDrawBaseClass::findInterfaceWrapper(DxEmu::InterfaceType interfaceType) const
{
	for (Int32u i = 0; i < MaxInterfaceWrappers; i++)
	{
		CDDrawBaseClass* wrapper = m_interfaceWrappers[i];
		if ((wrapper != NULL) && (wrapper->getInterfaceType() == interfaceType))
			return wrapper;
	}

	return NULL;
}

Void CDDrawBaseClass::addInterfaceWrapper(CDDrawBaseClass* wrapper)
{
	if (wrapper == NULL)
		return;

	for (Int32u i = 0; i < MaxInterfaceWrappers; i++)
	{
		if (m_interfaceWrappers[i] == NULL)
		{
			m_interfaceWrappers[i] = wrapper;
			return;
		}
	}

	DDrawErrorLog("Too many DirectDraw interface wrappers!");
}
