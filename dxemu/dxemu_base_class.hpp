#pragma once

#include <dxemu/dxemu_common.hpp>

//////////////////////////////////////////////////////////////////////////

class CDxEmuBaseClass
{
public:
	CDxEmuBaseClass();
	virtual ~CDxEmuBaseClass() {}
	ULONG increaseReference();
	ULONG decreaseReference();

	LONG increaseCallCounter();
	LONG decreaseCallCounter();

	DxEmu::InterfaceType getInterfaceType() const;
	const Char* getInstanceName() const;

protected:
	void initInstance(DxEmu::InterfaceType interfaceType, const Char* interfaceName);

	volatile LONG m_lReferenceCount;
	volatile LONG m_bDeleting;
	volatile LONG m_lCallCounter;
	DxEmu::InterfaceType m_interfaceType;
	mutable Char m_instanceName[128];
};
