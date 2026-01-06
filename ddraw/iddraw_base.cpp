#include <ddraw/iddraw_base.hpp>

//////////////////////////////////////////////////////////////////////////

CDDrawBaseClass::CDDrawBaseClass()
{

}

CDDrawBaseClass::~CDDrawBaseClass()
{

}

Bool CDDrawBaseClass::hasSurfaceDesc2() const
{
	if (m_interfaceType < DxEmu::TypeIDirectDraw4)
		return False;

	if ((m_interfaceType >= DxEmu::TypeIDirectDrawSurface1) && (m_interfaceType < DxEmu::TypeIDirectDrawSurface4))
		return False;
	
	return True;
}

Bool CDDrawBaseClass::hasSurfaceCaps2() const
{
	return hasSurfaceDesc2();
}

Bool CDDrawBaseClass::hasSurfaceLockRect() const
{
	return hasSurfaceDesc2();
}