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

	virtual void onDirectDrawDestroyed() {}

	CDDrawBaseClass* findInterfaceWrapper(DxEmu::InterfaceType interfaceType) const;
	Void addInterfaceWrapper(CDDrawBaseClass* wrapper);

private:
	static const Int32u MaxInterfaceWrappers = 4;
	CDDrawBaseClass* m_interfaceWrappers[MaxInterfaceWrappers];

private:

};

// All DirectDraw wrapper/core objects inherit the COM interface first (vtable pointer only)
// and CDDrawBaseClass second. This helper obtains the base subobject without fake casts.
inline CDDrawBaseClass* getBaseClassFromInterface(Void* lpInterface)
{
	if (lpInterface == NULL)
		return NULL;
	return reinterpret_cast<CDDrawBaseClass*>(reinterpret_cast<Int8u*>(lpInterface) + sizeof(Void*));
}

inline Void* getInterfaceFromBaseClass(CDDrawBaseClass* lpBaseClass)
{
	if (lpBaseClass == NULL)
		return NULL;
	return reinterpret_cast<Void*>(reinterpret_cast<Int8u*>(lpBaseClass) - sizeof(Void*));
}
