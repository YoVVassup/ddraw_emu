#pragma once

#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef _CRT_SECURE_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS
#endif

#include <windows.h>
#include <psapi.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <stdlib.h>
#include <assert.h>

//////////////////////////////////////////////////////////////////////////
// Basic types (replaces CMFramework)

typedef char Char;
typedef void Void;
typedef int Bool;

static const Bool True = 1;
static const Bool False = 0;

typedef unsigned char Int8u;
typedef signed char Int8s;
typedef unsigned short Int16u;
typedef signed short Int16s;
typedef unsigned int Int32u;
typedef signed int Int32s;
typedef float Int32f;
typedef double Int64f;
typedef unsigned long long Int64u;
typedef signed long long Int64s;

#ifndef STDCALL
#define STDCALL __stdcall
#endif

//////////////////////////////////////////////////////////////////////////
// Common macros (replaces CMFramework / Utils)

#define GetArrayLength(Array) (sizeof(Array) / sizeof((Array)[0]))
#define GetRectWidth(Rect) ((Rect)->right - (Rect)->left)
#define GetRectHeight(Rect) ((Rect)->bottom - (Rect)->top)
#define RoundSize(Size, Align) (((Size) + ((Align) - 1)) & ~((Align) - 1))
#ifdef _MSC_VER
#define TypeAlign(Value) __declspec(align(Value))
#else
#define TypeAlign(Value) __attribute__((aligned(Value)))
#endif

#define AtomicInc(Value) InterlockedIncrement(reinterpret_cast<volatile LONG*>(Value))
#define AtomicDec(Value) InterlockedDecrement(reinterpret_cast<volatile LONG*>(Value))

#define InitMutex(Mutex) InitializeCriticalSection(Mutex)
#define LockMutex(Mutex) EnterCriticalSection(Mutex)
#define UnlockMutex(Mutex) LeaveCriticalSection(Mutex)
#define DeleteMutex(Mutex) DeleteCriticalSection(Mutex)

//////////////////////////////////////////////////////////////////////////
// Output paths

#define DXEMU_PATH_BASE "./DxEmu/"
#define DXEMU_PATH_LOGS "./DxEmu/Logs/"
#define DXEMU_PATH_SHADERS "./DxEmu/Shaders/"
#define DXEMU_PATH_DDRAW_SHADER "./DxEmu/Shaders/"
#define DXEMU_PATH_DDRAW_SNAPSHOT "./DxEmu/SurfaceSnapshots/"

//////////////////////////////////////////////////////////////////////////
// Utils (replaces CMFramework Utils)

namespace Utils
{
	struct FileVersionInfo
	{
		struct Query
		{
			Char fileVersion[64];
			Char productVersion[64];
			Char productName[256];
			Char fileDescription[256];
		} query;

		Char fileVersionText[64];
		Char productVersionText[64];
	};

	Bool getFileVersionInfo(const Char* fileName, FileVersionInfo& fileVersionInfo);

	template<typename Type>
	inline Type min(Type value1, Type value2) { return (value1 < value2) ? value1 : value2; }

	template<typename Type>
	inline Type max(Type value1, Type value2) { return (value1 > value2) ? value1 : value2; }

	template<typename Type>
	inline Type clampValue(Type value, Type minValue, Type maxValue)
	{
		if (value < minValue) return minValue;
		if (value > maxValue) return maxValue;
		return value;
	}

	inline Void copyMemory(Void* target, const Void* source, Int32u size)
	{
		if ((target != NULL) && (source != NULL) && (size > 0)) memcpy(target, source, size);
	}

	inline Void eraseMemory(Void* target, Int32u size)
	{
		if ((target != NULL) && (size > 0)) memset(target, 0, size);
	}

	inline Int32u stringLength(const Char* string)
	{
		return (string != NULL) ? static_cast<Int32u>(strlen(string)) : 0;
	}

	inline Int32u bitScan(Int32u mask)
	{
		if (mask == 0) return 0;
		Int32u index = 0;
		while ((mask & 1) == 0) { mask >>= 1; index++; }
		return index;
	}

	Bool isFileExists(const Char* fileName);
	Int32s loadResource(LPCSTR resourceName, Void* buffer, Int32u bufferSize);
	Void getSystemTime(SYSTEMTIME& systemTime);
}

//////////////////////////////////////////////////////////////////////////
// DxEmu enums

namespace DxEmu
{
	enum ModuleType
	{
		ModuleUnknown = 0,
		ModuleDirectDraw,
		ModuleDirectInput,
		ModuleDirectShow,
		ModuleDirect3D7,
	};

	enum InterfaceClass
	{
		ClassIUnknown = 0,
		ClassIDirectDraw,
		ClassIDirectDrawSurface,
		ClassIDirectDrawPalette,
		ClassIDirectDrawClipper,
		ClassIDirectDrawColorControl,
		ClassIDirectDrawGammaControl,
		ClassIDirectInput,
		ClassIDirectInputDevice,
		ClassIDirectShow,
	};

	enum InterfaceType
	{
		TypeIUnknown = 0,

