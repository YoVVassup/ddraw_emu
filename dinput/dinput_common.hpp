#pragma once

#include <dxemu/dxemu_common.hpp>
#include <directx8/include/dinput.h>

//////////////////////////////////////////////////////////////////////////

#ifdef DXEMU_DEBUG
	#define DINPUT_DEBUG 1
#else
	#define DINPUT_DEBUG 0
#endif // DXEMU_DEBUG

//////////////////////////////////////////////////////////////////////////

#if DINPUT_DEBUG && DXEMU_DEBUG
	#define DInputDebugLog(Format, ...) DxEmuDebugLog(DirectInput, Format, ##__VA_ARGS__)
	#define DInputDebugLogObject(Object) DxEmuDebugLogObject(DirectInput, Object)
	#define DInputDebugLogFlags(Type, Flags) DxEmuDebugLogFlags(DirectInput, Type, Flags)
	#define DInputDebugLogCustom(Name, ...) DxEmuDebugLogCustom(DirectInput, Name, ##__VA_ARGS__)
#else
	#define DInputDebugLog(...) DxEmuEmptyLine
	#define DInputDebugLogObject(...) DxEmuEmptyLine
	#define DInputDebugLogFlags(...) DxEmuEmptyLine
	#define DInputDebugLogCustom(...) DxEmuEmptyLine
#endif // DDRAW_DEBUG

//////////////////////////////////////////////////////////////////////////

namespace DInput
{

}