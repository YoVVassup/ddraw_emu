#include <ddraw/ddraw_common.hpp>
#include <ddraw/iddraw_base.hpp>

#include <ddraw/iddraw1.hpp>
#include <ddraw/iddraw2.hpp>
#include <ddraw/iddraw4.hpp>
#include <ddraw/iddraw7.hpp>

#include <ddraw/iddraw_surface1.hpp>
#include <ddraw/iddraw_surface2.hpp>
#include <ddraw/iddraw_surface4.hpp>
#include <ddraw/iddraw_surface7.hpp>

#include <ddraw/iddraw_palette.hpp>
#include <ddraw/iddraw_clipper.hpp>

using namespace DirectDraw::Detail;

//////////////////////////////////////////////////////////////////////////

Int32s DirectDraw::Detail::pixelFormatFlagsToString(DWORD dwFlags, Char* buffer, Int32s size)
{
	DxEmuProcessFlagBegin();

	#define DDPF_D3DFORMAT 0x00200000l

	DxEmuProcessFlag(DDPF_ALPHA);
	DxEmuProcessFlag(DDPF_ALPHAPIXELS);
	DxEmuProcessFlag(DDPF_ALPHAPREMULT);
	DxEmuProcessFlag(DDPF_BUMPLUMINANCE);
	DxEmuProcessFlag(DDPF_BUMPDUDV);
	DxEmuProcessFlag(DDPF_COMPRESSED);
	DxEmuProcessFlag(DDPF_D3DFORMAT);
	DxEmuProcessFlag(DDPF_FOURCC);
	DxEmuProcessFlag(DDPF_LUMINANCE);
	DxEmuProcessFlag(DDPF_PALETTEINDEXED1);
	DxEmuProcessFlag(DDPF_PALETTEINDEXED2);
	DxEmuProcessFlag(DDPF_PALETTEINDEXED4);
	DxEmuProcessFlag(DDPF_PALETTEINDEXED8);
	DxEmuProcessFlag(DDPF_PALETTEINDEXEDTO8);
	DxEmuProcessFlag(DDPF_RGB);
	DxEmuProcessFlag(DDPF_RGBTOYUV);
	DxEmuProcessFlag(DDPF_STENCILBUFFER);
	DxEmuProcessFlag(DDPF_YUV);
	DxEmuProcessFlag(DDPF_ZBUFFER);
	DxEmuProcessFlag(DDPF_ZPIXELS);

	#undef DDPF_D3DFORMAT

	DxEmuProcessFlagEnd();
}

Int32s DirectDraw::Detail::coopLevelFlagsToString(DWORD dwFlags, Char* buffer, Int32s size)
{
	DxEmuProcessFlagBegin();

	DxEmuProcessFlag(DDSCL_ALLOWMODEX);
	DxEmuProcessFlag(DDSCL_ALLOWREBOOT);
	DxEmuProcessFlag(DDSCL_CREATEDEVICEWINDOW);
	DxEmuProcessFlag(DDSCL_EXCLUSIVE);
	DxEmuProcessFlag(DDSCL_FPUPRESERVE);
	DxEmuProcessFlag(DDSCL_FPUSETUP);
	DxEmuProcessFlag(DDSCL_FULLSCREEN);
	DxEmuProcessFlag(DDSCL_MULTITHREADED);
	DxEmuProcessFlag(DDSCL_NORMAL);
	DxEmuProcessFlag(DDSCL_NOWINDOWCHANGES);
	DxEmuProcessFlag(DDSCL_SETDEVICEWINDOW);
	DxEmuProcessFlag(DDSCL_SETFOCUSWINDOW);

	DxEmuProcessFlagEnd();
}

Int32s DirectDraw::Detail::ddsCaps1ToString(DWORD dwCaps, Char* buffer, Int32s size)
{
	DWORD dwFlags = dwCaps;

	DxEmuProcessFlagBegin();

	DxEmuProcessFlag(DDSCAPS_3DDEVICE);
	DxEmuProcessFlag(DDSCAPS_ALLOCONLOAD);
	DxEmuProcessFlag(DDSCAPS_ALPHA);
	DxEmuProcessFlag(DDSCAPS_BACKBUFFER);
	DxEmuProcessFlag(DDSCAPS_COMPLEX);
	DxEmuProcessFlag(DDSCAPS_FLIP);
	DxEmuProcessFlag(DDSCAPS_FRONTBUFFER);
	DxEmuProcessFlag(DDSCAPS_HWCODEC);
	DxEmuProcessFlag(DDSCAPS_LIVEVIDEO);
	DxEmuProcessFlag(DDSCAPS_LOCALVIDMEM);
	DxEmuProcessFlag(DDSCAPS_MIPMAP);
	DxEmuProcessFlag(DDSCAPS_MODEX);
	DxEmuProcessFlag(DDSCAPS_NONLOCALVIDMEM);
	DxEmuProcessFlag(DDSCAPS_OFFSCREENPLAIN);
	DxEmuProcessFlag(DDSCAPS_OPTIMIZED);
	DxEmuProcessFlag(DDSCAPS_OVERLAY);
	DxEmuProcessFlag(DDSCAPS_OWNDC);
	DxEmuProcessFlag(DDSCAPS_PALETTE);
	DxEmuProcessFlag(DDSCAPS_PRIMARYSURFACE);
	DxEmuProcessFlag(DDSCAPS_STANDARDVGAMODE);
	DxEmuProcessFlag(DDSCAPS_SYSTEMMEMORY);
	DxEmuProcessFlag(DDSCAPS_TEXTURE);
	DxEmuProcessFlag(DDSCAPS_VIDEOMEMORY);
	DxEmuProcessFlag(DDSCAPS_VIDEOPORT);
	DxEmuProcessFlag(DDSCAPS_VISIBLE);
	DxEmuProcessFlag(DDSCAPS_WRITEONLY);
	DxEmuProcessFlag(DDSCAPS_ZBUFFER);

	DxEmuProcessFlagEnd();
}