		TypeIDirectDraw1,
		TypeIDirectDraw2,
		TypeIDirectDraw3,
		TypeIDirectDraw4,
		TypeIDirectDraw7,

		TypeIDirectDrawSurface1,
		TypeIDirectDrawSurface2,
		TypeIDirectDrawSurface3,
		TypeIDirectDrawSurface4,
		TypeIDirectDrawSurface7,

		TypeIDirectDrawPalette,
		TypeIDirectDrawClipper,
		TypeIDirectDrawColorControl,
		TypeIDirectDrawGammaControl,

		TypeIDirectInput,
		TypeIDirectInput2,
		TypeIDirectInput7,
		TypeIDirectInput8,
		TypeIDirectInputDevice,
		TypeIDirectInputDevice2,
		TypeIDirectInputDevice7,
		TypeIDirectInputDevice8,

		TypeIDirect3D7,
		TypeIDirect3DDevice7,

		TypeIDirectShow,
	};

	// Config //////////////////////////////////////////////////////////////

	struct Config
	{
		static const Char* const FileName;

		struct ApplicationSettings
		{
			Bool forceSingleCore;

			struct DebugSettings
			{
				Bool enabled;
			} debug;
		} application;

		struct WindowSettings
		{
			Bool forceWindowed;
			Bool forceFullscreen;
			Bool forceGeometry;
			// Gates programmatic resize (SetWindowPos). User border resize is always blocked.
			Bool allowProgrammaticResize;
			Bool allowMovement;
			Bool multiMonitor;
			DWORD forcedWidth;
			DWORD forcedHeight;
			DWORD forcedBpp;
			INT forcedXPos;
			INT forcedYPos;
		} window;

		struct GraphicsSettings
		{
			struct RenderingSettings
			{
				struct TextureSettings
				{
					Int32u minFilter;
					Int32u magFilter;
					Int32u maxAnisotropy;
				} texture;
			} rendering;
		} graphics;

		struct ApiSpecific
		{
			struct DirectDrawSettings
			{
				enum SurfaceSnapshotFlags
				{
					SnapshotLock = (1 << 0),
					SnapshotBefore = (1 << 1),
					SnapshotAfter = (1 << 2),
				};

				DWORD surfaceSnapshots;
				Int32u surfaceBorder;
			} directDraw;
		} apiSpecific;

		Config();
		void setDefaults();
		Bool loadFromFile(const Char* fileName);
	};

	// Application info ////////////////////////////////////////////////////

	struct ApplicationInfo
	{
		HINSTANCE hInstance;
		Config config;
		Char szModuleFileName[4096];
		Char szCommandLine[4096];
		Utils::FileVersionInfo fileVersionInfo;
		MODULEINFO moduleInfo;
		STARTUPINFO startupInfo;

		static ApplicationInfo& getInstance();
	};

	// Functions ///////////////////////////////////////////////////////////

	void ensureOutputDirectories();
	void debugLog(const char* module, const char* format, ...);
	void debugLogText(const char* module, const char* text);
	bool isDebugEnabled();
	void closeDebugLog();
	void debugLogFlags(const char* module, const char* type, DWORD flags);
	void hookMethod(void* interfacePointer, int index, void* newFunction, void** originalFunction);

	InterfaceClass guidToInterfaceClass(REFCLSID rclsid, ModuleType* moduleType);
	InterfaceType guidToInterfaceType(ModuleType moduleType, REFIID riid);
	const Char* interfaceTypeToString(InterfaceType type);
	const Char* interfaceClassToString(InterfaceClass type);
	HWND findMainWindow(HWND* lastWindow);

	//////////////////////////////////////////////////////////////////////////
	// Debug logging macros

	#define DxEmuEmptyLine ((void)0)

	#define DxEmuDebugLog(Module, ...) DxEmu::debugLog(#Module, __VA_ARGS__)
	#define DxEmuDebugLogCustom(Module, Name, ...) ((void)0)

	#if defined(DXEMU_DEBUG) && DXEMU_DEBUG
	#define DxEmuDebugLogAssert(Module, Expression, Expected, Name, File, Line) \
		do { \
			const DWORD _dxemuActual = static_cast<DWORD>(Expression); \
			const DWORD _dxemuExpected = static_cast<DWORD>(Expected); \
			if (_dxemuActual != _dxemuExpected) \
				DxEmu::debugLog(#Module, "%s(%d): %s failed [actual = 0x%.8X; expected = 0x%.8X]", \
					File, Line, Name, _dxemuActual, _dxemuExpected); \
		} while (0)
	#define DxEmuDebugLogFlags(Module, Type, Flags) DxEmu::debugLogFlags(#Module, #Type, static_cast<DWORD>(Flags))
	#define DxEmuDebugLogObject(Module, Object) DxEmu::debugLogObjectImpl(#Module, #Object, (Object))
	#else
	#define DxEmuDebugLogAssert(Module, Expression, Expected, Name, File, Line) ((void)0)
	#define DxEmuDebugLogFlags(Module, Type, Flags) ((void)0)
	#define DxEmuDebugLogObject(Module, Object) ((void)0)
	#endif

