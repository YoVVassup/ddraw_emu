#pragma once

#include <ddraw/ddraw_common.hpp>
#include <dxemu/dxemu_base_class.hpp>

//////////////////////////////////////////////////////////////////////////

class CDDrawBaseClass : public CDxEmuBaseClass
{
public:
	CDDrawBaseClass();
	virtual ~CDDrawBaseClass();

	Bool hasSurfaceDesc2() const;
	Bool hasSurfaceCaps2() const;
	Bool hasSurfaceLockRect() const;

protected:

private:

};

