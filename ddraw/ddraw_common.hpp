#pragma once

#include <dxemu/dxemu_common.hpp>
#include <directdraw/Include/ddraw.h>

//////////////////////////////////////////////////////////////////////////

#ifdef DXEMU_DEBUG
	#define DDRAW_DEBUG 1
#else
	#define DDRAW_DEBUG 0
#endif // DXEMU_DEBUG

#define DDRAW_PROXY 0

#if !DDRAW_PROXY
	#ifndef DDRAW_DIRECT3D
		#define DDRAW_DIRECT3D 0
	#endif // DDRAW_DIRECT3D
	#define DDRAW_SOFTWARE 0
	#define DDRAW_OPENGL (!DDRAW_SOFTWARE && !DDRAW_DIRECT3D)
#endif // DDRAW_PROXY

#if DDRAW_OPENGL
	#define DDRAW_GL_USE_PIXEL_BUFFER 0
#endif // DDRAW_OPENGL

#define DDRAW_INGAME_RENDER 1
#define DDRAW_FAST_LOCK 1
#define DDRAW_NO_LOCK_MSG 1
#define DDRAW_USE_RENDER_THREAD 0

//////////////////////////////////////////////////////////////////////////

#if DDRAW_PROXY
	#pragma comment(lib, "ddraw.lib")
#else
	#if DDRAW_OPENGL
		#include <glad/gl.h>
		#include <glad/wgl.h>
		// Declared by wingdi.h in some SDKs and missing in others.
		extern "C" BOOL WINAPI wglSwapBuffers(HDC hDC);
		Bool initializeOpenGLLoader();
		#define DDrawGLCheckError() DxEmuDebugLogAssert(DirectDraw, glGetError(), GL_NO_ERROR, "OpenGL", __FILE__, __LINE__)
	#elif DDRAW_DIRECT3D
		#include <D3D9.h>
		//#pragma comment(lib, "d3d9.lib")
	#endif // DDRAW_OPENGL
#endif // DDRAW_PROXY

//#pragma comment(lib, "dxguid.lib")

//////////////////////////////////////////////////////////////////////////