Int32s DirectDraw::Detail::ddsCaps2ToString(DWORD dwCaps2, Char* buffer, Int32s size)
{
	DWORD dwFlags = dwCaps2;

	DxEmuProcessFlagBegin();

	DxEmuProcessFlag(DDSCAPS2_CUBEMAP);
	DxEmuProcessFlag(DDSCAPS2_CUBEMAP_POSITIVEX);
	DxEmuProcessFlag(DDSCAPS2_CUBEMAP_NEGATIVEX);
	DxEmuProcessFlag(DDSCAPS2_CUBEMAP_POSITIVEY);
	DxEmuProcessFlag(DDSCAPS2_CUBEMAP_NEGATIVEY);
	DxEmuProcessFlag(DDSCAPS2_CUBEMAP_POSITIVEZ);
	DxEmuProcessFlag(DDSCAPS2_CUBEMAP_NEGATIVEZ);
	DxEmuProcessFlag(DDSCAPS2_CUBEMAP_ALLFACES);
	DxEmuProcessFlag(DDSCAPS2_D3DTEXTUREMANAGE);
	DxEmuProcessFlag(DDSCAPS2_DONOTPERSIST);
	DxEmuProcessFlag(DDSCAPS2_HARDWAREDEINTERLACE);
	DxEmuProcessFlag(DDSCAPS2_HINTANTIALIASING);
	DxEmuProcessFlag(DDSCAPS2_HINTDYNAMIC);
	DxEmuProcessFlag(DDSCAPS2_HINTSTATIC);
	DxEmuProcessFlag(DDSCAPS2_MIPMAPSUBLEVEL);
	DxEmuProcessFlag(DDSCAPS2_OPAQUE);
	DxEmuProcessFlag(DDSCAPS2_STEREOSURFACELEFT);
	DxEmuProcessFlag(DDSCAPS2_TEXTUREMANAGE);

	DxEmuProcessFlagEnd();
}

Int32s DirectDraw::Detail::colorKeyFlagsToString(DWORD dwFlags, Char* buffer, Int32s size)
{
	DxEmuProcessFlagBegin();

	DxEmuProcessFlag(DDCKEY_COLORSPACE);
	DxEmuProcessFlag(DDCKEY_DESTBLT);
	DxEmuProcessFlag(DDCKEY_DESTOVERLAY);
	DxEmuProcessFlag(DDCKEY_SRCBLT);
	DxEmuProcessFlag(DDCKEY_SRCOVERLAY);

	DxEmuProcessFlagEnd();
}

Int32s DirectDraw::Detail::surfaceDescFlagsToString(DWORD dwFlags, Char* buffer, Int32s size)
{
	DxEmuProcessFlagBegin();

	DxEmuProcessFlag(DDSD_ALL);
	DxEmuProcessFlag(DDSD_ALPHABITDEPTH);
	DxEmuProcessFlag(DDSD_BACKBUFFERCOUNT);
	DxEmuProcessFlag(DDSD_CAPS);
	DxEmuProcessFlag(DDSD_CKDESTBLT);
	DxEmuProcessFlag(DDSD_CKDESTOVERLAY);
	DxEmuProcessFlag(DDSD_CKSRCBLT);
	DxEmuProcessFlag(DDSD_CKSRCOVERLAY);
	DxEmuProcessFlag(DDSD_HEIGHT);
	DxEmuProcessFlag(DDSD_LINEARSIZE);
	DxEmuProcessFlag(DDSD_LPSURFACE);
	DxEmuProcessFlag(DDSD_MIPMAPCOUNT);
	DxEmuProcessFlag(DDSD_PITCH);
	DxEmuProcessFlag(DDSD_PIXELFORMAT);
	DxEmuProcessFlag(DDSD_REFRESHRATE);
	DxEmuProcessFlag(DDSD_TEXTURESTAGE);
	DxEmuProcessFlag(DDSD_WIDTH);
	DxEmuProcessFlag(DDSD_ZBUFFERBITDEPTH);

	DxEmuProcessFlagEnd();
}

Int32s DirectDraw::Detail::surfaceFlipFlagsToString(DWORD dwFlags, Char* buffer, Int32s size)
{
	DxEmuProcessFlagBegin();

	DxEmuProcessFlag(DDFLIP_DONOTWAIT);
	DxEmuProcessFlag(DDFLIP_EVEN);
	DxEmuProcessFlag(DDFLIP_STEREO);
	DxEmuProcessFlag(DDFLIP_INTERVAL2);
	DxEmuProcessFlag(DDFLIP_INTERVAL3);
	DxEmuProcessFlag(DDFLIP_INTERVAL4);
	DxEmuProcessFlag(DDFLIP_NOVSYNC);
	DxEmuProcessFlag(DDFLIP_ODD);
	DxEmuProcessFlag(DDFLIP_WAIT);

	DxEmuProcessFlagEnd();
}

Int32s DirectDraw::Detail::surfaceLockFlagsToString(DWORD dwFlags, Char* buffer, Int32s size)
{
	DxEmuProcessFlagBegin();

	DxEmuProcessFlag(DDLOCK_DONOTWAIT);
	DxEmuProcessFlag(DDLOCK_NOOVERWRITE);
	DxEmuProcessFlag(DDLOCK_NOSYSLOCK);
	DxEmuProcessFlag(DDLOCK_DISCARDCONTENTS);
	DxEmuProcessFlag(DDLOCK_OKTOSWAP);
	DxEmuProcessFlag(DDLOCK_READONLY);
	DxEmuProcessFlag(DDLOCK_SURFACEMEMORYPTR);
	DxEmuProcessFlag(DDLOCK_WAIT);
	DxEmuProcessFlag(DDLOCK_WRITEONLY);

	DxEmuProcessFlagEnd();
}

Int32s DirectDraw::Detail::surfaceBlitFlagsToString(DWORD dwFlags, Char* buffer, Int32s size)
{
	DxEmuProcessFlagBegin();

	// Validation flags
	DxEmuProcessFlag(DDBLT_COLORFILL);
	DxEmuProcessFlag(DDBLT_DDFX);
	DxEmuProcessFlag(DDBLT_DDROPS);
	DxEmuProcessFlag(DDBLT_DEPTHFILL);
	DxEmuProcessFlag(DDBLT_KEYDESTOVERRIDE);
	DxEmuProcessFlag(DDBLT_KEYSRCOVERRIDE);
	DxEmuProcessFlag(DDBLT_ROP);
	DxEmuProcessFlag(DDBLT_ROTATIONANGLE);

	// Color key flags
	DxEmuProcessFlag(DDBLT_KEYDEST);
	DxEmuProcessFlag(DDBLT_KEYSRC);

	// Behavior flags
	DxEmuProcessFlag(DDBLT_ASYNC);
	DxEmuProcessFlag(DDBLT_DONOTWAIT);
	DxEmuProcessFlag(DDBLT_WAIT);

	DxEmuProcessFlagEnd();
}

