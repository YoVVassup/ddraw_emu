#include <dxemu/dxemu_base_class.hpp>

//////////////////////////////////////////////////////////////////////////

CDxEmuBaseClass::CDxEmuBaseClass()
{
	m_lReferenceCount = 1;
	m_bDeleting = 0;
	m_lCallCounter = 0;
	m_interfaceType = DxEmu::TypeIUnknown;
	m_instanceName[0] = '\0';
}

ULONG CDxEmuBaseClass::increaseReference()
{
	return static_cast<ULONG>(InterlockedIncrement(&m_lReferenceCount));
}

ULONG CDxEmuBaseClass::decreaseReference()
{
	LONG result = InterlockedDecrement(&m_lReferenceCount);
	if (result == 0)
	{
		if (InterlockedExchange(&m_bDeleting, 1) == 0)
			delete this;
	}
	else if (result < 0)
	{
		result = 0;
	}
	return static_cast<ULONG>(result);
}

LONG CDxEmuBaseClass::increaseCallCounter()
{
	return InterlockedIncrement(&m_lCallCounter);
}

LONG CDxEmuBaseClass::decreaseCallCounter()
{
	return InterlockedDecrement(&m_lCallCounter);
}

DxEmu::InterfaceType CDxEmuBaseClass::getInterfaceType() const
{
	return m_interfaceType;
}

const Char* CDxEmuBaseClass::getInstanceName() const
{
	if (m_instanceName[0] == '\0')
	{
		static volatile LONG s_instanceCounter = 0;
		const LONG index = InterlockedIncrement(&s_instanceCounter);
		const Char* typeName = DxEmu::interfaceTypeToString(m_interfaceType);
		sprintf_s(m_instanceName, sizeof(m_instanceName), "%s_%d", typeName, index);
	}
	return m_instanceName;
}

void CDxEmuBaseClass::initInstance(DxEmu::InterfaceType interfaceType, const Char* interfaceName)
{
	m_interfaceType = interfaceType;
	if (interfaceName != NULL)
	{
		strcpy_s(m_instanceName, sizeof(m_instanceName), interfaceName);
	} else m_instanceName[0] = '\0';
}