// Runtime-gated detailed logging (enable with debug=1 in dxemu.ini).
// Formatting helpers follow JeremyAnsel/ddraw_logger (MIT license).
#define DDrawDebugLog(Format, ...) \
	do { if (DxEmu::isDebugEnabled()) DxEmu::debugLog("DirectDraw", Format, ##__VA_ARGS__); } while (0)
#define DDrawDebugLogObject(Object) \
	do { if (DxEmu::isDebugEnabled()) DirectDraw::logObject(#Object, (Object)); } while (0)
#define DDrawDebugLogFlags(Type, Flags) \
	do { if (DxEmu::isDebugEnabled()) DirectDraw::logFlags(#Flags, DirectDraw::Type, (Flags)); } while (0)
#define DDrawDebugLogCustom(...) ((void)0)

#define DDrawErrorLog(Format, ...) DxEmu::debugLog("DirectDraw", "Error: " Format, ##__VA_ARGS__)

//////////////////////////////////////////////////////////////////////////

class CDDrawBaseClass;
class CDirectDrawSurface7;

namespace DirectDraw
{
	enum FlagsType
	{
		FlagsPixelFormat,
		FlagsCoopLevel,
		FlagsColorKey,
		FlagsSurfaceDesc,
		FlagsSurfaceLock,
		FlagsSurfaceFlip,
		FlagsSurfaceBlit,
		FlagsSurfaceBlitBatch,
		FlagsSurfaceBlitFast,
		FlagsSurfaceBlitFx,
		FlagsPaletteCaps,
		FlagsEnumDisplayModes
	};

	namespace Detail
	{	
		Int32s pixelFormatFlagsToString(DWORD dwFlags, Char* buffer, Int32s size);
		Int32s coopLevelFlagsToString(DWORD dwFlags, Char* buffer, Int32s size);

		Int32s ddsCaps1ToString(DWORD dwCaps, Char* buffer, Int32s size);
		Int32s ddsCaps2ToString(DWORD dwCaps2, Char* buffer, Int32s size);

		Int32s colorKeyFlagsToString(DWORD dwFlags, Char* buffer, Int32s size);
		Int32s surfaceDescFlagsToString(DWORD dwFlags, Char* buffer, Int32s size);
		Int32s surfaceLockFlagsToString(DWORD dwFlags, Char* buffer, Int32s size);
		Int32s surfaceFlipFlagsToString(DWORD dwFlags, Char* buffer, Int32s size);
		Int32s surfaceBlitFlagsToString(DWORD dwFlags, Char* buffer, Int32s size);
		Int32s surfaceBlitBatchFlagsToString(DWORD dwFlags, Char* buffer, Int32s size);
		Int32s surfaceBlitFastFlagsToString(DWORD dwFlags, Char* buffer, Int32s size);
		Int32s surfaceBlitFxFlagsToString(DWORD dwFlags, Char* buffer, Int32s size);

		Int32s paletteCapsFlagsToString(DWORD dwFlags, Char* buffer, Int32s size);
		Int32s enumDisplayModesFlagsToString(DWORD dwFlags, Char* buffer, Int32s size);
	}

	//////////////////////////////////////////////////////////////////////////

	Int32s objectToString(const LPDDSCAPS lpDDSCaps, Char* buffer, Int32s size);
	Int32s objectToString(const LPDDSCAPS2 lpDDSCaps2, Char* buffer, Int32s size);
	Int32s objectToString(const LPDDSURFACEDESC2 lpDDSurfaceDesc2, Char* buffer, Int32s size);
	Int32s objectToString(const LPDDPIXELFORMAT lpDDPixelFormat, Char* buffer, Int32s size);
	Int32s objectToString(const LPRECT lpRect, Char* buffer, Int32s size);
	Int32s objectToString(const LPGUID lpGUID, Char* buffer, Int32s size);
	Int32s objectToString(REFCLSID rclsid, Char* buffer, Int32s size);
	Int32s objectToString(const IID& rclsid, Char* buffer, Int32s size);
	Int32s objectToString(const LPDIRECTDRAW lpDD, Char* buffer, Int32s size);
	Int32s objectToString(const LPDIRECTDRAW7 lpDD, Char* buffer, Int32s size);
	Int32s objectToString(const LPDIRECTDRAWSURFACE7 lpDDSurface, Char* buffer, Int32s size);
	Int32s objectToString(const LPDIRECTDRAWPALETTE lpDDPalette, Char* buffer, Int32s size);
	Int32s objectToString(const LPDIRECTDRAWCLIPPER lpDDClipper, Char* buffer, Int32s size);
	Int32s objectToString(const LPDDCOLORKEY lpDDColorKey, Char* buffer, Int32s size);
	Int32s objectToString(const LPDDBLTFX lpDDBltFx, Char* buffer, Int32s size);
	Int32s objectToString(const LPDDBLTBATCH lpDDBltBatch, Char* buffer, Int32s size);
	Int32s objectToString(HWND hWnd, Char* buffer, Int32s size);

	template<typename Type>
	Void logObject(const Char* variableName, const Type variableData);

	Int32s flagsToString(FlagsType flagsType, DWORD dwFlags, Char* buffer, Int32s size);
	Void logFlags(const Char* variableName, FlagsType flagsType, DWORD dwFlags);

	Bool convertSurfaceDesc(LPDDSURFACEDESC lpDDSurfaceDesc, const LPDDSURFACEDESC2 lpDDSurfaceDesc2);
	Bool convertSurfaceDesc(LPDDSURFACEDESC2 lpDDSurfaceDesc2, const LPDDSURFACEDESC lpDDSurfaceDesc);

	Bool convertSurfaceCaps(LPDDSCAPS lpDDSCaps, const LPDDSCAPS2 lpDDSCaps2);
	Bool convertSurfaceCaps(LPDDSCAPS2 lpDDSCaps2, const LPDDSCAPS lpDDSCaps);

	Bool fillPixelFormat(DWORD dwBPP, LPDDPIXELFORMAT lpDDPixelFormat);
	Bool fillPixelFormat(LPPIXELFORMATDESCRIPTOR lpPixelFormatDescriptor, LPDDPIXELFORMAT lpDDPixelFormat);
	Bool fillPixelFormat(HDC hDC, INT iPixelFormat, LPDDPIXELFORMAT lpDDPixelFormat);

	LPVOID getSurfaceRegionPointer(const LPRECT lpRect, const LPDDSURFACEDESC2 lpDDSurfaceDesc2);
	DWORD getSurfaceRegionSize(const LPRECT lpRect, const LPDDSURFACEDESC2 lpDDSurfaceDesc2);

	DWORD getSurfacePixelsSize(const LPDDSURFACEDESC2 lpDDSurfaceDesc2);

	Void unpackPixel(Int32u pixel, Int8u& redValue, Int8u& greenValue, Int8u& blueValue, Int32u redMask, Int32u greenMask, Int32u blueMask);
	Void unpackPixel(Int32u pixel, Int8u& redValue, Int8u& greenValue, Int8u& blueValue, const LPDDPIXELFORMAT lpDDPixelFormat);

	VOID clampRect(const LPRECT outer, LPRECT inner);

	//////////////////////////////////////////////////////////////////////////

	static const Int32u ScanlineAlignment = sizeof(DWORD);

	#define RGBChannelToFloatSlow(Value) (Int32f(Value) / 255)
	#define RGBChannelToFloatFast(Value) (Int32f((Value) * (1.0 / 255)))
	#define RGBChannelToFloat(Value) RGBChannelToFloatFast(Value)

	#define RGBRedToFloat(RGB) RGBChannelToFloat(GetRValue(RGB))
	#define RGBGreenToFloat(RGB) RGBChannelToFloat(GetGValue(RGB))
	#define RGBBlueToFloat(RGB) RGBChannelToFloat(GetBValue(RGB))

	#define ExtractChannelBits(Value, Shift, Count) (((Value) >> (Shift)) & (0xFFFFFFFF >> (32 - (Count))))
	#define MakeChannelMask(Shift, Count) ((0xFFFFFFFF << (32 - (Count))) >> ((32 - (Count)) - (Shift)))
	#define CalculatePitch(Width, Bpp) RoundSize(((Width) * ((Bpp) / 8)), DirectDraw::ScanlineAlignment)

	#define MakeRGB555(R, G, B) (((B) & 31) + (((G) & 31) << 5) + (((R) & 31) << 10))
	#define MakeRGB565(R, G, B) (((B) & 31) + (((G) & 63) << 5) + (((R) & 31) << 11))
	#define MakeRGB888(R, G, B) ((B) + ((G) << 8) + ((R) << 16) )
	#define MakeRGB8888(A, R, G, B) ((B) + ((G) << 8) + ((R) << 16) + ((A) << 24))

	//////////////////////////////////////////////////////////////////////////
	
	#define DDrawIntefaceInheritance(Interface) public I##Interface, public CDDrawBaseClass
	#define DDrawIntefaceInheritance2(Interface) DDrawIntefaceInheritance(Interface), public CDxEmuInterfaceWrapper<C##Interface>

	#define DDrawWinCheckError(...) //DxEmuWinCheckError(DirectDraw)
	#define DDrawFunctionFormat(...) DxEmuFunctionFormat(DirectDraw, __VA_ARGS__)
	#define DDrawMethodProlog(...) \
		do { if (DxEmu::isDebugEnabled()) DxEmu::debugLog("DirectDraw", ">>> %s", __FUNCTION__); } while (0)
	#define DDrawMethodEpilog(Result) \
		do { if (DxEmu::isDebugEnabled()) DxEmu::debugLog("DirectDraw", "<<< %s hr=0x%.8X", __FUNCTION__, static_cast<unsigned>(Result)); return (Result); } while (0)

#if DDRAW_PROXY
	#define DDrawFunctionProlog(...) DxEmuFunctionProlog(DirectDraw, __VA_ARGS__); \
		if (g_hDirectDraw == NULL) InitializeDirectDrawLibrary()
#else
	#define DDrawFunctionProlog(...) DxEmuFunctionProlog(DirectDraw, __VA_ARGS__)
#endif // DDRAW_PROXY

	#define DDrawFunctionEpilog(...) DxEmuFunctionEpilog(DirectDraw, __VA_ARGS__)
	#define DDrawFunctionEpilogNoResult(...) DxEmuFunctionEpilogNoResult(DirectDraw)
	#define DDrawCallMethod(...) DxEmuCallMethod(DirectDraw, __VA_ARGS__)
	#define DDrawCallRedirect(...) DxEmuCallRedirect(DirectDraw, __VA_ARGS__)
	#define DDrawInterfaceConstructorProlog(...) DxEmuInterfaceConstructorProlog(DirectDraw, __VA_ARGS__)
	#define DDrawTypeIDestructorProlog(...) DxEmuTypeIDestructorProlog(DirectDraw, __VA_ARGS__)

	//////////////////////////////////////////////////////////////////////////

	#define VarToTemp(Var) _##Var##Temp
	#define VarToOrg(Var) _##Var##Org

	#define DDrawPrepareSurfaceDesc2(SurfaceDesc) \
		LPDDSURFACEDESC2 VarToOrg(SurfaceDesc) = SurfaceDesc; \
		DDSURFACEDESC2 VarToTemp(SurfaceDesc); \
		if ((SurfaceDesc != NULL) && (m_parentObject != NULL) && (!m_parentObject->hasSurfaceDesc2())) \
		{ \
			VarToTemp(SurfaceDesc).dwSize = sizeof(VarToTemp(SurfaceDesc)); \
			DirectDraw::convertSurfaceDesc(&VarToTemp(SurfaceDesc), reinterpret_cast<LPDDSURFACEDESC>(SurfaceDesc)); \
			SurfaceDesc = &VarToTemp(SurfaceDesc); \
		}

	#define DDrawFinishSurfaceDesc2(SurfaceDesc) \
		if ((VarToOrg(SurfaceDesc) != NULL) && (VarToOrg(SurfaceDesc) != SurfaceDesc)) \
			DirectDraw::convertSurfaceDesc(reinterpret_cast<LPDDSURFACEDESC>(VarToOrg(SurfaceDesc)), SurfaceDesc);

	//////////////////////////////////////////////////////////////////////////

	#define DDrawPrepareSurfaceCaps2(SurfaceCaps) \
		LPDDSCAPS2 VarToOrg(SurfaceCaps) = SurfaceCaps; \
		DDSCAPS2 VarToTemp(SurfaceCaps); \
		if ((SurfaceCaps != NULL) && (m_parentObject != NULL) && (!m_parentObject->hasSurfaceCaps2())) \
		{ \
			DirectDraw::convertSurfaceCaps(&VarToTemp(SurfaceCaps), reinterpret_cast<LPDDSCAPS>(SurfaceCaps)); \
			SurfaceCaps = &VarToTemp(SurfaceCaps); \
		}

	#define DDrawFinishSurfaceCaps2(SurfaceCaps) \
		if ((VarToOrg(SurfaceCaps) != NULL) && (VarToOrg(SurfaceCaps) != SurfaceCaps)) \
			DirectDraw::convertSurfaceCaps(reinterpret_cast<LPDDSCAPS>(VarToOrg(SurfaceCaps)), SurfaceCaps);

	//////////////////////////////////////////////////////////////////////////

	#define DDrawPrepareEnumDisplayModes(Callback, Context) \
		CDirectDraw7::EnumDisplayModesContext VarToTemp(Context); \
		VarToTemp(Context).sender = this; \
		VarToTemp(Context).lpEnumDisplayModesCallback = Callback; \
		VarToTemp(Context).lpContext = Context; \
		Callback = CDirectDraw7::enumDisplayModesCallback; \
		Context = &VarToTemp(Context);

	#define DDrawFinishEnumDisplayModes(Callback, Context)

	//////////////////////////////////////////////////////////////////////////

	#define DDrawPrepareEnumSurfaces(Callback, Context) \
		CDirectDraw7::EnumSurfacesContext VarToTemp(Context); \
		VarToTemp(Context).sender = this; \
		VarToTemp(Context).lpEnumSurfacesCallback = Callback; \
		VarToTemp(Context).lpContext = Context; \
		Callback = CDirectDraw7::enumSurfacesCallback; \
		Context = &VarToTemp(Context);

	#define DDrawFinishEnumSurfaces(Callback, Context)

	//////////////////////////////////////////////////////////////////////////

	// TODO: CreatePointerMoniker 
	// http://msdn.microsoft.com/en-us/library/windows/desktop/ms693427%28v=vs.85%29.aspx

	#define DDrawDeclarePointerTables(Type) \
		static Void initPointerTables(); \
		static Void insertPointer(Type lpClassPointer, Type lpInterfacePointer); \
		static Type classToInterfacePointer(Type lpClassPointer); \
		static Type interfaceToClassPointer(Type lpInterfacePointer); \
		static Void removeClassPointer(Type lpClassPointer);

	#define DDrawImplementPointerTables(Type, Class, MaxPointers) \
		static Type g_classPointers[MaxPointers]; \
		static Type FAR g_interfacePointers[MaxPointers]; \
		\
		Void Class::initPointerTables() \
		{ \
			Utils::eraseMemory(g_classPointers, sizeof(g_classPointers)); \
			Utils::eraseMemory(g_interfacePointers, sizeof(g_interfacePointers)); \
		} \
		\
		Void Class::insertPointer(Type lpClassPointer, Type lpInterfacePointer) \
		{ \
			for (Int32s i = 0; i < MaxPointers; i++) \
			{ \
				if (g_classPointers[i] == NULL) \
				{ \
					DDrawDebugLog("Inserting new "#Class" (Interface: 0x%p, Class: 0x%p)", lpInterfacePointer, lpClassPointer); \
					g_classPointers[i] = lpClassPointer; \
					g_interfacePointers[i] = lpInterfacePointer; \
					break; \
				} \
			} \
		} \
		\
		Type Class::classToInterfacePointer(Type lpClassPointer) \
		{ \
			if (lpClassPointer == NULL) \
				return NULL; \
			for (Int32s i = 0; i < MaxPointers; i++) \
			{ \
				if (lpClassPointer == g_classPointers[i]) \
				{ \
					Type lpInterfacePointer = g_interfacePointers[i]; \
					DDrawDebugLog("Replacing "#Class" Class(0x%p) with Interface(0x%p) pointer...", lpClassPointer, lpInterfacePointer); \
					return lpInterfacePointer; \
				} \
			} \
			\
			DDrawErrorLog("Cannot find "#Class" interface pointer!"); \
			return lpClassPointer; \
		} \
		\
		Type Class::interfaceToClassPointer(Type lpInterfacePointer) \
		{ \
			if (lpInterfacePointer == NULL) \
				return NULL; \
			for (Int32s i = 0; i < MaxPointers; i++) \
			{ \
				if (lpInterfacePointer == g_interfacePointers[i]) \
				{ \
					Type lpClassPointer = g_classPointers[i]; \
					DDrawDebugLog("Replacing "#Class" Interface(0x%p) with Class(0x%p) pointer...", lpInterfacePointer, lpClassPointer); \
					return lpClassPointer; \
				} \
			} \
			\
			DDrawErrorLog("Cannot find "#Class" class pointer!"); \
			return lpInterfacePointer; \
		} \
		\
		Void Class::removeClassPointer(Type lpClassPointer) \
		{ \
			for (Int32s i = 0; i < MaxPointers; i++) \
			{ \
				if (lpClassPointer == g_classPointers[i])  \
				{ \
					DDrawDebugLog("Removing "#Class" Interface(0x%p) & Class(0x%p) from system!", g_interfacePointers[i], g_classPointers[i]); \
					g_classPointers[i] = NULL; \
					g_interfacePointers[i] = NULL; \
					break; \
				} \
			} \
		}
}

template<typename Type>
Void DirectDraw::logObject(const Char* variableName, const Type variableData)
{
	Char buffer[4096];

	Int32s length = sprintf_s(buffer, sizeof(buffer), "\t%s[", variableName);
	length += objectToString(variableData, (buffer + length), (sizeof(buffer) - length));

	buffer[length + 0] = ']';
	buffer[length + 1] = '\0';

	DxEmu::debugLogText("DirectDraw", buffer);
}
