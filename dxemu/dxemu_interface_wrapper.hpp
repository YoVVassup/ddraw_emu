#pragma once

//////////////////////////////////////////////////////////////////////////
// Marker base for classes that implement a DirectDraw interface directly.
// It adds no data and no virtual functions, so the object layout stays the
// same as the original COM interface layout.

template<typename InterfaceClass>
class CDxEmuInterfaceWrapper
{
};