Int32s DirectDraw::Detail::surfaceBlitBatchFlagsToString(DWORD dwFlags, Char* buffer, Int32s size)
{
	DxEmuProcessFlagBegin();

	DxEmuProcessFlag(DDBLT_ALPHADEST);
	DxEmuProcessFlag(DDBLT_ALPHADESTCONSTOVERRIDE);
	DxEmuProcessFlag(DDBLT_ALPHADESTNEG);
	DxEmuProcessFlag(DDBLT_ALPHADESTSURFACEOVERRIDE);
	DxEmuProcessFlag(DDBLT_ALPHAEDGEBLEND);
	DxEmuProcessFlag(DDBLT_ALPHASRC);
	DxEmuProcessFlag(DDBLT_ALPHASRCCONSTOVERRIDE);
	DxEmuProcessFlag(DDBLT_ALPHASRCNEG);
	DxEmuProcessFlag(DDBLT_ALPHASRCSURFACEOVERRIDE);
	DxEmuProcessFlag(DDBLT_ASYNC);
	DxEmuProcessFlag(DDBLT_COLORFILL);
	DxEmuProcessFlag(DDBLT_DDFX);
	DxEmuProcessFlag(DDBLT_DDROPS);
	DxEmuProcessFlag(DDBLT_KEYDEST);
	DxEmuProcessFlag(DDBLT_KEYDESTOVERRIDE);
	DxEmuProcessFlag(DDBLT_KEYSRC);
	DxEmuProcessFlag(DDBLT_KEYSRCOVERRIDE);
	DxEmuProcessFlag(DDBLT_ROP);
	DxEmuProcessFlag(DDBLT_ROTATIONANGLE);
	DxEmuProcessFlag(DDBLT_ZBUFFER);
	DxEmuProcessFlag(DDBLT_ZBUFFERDESTCONSTOVERRIDE);
	DxEmuProcessFlag(DDBLT_ZBUFFERDESTOVERRIDE);
	DxEmuProcessFlag(DDBLT_ZBUFFERSRCCONSTOVERRIDE);
	DxEmuProcessFlag(DDBLT_ZBUFFERSRCOVERRIDE);

	DxEmuProcessFlagEnd();
}

Int32s DirectDraw::Detail::surfaceBlitFastFlagsToString(DWORD dwFlags, Char* buffer, Int32s size)
{
	DxEmuProcessFlagBegin();

	DxEmuProcessFlag(DDBLTFAST_DESTCOLORKEY);
	DxEmuProcessFlag(DDBLTFAST_NOCOLORKEY);
	DxEmuProcessFlag(DDBLTFAST_SRCCOLORKEY);
	DxEmuProcessFlag(DDBLTFAST_WAIT);

	DxEmuProcessFlagEnd();
}

Int32s DirectDraw::Detail::surfaceBlitFxFlagsToString(DWORD dwFlags, Char* buffer, Int32s size)
{
	DxEmuProcessFlagBegin();

	DxEmuProcessFlag(DDBLTFX_ARITHSTRETCHY);
	DxEmuProcessFlag(DDBLTFX_MIRRORLEFTRIGHT);
	DxEmuProcessFlag(DDBLTFX_MIRRORUPDOWN);
	DxEmuProcessFlag(DDBLTFX_NOTEARING);
	DxEmuProcessFlag(DDBLTFX_ROTATE180);
	DxEmuProcessFlag(DDBLTFX_ROTATE270);
	DxEmuProcessFlag(DDBLTFX_ROTATE90);
	DxEmuProcessFlag(DDBLTFX_ZBUFFERBASEDEST);
	DxEmuProcessFlag(DDBLTFX_ZBUFFERRANGE);

	DxEmuProcessFlagEnd();
}

Int32s DirectDraw::Detail::paletteCapsFlagsToString(DWORD dwFlags, Char* buffer, Int32s size)
{
	DxEmuProcessFlagBegin();

	DxEmuProcessFlag(DDPCAPS_1BIT);
	DxEmuProcessFlag(DDPCAPS_2BIT);
	DxEmuProcessFlag(DDPCAPS_4BIT);
	DxEmuProcessFlag(DDPCAPS_8BIT);
	DxEmuProcessFlag(DDPCAPS_8BITENTRIES);
	DxEmuProcessFlag(DDPCAPS_ALPHA);
	DxEmuProcessFlag(DDPCAPS_ALLOW256);
	DxEmuProcessFlag(DDPCAPS_INITIALIZE);
	DxEmuProcessFlag(DDPCAPS_PRIMARYSURFACE);
	DxEmuProcessFlag(DDPCAPS_PRIMARYSURFACELEFT);
	DxEmuProcessFlag(DDPCAPS_VSYNC);

	DxEmuProcessFlagEnd();
}

Int32s DirectDraw::Detail::enumDisplayModesFlagsToString(DWORD dwFlags, Char* buffer, Int32s size)
{
	DxEmuProcessFlagBegin();

	DxEmuProcessFlag(DDEDM_REFRESHRATES);
	DxEmuProcessFlag(DDEDM_STANDARDVGAMODES);

	DxEmuProcessFlagEnd();
}

Int32s DirectDraw::flagsToString(FlagsType flagsType, DWORD dwFlags, Char* buffer, Int32s size)
{
	typedef Int32s (*FlagsToStringFunction) (DWORD dwFlags, Char* buffer, Int32s size);

	FlagsToStringFunction function = NULL;

	switch (flagsType)
	{
		case FlagsPixelFormat:
			function = pixelFormatFlagsToString;
			break;
		case FlagsCoopLevel:
			function = coopLevelFlagsToString;
			break;
		case FlagsColorKey:
			function = colorKeyFlagsToString;
			break;
		case FlagsSurfaceDesc:
			function = surfaceDescFlagsToString;
			break;
		case FlagsSurfaceLock:
			function = surfaceLockFlagsToString;
			break;
		case FlagsSurfaceFlip:
			function = surfaceFlipFlagsToString;
			break;
		case FlagsSurfaceBlit:
			function = surfaceBlitFlagsToString;
			break;
		case FlagsSurfaceBlitBatch:
			function = surfaceBlitBatchFlagsToString;
			break;
		case FlagsSurfaceBlitFast:
			function = surfaceBlitFastFlagsToString;
			break;
		case FlagsSurfaceBlitFx:
			function = surfaceBlitFxFlagsToString;
			break;
		case FlagsPaletteCaps:
			function = paletteCapsFlagsToString;
			break;
		case FlagsEnumDisplayModes:
			function = enumDisplayModesFlagsToString;
			break;
	}

	buffer[0] = '\0'; // in case function fails
	Int32s result = function(dwFlags, buffer, size);

	buffer[size - 1] = '\0'; // in case buffer was filled completely
	return result;
}