	template<typename Type>
	inline void debugLogObjectImpl(const char* module, const char* expression, const Type& value)
	{
		(void)value;
		debugLog(module, "%s", expression);
	}

	//////////////////////////////////////////////////////////////////////////
	// COM call helpers

	#define DxEmuFunctionProlog(Module, ...) ((void)0)
	#define DxEmuFunctionEpilog(Module, ...) return (__VA_ARGS__)
	#define DxEmuFunctionEpilogNoResult(Module) ((void)0)
	#define DxEmuMethodProlog(Module, ...) ((void)0)
	#define DxEmuMethodEpilog(Module, ...) return (__VA_ARGS__)
	#define DxEmuFunctionFormat(Module, ...) ((void)0)
	#define DxEmuWinCheckError(Module, ...) ((void)0)

	#define DxEmuCallMethod(Module, Method) getOriginalInterface()->Method
	#define DxEmuCallRedirect(Module, Method) return m_childObject->Method

	#define DxEmuInterfaceConstructorProlog(Module, InterfaceName) \
		this->initInstance(DxEmu::Type##InterfaceName, #InterfaceName)
	#define DxEmuTypeIDestructorProlog(Module, InterfaceName) ((void)0)

	//////////////////////////////////////////////////////////////////////////
	// Safe structure copy (respects dwSize field of target and source)

	#define DxEmuSafeStructCopy(Target, Source, SizeField) \
		do { \
			if (((Target) != NULL) && ((Source) != NULL)) { \
				DWORD _dxemuTargetSize = static_cast<DWORD>((Target)->SizeField); \
				DWORD _dxemuSourceSize = static_cast<DWORD>((Source)->SizeField); \
				DWORD _dxemuCopySize = (_dxemuTargetSize < _dxemuSourceSize) ? _dxemuTargetSize : _dxemuSourceSize; \
				if (_dxemuCopySize > 0) memcpy((Target), (Source), _dxemuCopySize); \
				(Target)->SizeField = _dxemuTargetSize; \
			} \
		} while (0)

	//////////////////////////////////////////////////////////////////////////
	// Flags to string helper used by ddraw_common.cpp

	#define DxEmuProcessFlagBegin() \
		Int32s _dxemuLength = 0; \
		Bool _dxemuFirstFlag = True; \
		if ((buffer == NULL) || (size <= 0)) return 0; \
		buffer[0] = '\0'

	#define DxEmuProcessFlag(Flag) \
		do { \
			if ((dwFlags & (Flag)) == (Flag)) { \
				_dxemuLength += sprintf_s((buffer + _dxemuLength), (size - _dxemuLength), "%s%s", \
					(_dxemuFirstFlag ? "" : " | "), #Flag); \
				_dxemuFirstFlag = False; \
			} \
		} while (0)

	#define DxEmuProcessFlagEnd() \
		if (_dxemuLength >= size) _dxemuLength = size - 1; \
		buffer[_dxemuLength] = '\0'; \
		return _dxemuLength

	//////////////////////////////////////////////////////////////////////////
	// API hooking (used by ddraw_main.cpp / dinput_main.cpp)

	#define DxEmuMakeFunctionName(Name) DxEmuProxy_##Name
	#define DxEmuMakeMethodName(Class, Method) DxEmuProxyMethod_##Class##_##Method

	#define DxEmuDeclareAndDefineFunctionPointer(Name, ResultType, ...) \
		typedef ResultType (WINAPI* DxEmuFunctionType_##Name)(__VA_ARGS__); \
		static DxEmuFunctionType_##Name DxEmuOriginal_##Name = NULL; \
		ResultType WINAPI DxEmuMakeFunctionName(Name)(__VA_ARGS__);

	#define DxEmuFunctionToPointer(Name) DxEmuOriginal_##Name

	#define DxEmuFunctionHookEntry(Name) \
		{ #Name, reinterpret_cast<void*>(&DxEmuMakeFunctionName(Name)), NULL, \
			reinterpret_cast<void**>(&DxEmuFunctionToPointer(Name)) }
	#define DxEmuFunctionHookEnd() { NULL, NULL, NULL, NULL }

	#define DxEmuDeclareAndDefineMethodPointer(Class, Method, ResultType, ...) \
		typedef ResultType (WINAPI* DxEmuMethodType_##Class##_##Method)(__VA_ARGS__); \
		static DxEmuMethodType_##Class##_##Method DxEmuOriginalMethod_##Class##_##Method = NULL; \
		ResultType WINAPI DxEmuMakeMethodName(Class, Method)(__VA_ARGS__);

	#define DxEmuMethodToPointer(Class, Method) DxEmuOriginalMethod_##Class##_##Method

	#define DxEmuHookMethod(Class, Method, InterfacePointer, Index) \
		DxEmu::hookMethod(reinterpret_cast<void*>(InterfacePointer), (Index), \
			reinterpret_cast<void*>(&DxEmuMakeMethodName(Class, Method)), \
			reinterpret_cast<void**>(&DxEmuMethodToPointer(Class, Method)))

} // namespace DxEmu