Void DirectDraw::logFlags(const Char* variableName, FlagsType flagsType, DWORD dwFlags)
{
	Char buffer[1024];

	Int32s length = sprintf_s(buffer, sizeof(buffer), "\t%s[", variableName);
	length += flagsToString(flagsType, dwFlags, (buffer + length), (sizeof(buffer) - length));

	buffer[length + 0] = ']';
	buffer[length + 1] = '\0';

	DxEmu::debugLogText("DirectDraw", buffer);
}

Int32s DirectDraw::objectToString(const LPDDSCAPS lpDDSCaps, Char* buffer, Int32s size)
{
	if ((buffer == NULL) || (size == 0))
		return 0;

	if (lpDDSCaps == NULL)
		return sprintf_s(buffer, size, "NULL");

	Char bufferCaps1[1024];
	ddsCaps1ToString(lpDDSCaps->dwCaps, bufferCaps1, sizeof(bufferCaps1));

	return sprintf_s(buffer, size, "dwCaps = (%s)", bufferCaps1);
}

Int32s DirectDraw::objectToString(const LPDDSCAPS2 lpDDSCaps2, Char* buffer, Int32s size)
{
	if ((buffer == NULL) || (size == 0))
		return 0;

	if (lpDDSCaps2 == NULL)
		return sprintf_s(buffer, size, "NULL");

	Char bufferCaps1[1024];
	ddsCaps1ToString(lpDDSCaps2->dwCaps, bufferCaps1, sizeof(bufferCaps1));

	Char bufferCaps2[1024];
	ddsCaps2ToString(lpDDSCaps2->dwCaps2, bufferCaps2, sizeof(bufferCaps2));

	return sprintf_s(buffer, size, "dwCaps = (%s); dwCaps2 = (%s)", bufferCaps1, bufferCaps2);
}

Int32s DirectDraw::objectToString(const LPDDSURFACEDESC2 lpDDSurfaceDesc2, Char* buffer, Int32s size)
{
	if ((buffer == NULL) || (size == 0))
		return 0;

	if (lpDDSurfaceDesc2 == NULL)
		return sprintf_s(buffer, size, "NULL");

	Int32s length = sprintf_s(buffer, size, "dwSize = %d; dwFlags = (", lpDDSurfaceDesc2->dwSize);
	length += flagsToString(FlagsSurfaceDesc, lpDDSurfaceDesc2->dwFlags, (buffer + length), (size - length));
	buffer[length++] = ')';

	#define HasFlag(Flag) ((lpDDSurfaceDesc2->dwFlags & Flag) == Flag)
	
	#define PrintMember(Name, Type) \
		length += sprintf_s((buffer + length), (size - length), "; " #Name " = " Type, lpDDSurfaceDesc2->Name)

	#define PrintMemberCustom(Name) \
		length += sprintf_s((buffer + length), (size - length), "; "#Name" = ("); \
		length += objectToString(&lpDDSurfaceDesc2->Name, (buffer + length), (size - length)); \
		buffer[length++] = ')';

	if (HasFlag(DDSD_HEIGHT))
	{
		PrintMember(dwHeight, "%d");
	}

	if (HasFlag(DDSD_WIDTH))
	{
		PrintMember(dwWidth, "%d");
	}

	if (HasFlag(DDSD_PITCH))
	{
		PrintMember(lPitch, "%d");
	}

	if (HasFlag(DDSD_LINEARSIZE))
	{
		PrintMember(dwLinearSize, "%d");
	}

	if (HasFlag(DDSD_BACKBUFFERCOUNT))
	{
		PrintMember(dwBackBufferCount, "%d");
	}

	if (HasFlag(DDSD_MIPMAPCOUNT))
	{
		PrintMember(dwMipMapCount, "%d");
	}
	/*
	if (HasFlag(DDSD_ZBUFFERBITDEPTH))
	{
		PrintMember(dwZBufferBitDepth, "%d");
	}
	*/
	if (HasFlag(DDSD_REFRESHRATE))
	{
		PrintMember(dwRefreshRate, "%d");
	}

	if (HasFlag(DDSD_ALPHABITDEPTH))
	{
		PrintMember(dwAlphaBitDepth, "%d");
	}

	if (HasFlag(DDSD_LPSURFACE))
	{
		PrintMember(lpSurface, "0x%p");
	}

	if (HasFlag(DDSD_CKDESTOVERLAY))
	{
		PrintMemberCustom(ddckCKDestOverlay);
	}

	if (HasFlag(DDSD_CKDESTBLT))
	{
		PrintMemberCustom(ddckCKDestBlt);
	}

	if (HasFlag(DDSD_CKSRCOVERLAY))
	{
		PrintMemberCustom(ddckCKSrcOverlay);
	}

	if (HasFlag(DDSD_CKSRCBLT))
	{
		PrintMemberCustom(ddckCKSrcBlt);
	}

	if (HasFlag(DDSD_PIXELFORMAT))
	{
		PrintMemberCustom(ddpfPixelFormat);
	}

	if (HasFlag(DDSD_CAPS))
	{
		PrintMemberCustom(ddsCaps);
	}

	if (HasFlag(DDSD_TEXTURESTAGE))
	{
		PrintMember(dwTextureStage, "%d");
	}

	#undef HasFlag
	#undef PrintMember
	#undef PrintMemberCustom

	buffer[length] = '\0';
	return length;
}

Int32s DirectDraw::objectToString(const LPDDPIXELFORMAT lpDDPixelFormat, Char* buffer, Int32s size)
{
	if ((buffer == NULL) || (size == 0))
		return 0;

	if (lpDDPixelFormat == NULL)
		return sprintf_s(buffer, size, "NULL");

	CHAR szFourCC[] = "NONE";
	if (lpDDPixelFormat->dwFourCC != 0)
		*reinterpret_cast<LPDWORD>(szFourCC) = lpDDPixelFormat->dwFourCC;

	Char flagsBuffer[1024];
	flagsToString(FlagsPixelFormat, lpDDPixelFormat->dwFlags, flagsBuffer, sizeof(flagsBuffer));

	return sprintf_s(buffer, size, "dwSize = %d; dwFlags = (%s); dwFourCC = %s; dwRGBBitCount = %d; dwRBitMask = 0x%.8X; dwGBitMask = 0x%.8X; dwBBitMask = 0x%.8X; dwRGBAlphaBitMask = 0x%.8X",
		lpDDPixelFormat->dwSize, flagsBuffer, szFourCC, lpDDPixelFormat->dwRGBBitCount,
		lpDDPixelFormat->dwRBitMask, lpDDPixelFormat->dwGBitMask, lpDDPixelFormat->dwBBitMask, lpDDPixelFormat->dwRGBAlphaBitMask);
}

Int32s DirectDraw::objectToString(const LPRECT lpRect, Char* buffer, Int32s size)
{
	if ((buffer == NULL) || (size == 0))
		return 0;

	if (lpRect == NULL)
		return sprintf_s(buffer, size, "NULL");

	return sprintf_s(buffer, size, "X = %d; Y = %d; Width = %d; Height = %d",
		lpRect->left, lpRect->top, GetRectWidth(lpRect), GetRectHeight(lpRect));
}

Int32s DirectDraw::objectToString(const LPGUID lpGUID, Char* buffer, Int32s size)
{
	if ((buffer == NULL) || (size == 0))
		return 0;

	if (lpGUID == NULL)
		return sprintf_s(buffer, size, "NULL");

	return sprintf_s(buffer, size, "%.8X-%.4X-%.4X-%.2X%.2X-%.2X%.2X%.2X%.2X%.2X%.2X",
		lpGUID->Data1, lpGUID->Data2, lpGUID->Data3, lpGUID->Data4[0], lpGUID->Data4[1],
		lpGUID->Data4[2], lpGUID->Data4[3], lpGUID->Data4[4], lpGUID->Data4[5], lpGUID->Data4[6], lpGUID->Data4[7]);
}

Int32s DirectDraw::objectToString(REFCLSID rclsid, Char* buffer, Int32s size)
{
	//LPOLESTR lpString = NULL;
	//StringFromIID(rclsid, &lpString);
	return objectToString(const_cast<const LPGUID>(&rclsid), buffer, size);
}

Int32s DirectDraw::objectToString(const LPDIRECTDRAW lpDD, Char* buffer, Int32s size)
{
	return objectToString(reinterpret_cast<const LPDIRECTDRAW7>(lpDD), buffer, size);
}

Int32s DirectDraw::objectToString(const LPDIRECTDRAW7 lpDD, Char* buffer, Int32s size)
{
	if ((buffer == NULL) || (size == 0))
		return 0;

	if (lpDD == NULL)
		return sprintf_s(buffer, size, "NULL");

	const CDirectDraw7* directDraw = CDirectDraw7::interfaceCast(lpDD);
	
	const Char* instanceName;
	if (directDraw == NULL)
	{
		DDrawErrorLog("Pointer is not a IDirectDraw interface!");
		instanceName = "Unknown";
	} else instanceName = directDraw->getInstanceName();

	return sprintf_s(buffer, size, "Instance = %s", instanceName);
}

Int32s DirectDraw::objectToString(const LPDIRECTDRAWSURFACE7 lpDDSurface, Char* buffer, Int32s size)
{
	if ((buffer == NULL) || (size == 0))
		return 0;

	if (lpDDSurface == NULL)
		return sprintf_s(buffer, size, "NULL");

	const CDirectDrawSurface7* directDrawSurface = CDirectDrawSurface7::interfaceCast(lpDDSurface);

	const Char* instanceName;
	if (directDrawSurface == NULL)
	{
		DDrawErrorLog("Pointer is not a IDirectDrawSurface interface!");
		instanceName = "Unknown";
	} else instanceName = directDrawSurface->getInstanceName();

#if DDRAW_PROXY
	return sprintf_s(buffer, size, "Instance = %s", instanceName);
#else
	if (directDrawSurface == NULL)
		return sprintf_s(buffer, size, "Instance = %s", instanceName);

	return sprintf_s(buffer, size, "Surface(0x%p)[%s; %ux%u; %u bpp; primary=%d; backbuffer=%d]",
		lpDDSurface, instanceName, directDrawSurface->getWidth(), directDrawSurface->getHeight(),
		directDrawSurface->getBpp(), directDrawSurface->isPrimarySurface() ? 1 : 0,
		directDrawSurface->isBackbufferSurface() ? 1 : 0);
#endif
}

Int32s DirectDraw::objectToString(const LPDIRECTDRAWPALETTE lpDDPalette, Char* buffer, Int32s size)
{
	if ((buffer == NULL) || (size == 0))
		return 0;

	if (lpDDPalette == NULL)
		return sprintf_s(buffer, size, "NULL");

	return sprintf_s(buffer, size, "Instance = %s", reinterpret_cast<const CDirectDrawPalette*>(lpDDPalette)->getInstanceName());
}

Int32s DirectDraw::objectToString(const LPDIRECTDRAWCLIPPER lpDDClipper, Char* buffer, Int32s size)
{
	if ((buffer == NULL) || (size == 0))
		return 0;

	if (lpDDClipper == NULL)
		return sprintf_s(buffer, size, "NULL");

	return sprintf_s(buffer, size, "Instance = %s", reinterpret_cast<const CDirectDrawClipper*>(lpDDClipper)->getInstanceName());
}

Int32s DirectDraw::objectToString(const LPDDCOLORKEY lpDDColorKey, Char* buffer, Int32s size)
{
	if ((buffer == NULL) || (size == 0))
		return 0;

	if (lpDDColorKey == NULL)
		return sprintf_s(buffer, size, "NULL");

	return sprintf_s(buffer, size, "Low: RGB(%d %d %d); High: RGB(%d %d %d)",
		GetRValue(lpDDColorKey->dwColorSpaceLowValue), GetGValue(lpDDColorKey->dwColorSpaceLowValue), GetBValue(lpDDColorKey->dwColorSpaceLowValue),
		GetRValue(lpDDColorKey->dwColorSpaceHighValue), GetGValue(lpDDColorKey->dwColorSpaceHighValue), GetBValue(lpDDColorKey->dwColorSpaceHighValue)
	);
}

Int32s DirectDraw::objectToString(const LPDDBLTFX lpDDBltFx, Char* buffer, Int32s size)
{
	if ((buffer == NULL) || (size == 0))
		return 0;

	if (lpDDBltFx == NULL)
		return sprintf_s(buffer, size, "NULL");

	Char flagsBuffer[1024];
	flagsToString(FlagsSurfaceBlitFx, lpDDBltFx->dwDDFX, flagsBuffer, sizeof(flagsBuffer));

	Char destColorkey[64];
	objectToString(&lpDDBltFx->ddckDestColorkey, destColorkey, sizeof(destColorkey));

	Char srcColorkey[64];
	objectToString(&lpDDBltFx->ddckSrcColorkey, srcColorkey, sizeof(srcColorkey));

	return sprintf_s(buffer, size, "dwSize = %d; dwFlags = (%s); dwROP = 0x%.8X; dwDDROP = 0x%.8X; dwRotationAngle = %d; dwZBufferOpCode = %d; dwZBufferLow = %d; dwZBufferHigh = %d; dwZBufferBaseDest = %d; dwZDestConstBitDepth = %d; dwZDestConst = %d; dwZSrcConstBitDepth = %d; dwZSrcConst = %d; dwAlphaEdgeBlendBitDepth = %d; dwAlphaEdgeBlend = %d; dwAlphaDestConstBitDepth = %d; dwAlphaDestConst = %d; dwAlphaSrcConstBitDepth = %d; dwAlphaSrcConst = %d; dwFillColor = %d; ddckDestColorkey = (%s); ddckSrcColorkey = (%s)",
		lpDDBltFx->dwSize, flagsBuffer, lpDDBltFx->dwROP, lpDDBltFx->dwDDROP, lpDDBltFx->dwRotationAngle,
		lpDDBltFx->dwZBufferOpCode, lpDDBltFx->dwZBufferLow, lpDDBltFx->dwZBufferHigh, lpDDBltFx->dwZBufferBaseDest,
		lpDDBltFx->dwZDestConstBitDepth, lpDDBltFx->dwZDestConst, lpDDBltFx->dwZSrcConstBitDepth, lpDDBltFx->dwZSrcConst,
		lpDDBltFx->dwAlphaEdgeBlendBitDepth, lpDDBltFx->dwAlphaEdgeBlend, lpDDBltFx->dwAlphaDestConstBitDepth, lpDDBltFx->dwAlphaDestConst,
		lpDDBltFx->dwAlphaSrcConstBitDepth, lpDDBltFx->dwAlphaSrcConst, lpDDBltFx->dwFillColor,
		destColorkey, srcColorkey
	);
}

Int32s DirectDraw::objectToString(const LPDDBLTBATCH lpDDBltBatch, Char* buffer, Int32s size)
{
	if ((buffer == NULL) || (size == 0))
		return 0;

	if (lpDDBltBatch == NULL)
		return sprintf_s(buffer, size, "NULL");

	Char flagsBuffer[2048];
	flagsToString(FlagsSurfaceBlitBatch, lpDDBltBatch->dwFlags, flagsBuffer, sizeof(flagsBuffer));

	Char destRect[64];
	objectToString(lpDDBltBatch->lprDest, destRect, sizeof(destRect));

	Char srcRect[64];
	objectToString(lpDDBltBatch->lprSrc, srcRect, sizeof(srcRect));

	Char instanceName[64];
	objectToString(reinterpret_cast<LPDIRECTDRAWSURFACE7>(lpDDBltBatch->lpDDSSrc), instanceName, sizeof(instanceName));

	Char blitEffect[2048];
	objectToString(lpDDBltBatch->lpDDBltFx, blitEffect, sizeof(blitEffect));

	return sprintf_s(buffer, size, "lprDest = (%s); lpDDSSrc = (%s); lprSrc = (%s); dwFlags = (%s); lpDDBltFx = (%s)",
		destRect, instanceName, srcRect, flagsBuffer, blitEffect
	);
}

Int32s DirectDraw::objectToString(HWND hWnd, Char* buffer, Int32s size)
{
	if ((buffer == NULL) || (size == 0))
		return 0;

	if (hWnd == NULL)
		return sprintf_s(buffer, size, "NULL");

	WINDOWINFO wiWindow = {0};
	wiWindow.cbSize = sizeof(wiWindow);

	::GetWindowInfo(hWnd, &wiWindow);

	Char clientRect[128];
	objectToString(&wiWindow.rcClient, clientRect, sizeof(clientRect));

	CHAR szWindowClass[128];
	::GetClassName(hWnd, szWindowClass, sizeof(szWindowClass) / sizeof(CHAR));
	szWindowClass[GetArrayLength(szWindowClass) - 1] = '\0';

	WNDCLASSEXA wcWindow;
	wcWindow.cbSize = sizeof(wcWindow);

	::GetClassInfoEx(::GetModuleHandle(NULL), szWindowClass, &wcWindow);

	CHAR szWindowCaption[256];
	::GetWindowText(hWnd, szWindowCaption, sizeof(szWindowCaption) / sizeof(CHAR));
	szWindowCaption[GetArrayLength(szWindowCaption) - 1] = '\0';

	DWORD dwThreadId = ::GetWindowThreadProcessId(hWnd, NULL);

	return sprintf_s(buffer, size, "Caption = '%s'; Class = '%s'; Handle = 0x%p; ThreadId = 0x%.8X; WndProc = 0x%p; ClientRect = (%s); Style = 0x%.8X; StyleEx = 0x%.8X", 
		szWindowCaption, wcWindow.lpszClassName, hWnd, dwThreadId, wcWindow.lpfnWndProc, clientRect, wiWindow.dwStyle, wiWindow.dwExStyle);
}

Bool DirectDraw::convertSurfaceDesc(LPDDSURFACEDESC lpDDSurfaceDesc, const LPDDSURFACEDESC2 lpDDSurfaceDesc2)
{

	if ((lpDDSurfaceDesc == NULL) || (lpDDSurfaceDesc2 == NULL) || (reinterpret_cast<Void*>(lpDDSurfaceDesc2) == reinterpret_cast<Void*>(lpDDSurfaceDesc)))
	{
		DDrawErrorLog("Invalid input! Failed...");
		return False;
	}

	DxEmuSafeStructCopy(lpDDSurfaceDesc, lpDDSurfaceDesc2, dwSize);
	return True;
}

Bool DirectDraw::convertSurfaceDesc(LPDDSURFACEDESC2 lpDDSurfaceDesc2, const LPDDSURFACEDESC lpDDSurfaceDesc)
{

	if ((lpDDSurfaceDesc2 == NULL) || (lpDDSurfaceDesc == NULL) || (reinterpret_cast<Void*>(lpDDSurfaceDesc) == reinterpret_cast<Void*>(lpDDSurfaceDesc2)))
	{
		DDrawErrorLog("Invalid input! Failed...");
		return False;
	}

	DxEmuSafeStructCopy(lpDDSurfaceDesc2, lpDDSurfaceDesc, dwSize);

	if (lpDDSurfaceDesc2->dwSize >= sizeof(*lpDDSurfaceDesc2))
	{
		lpDDSurfaceDesc2->ddsCaps.dwCaps2 = 0;
		lpDDSurfaceDesc2->ddsCaps.dwCaps3 = 0;
		lpDDSurfaceDesc2->ddsCaps.dwCaps4 = 0;
		lpDDSurfaceDesc2->dwTextureStage = 0;
	}

	return True;
}

Bool DirectDraw::convertSurfaceCaps(LPDDSCAPS lpDDSCaps, const LPDDSCAPS2 lpDDSCaps2)
{
	DDrawDebugLog("Converting DDSCAPS2(0x%p) to DDSCAPS(0x%p)", lpDDSCaps2, lpDDSCaps);

	if ((lpDDSCaps == NULL) || (lpDDSCaps2 == NULL) || (reinterpret_cast<Void*>(lpDDSCaps) == reinterpret_cast<Void*>(lpDDSCaps2)))
	{
		DDrawErrorLog("Invalid input! Failed...");
		return False;
	}

	lpDDSCaps->dwCaps = lpDDSCaps2->dwCaps;
	return True;
}

Bool DirectDraw::convertSurfaceCaps(LPDDSCAPS2 lpDDSCaps2, const LPDDSCAPS lpDDSCaps)
{
	DDrawDebugLog("Converting DDSCAPS(0x%p) to DDSCAPS2(0x%p)", lpDDSCaps, lpDDSCaps2);

	if ((lpDDSCaps2 == NULL) || (lpDDSCaps == NULL) || (reinterpret_cast<Void*>(lpDDSCaps2) == reinterpret_cast<Void*>(lpDDSCaps)))
	{
		DDrawErrorLog("Invalid input! Failed...");
		return False;
	}

	lpDDSCaps2->dwCaps = lpDDSCaps->dwCaps;
	lpDDSCaps2->dwCaps2 = 0;
	lpDDSCaps2->dwCaps3 = 0;
	lpDDSCaps2->dwCaps4 = 0;
	return True;
}

Bool DirectDraw::fillPixelFormat(DWORD dwBPP, LPDDPIXELFORMAT lpDDPixelFormat)
{
	if ((dwBPP < 8) || (lpDDPixelFormat == NULL))
	{
		DDrawErrorLog("Invalid input! Failed...");
		return False;
	}

	DDPIXELFORMAT& ddpf = *lpDDPixelFormat;
	Utils::eraseMemory(&ddpf, sizeof(ddpf));

	ddpf.dwSize = sizeof(ddpf);

	if (dwBPP > 8)
	{
		BYTE cRedShift, cRedBits;
		BYTE cGreenShift, cGreenBits;
		BYTE cBlueShift, cBlueBits;
		BYTE cAlphaShift, cAlphaBits;

		switch (dwBPP)
		{
			case 16:
			{	// R5G6B5 (matches pixelToRgb/rgbToPixel conversion)
				cRedShift = 11;
				cRedBits = 5;

				cGreenShift = 5;
				cGreenBits = 6;

				cBlueShift = 0;
				cBlueBits = 5;

				cAlphaShift = 0;
				cAlphaBits = 0;
				break;
			}
			case 24:
			{	// R8G8B8
				cRedShift = 16;
				cRedBits = 8;

				cGreenShift = 8;
				cGreenBits = 8;

				cBlueShift = 0;
				cBlueBits = 8;

				cAlphaShift = 0;
				cAlphaBits = 0;
				break;
			}
			case 32:
			{	// A8R8G8B8
				cRedShift = 16;
				cRedBits = 8;

				cGreenShift = 8;
				cGreenBits = 8;

				cBlueShift = 0;
				cBlueBits = 8;

				cAlphaShift = 24;
				cAlphaBits = 8;
				break;
			}
			default:
			{
				DDrawErrorLog("Invalid color bit depth (%d)!", dwBPP);
				return False;
			}
		}

		ddpf.dwFlags |= DDPF_RGB;
		ddpf.dwRGBBitCount = dwBPP;
		ddpf.dwRBitMask = MakeChannelMask(cRedShift, cRedBits);
		ddpf.dwGBitMask = MakeChannelMask(cGreenShift, cGreenBits);
		ddpf.dwBBitMask = MakeChannelMask(cBlueShift, cBlueBits);	

		if (cAlphaBits != 0)
		{
			ddpf.dwFlags |= DDPF_ALPHAPIXELS;
			ddpf.dwRGBAlphaBitMask = MakeChannelMask(cAlphaShift, cAlphaBits);
		}
	}
	else
	{
		ddpf.dwFlags |= (DDPF_RGB | DDPF_PALETTEINDEXED8);
		ddpf.dwRGBBitCount = 8;
	}

	return True;
}

Bool DirectDraw::fillPixelFormat(LPPIXELFORMATDESCRIPTOR lpPixelFormatDescriptor, LPDDPIXELFORMAT lpDDPixelFormat)
{
	if ((lpPixelFormatDescriptor == NULL) || (lpDDPixelFormat == NULL))
	{
		DDrawErrorLog("Invalid input! Failed...");
		return False;
	}

	PIXELFORMATDESCRIPTOR& pfd = *lpPixelFormatDescriptor;
	DDPIXELFORMAT& ddpf = *lpDDPixelFormat;
	Utils::eraseMemory(&ddpf, sizeof(ddpf));

	ddpf.dwSize = sizeof(ddpf);

	if (pfd.iPixelType == PFD_TYPE_RGBA)
	{
		ddpf.dwFlags |= DDPF_RGB;
		ddpf.dwRGBBitCount = pfd.cColorBits;
		ddpf.dwRBitMask = MakeChannelMask(pfd.cRedShift, pfd.cRedBits);
		ddpf.dwGBitMask = MakeChannelMask(pfd.cGreenShift, pfd.cGreenBits);
		ddpf.dwBBitMask = MakeChannelMask(pfd.cBlueShift, pfd.cBlueBits);
		
		if (pfd.cAlphaBits != 0)
		{
			ddpf.dwFlags |= DDPF_ALPHAPIXELS;
			ddpf.dwRGBAlphaBitMask = MakeChannelMask(pfd.cAlphaShift, pfd.cAlphaBits);
		}
	}
	else if (pfd.iPixelType == PFD_TYPE_COLORINDEX)
	{
		ddpf.dwFlags |= (DDPF_RGB | DDPF_PALETTEINDEXED8);
		ddpf.dwRGBBitCount = 8;
	} else DDrawErrorLog("Unknown pixel type (%d)!", pfd.iPixelType);

	return True;
}

Bool DirectDraw::fillPixelFormat(HDC hDC, INT iPixelFormat, LPDDPIXELFORMAT lpDDPixelFormat)
{
	DDrawDebugLog("Filling pixel format...");

	if (iPixelFormat == 0)
		iPixelFormat = ::GetPixelFormat(hDC);

	if (iPixelFormat == 0)
	{
		DDrawDebugLog("Using main display's pixel format...");

		hDC = ::GetDC(::GetDesktopWindow());
		iPixelFormat = ::GetPixelFormat(hDC);
		::ReleaseDC(::GetDesktopWindow(), hDC);
	}

	DDrawDebugLog("PixelFormat: %d; hDC: 0x%p; Last error: %d", iPixelFormat, hDC, GetLastError());

	PIXELFORMATDESCRIPTOR pfd = {0};
	pfd.nSize = sizeof(pfd);

	::DescribePixelFormat(hDC, iPixelFormat, sizeof(pfd), &pfd); DDrawWinCheckError();

	return fillPixelFormat(&pfd, lpDDPixelFormat);
}

LPVOID DirectDraw::getSurfaceRegionPointer(const LPRECT lpRect, const LPDDSURFACEDESC2 lpDDSurfaceDesc2)
{
	if ((lpDDSurfaceDesc2 == NULL) || (lpDDSurfaceDesc2->lpSurface == NULL))
		return NULL;

	if (lpRect == NULL)
		return lpDDSurfaceDesc2->lpSurface;

	Int8u* pixelData = reinterpret_cast<Int8u*>(lpDDSurfaceDesc2->lpSurface);

	if (lpRect->top > 0)
		pixelData += (lpDDSurfaceDesc2->lPitch * lpRect->top);

	if (lpRect->left > 0)
		pixelData += ((lpDDSurfaceDesc2->ddpfPixelFormat.dwRGBBitCount / 8) * lpRect->left);

	return reinterpret_cast<LPVOID>(pixelData);
}

DWORD DirectDraw::getSurfaceRegionSize(const LPRECT lpRect, const LPDDSURFACEDESC2 lpDDSurfaceDesc2)
{
	if (lpRect == NULL)
		return getSurfacePixelsSize(lpDDSurfaceDesc2);

	Int32s x = lpRect->left;
	Int32s y = lpRect->top;
	Int32s width = GetRectWidth(lpRect);
	Int32s height = GetRectHeight(lpRect);

	if (x < 0)
	{
		width += x;
		x = 0;
	}

	if (y < 0)
	{
		height += y;
		y = 0;
	}

	if ((x + width) > Int32s(lpDDSurfaceDesc2->dwWidth))
		width = (lpDDSurfaceDesc2->dwWidth - x);

	if ((y + height) > Int32s(lpDDSurfaceDesc2->dwHeight))
		height = (lpDDSurfaceDesc2->dwHeight - y);

	Int32u pitch = CalculatePitch(width, lpDDSurfaceDesc2->ddpfPixelFormat.dwRGBBitCount);
	Int32u size = (pitch * height);

	return size;
}

DWORD DirectDraw::getSurfacePixelsSize(const LPDDSURFACEDESC2 lpDDSurfaceDesc2)
{
	return (lpDDSurfaceDesc2->dwHeight * lpDDSurfaceDesc2->lPitch);
}

Void DirectDraw::unpackPixel(Int32u pixel, Int8u& redValue, Int8u& greenValue, Int8u& blueValue, Int32u redMask, Int32u greenMask, Int32u blueMask)
{
	if (pixel == 0)
	{
		redValue = 0;
		greenValue = 0;
		blueValue = 0;
		return;
	}
	
	#define ProcessChannel(Name) \
		const Int32u Name##Shift = Utils::bitScan(Name##Mask); \
		const Int32u Name##Bits = ((pixel & Name##Mask) >> Name##Shift); \
		const Int32u Name##Range = (Name##Mask >> Name##Shift); \
		Name##Value = Int8u(Utils::clampValue(((Name##Bits * 255) / Name##Range), Int32u(0), Int32u(255)));

	ProcessChannel(red);
	ProcessChannel(green);
	ProcessChannel(blue);
	//ProcessChannel(alpha);

	#undef ProcessChannel
}

Void DirectDraw::unpackPixel(Int32u pixel, Int8u& redValue, Int8u& greenValue, Int8u& blueValue, const LPDDPIXELFORMAT lpDDPixelFormat)
{
	return unpackPixel(pixel, redValue, greenValue, blueValue, lpDDPixelFormat->dwRBitMask, lpDDPixelFormat->dwGBitMask, lpDDPixelFormat->dwBBitMask);
}

VOID DirectDraw::clampRect(const LPRECT outer, LPRECT inner)
{
	if (inner->left < outer->left)
		inner->left = outer->left;
	else if (inner->left > outer->right)
		inner->left = outer->right;

	if (inner->right > outer->right)
		inner->right = outer->right;
	else if (inner->right < outer->left)
		inner->right = outer->left;

	if (inner->top < outer->top)
		inner->top = outer->top;
	else if (inner->top > outer->bottom)
		inner->top = outer->bottom;

	if (inner->bottom > outer->bottom)
		inner->bottom = outer->bottom;
	else if (inner->bottom < outer->top)
		inner->bottom = outer->top;
}