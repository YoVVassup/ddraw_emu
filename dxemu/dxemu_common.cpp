#include <dxemu/dxemu_common.hpp>

#include <ctype.h>
#include <dbghelp.h>
#include <winver.h>

//////////////////////////////////////////////////////////////////////////
// Interface IDs (avoids dependency on DirectX SDK import libraries)

static const GUID s_iidDirectDraw = { 0x6C14DB80, 0xA733, 0x11CE, { 0xA5, 0x21, 0x00, 0x20, 0xAF, 0x0B, 0xE5, 0x60 } };
static const GUID s_iidDirectDraw2 = { 0xB3A6F3E0, 0x2B43, 0x11CF, { 0xA2, 0xDE, 0x00, 0xAA, 0x00, 0xB9, 0x33, 0x56 } };
static const GUID s_iidDirectDraw4 = { 0x9C59509A, 0x39BD, 0x11D1, { 0x8C, 0x4A, 0x00, 0xC0, 0x4F, 0xD9, 0x30, 0xC5 } };
static const GUID s_iidDirectDraw7 = { 0x15E65EC0, 0x3B9C, 0x11D2, { 0xB9, 0x2F, 0x00, 0x60, 0x97, 0x97, 0xEA, 0x5B } };
static const GUID s_iidDirectDrawSurface = { 0x6C14DB81, 0xA733, 0x11CE, { 0xA5, 0x21, 0x00, 0x20, 0xAF, 0x0B, 0xE5, 0x60 } };
static const GUID s_iidDirectDrawSurface2 = { 0x57805885, 0x6EEC, 0x11CF, { 0x94, 0x41, 0xA8, 0x23, 0x03, 0xC1, 0x0E, 0x27 } };
static const GUID s_iidDirectDrawSurface3 = { 0xDA044E00, 0x69B2, 0x11D0, { 0xA1, 0xD5, 0x00, 0xAA, 0x00, 0xB8, 0xDF, 0xBB } };
static const GUID s_iidDirectDrawSurface4 = { 0x0B2B8630, 0xAD35, 0x11D0, { 0x8E, 0xA6, 0x00, 0x60, 0x97, 0x97, 0xEA, 0x5B } };
static const GUID s_iidDirectDrawSurface7 = { 0x06675A80, 0x3B9B, 0x11D2, { 0xB9, 0x2F, 0x00, 0x60, 0x97, 0x97, 0xEA, 0x5B } };
static const GUID s_iidDirectDrawPalette = { 0x6C14DB84, 0xA733, 0x11CE, { 0xA5, 0x21, 0x00, 0x20, 0xAF, 0x0B, 0xE5, 0x60 } };
static const GUID s_iidDirectDrawClipper = { 0x6C14DB85, 0xA733, 0x11CE, { 0xA5, 0x21, 0x00, 0x20, 0xAF, 0x0B, 0xE5, 0x60 } };
static const GUID s_iidDirectDrawColorControl = { 0x4B9F0EE0, 0x0D7E, 0x11D0, { 0x9B, 0x06, 0x00, 0xA0, 0xC9, 0x03, 0xA3, 0xB8 } };
static const GUID s_iidDirectDrawGammaControl = { 0x69C11C3E, 0xB46B, 0x11D1, { 0xAD, 0x7A, 0x00, 0xC0, 0x4F, 0xC2, 0x9B, 0x4E } };
static const GUID s_iidDirectInputA = { 0x89521360, 0xAA8A, 0x11CF, { 0xBF, 0xC7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00 } };
static const GUID s_iidDirectInputW = { 0x89521361, 0xAA8A, 0x11CF, { 0xBF, 0xC7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00 } };
static const GUID s_iidDirectInput7A = { 0x9A4CB684, 0x236D, 0x11D3, { 0x8E, 0x9D, 0x00, 0xC0, 0x4F, 0x68, 0x44, 0xAE } };
static const GUID s_iidDirectInput7W = { 0x9A4CB685, 0x236D, 0x11D3, { 0x8E, 0x9D, 0x00, 0xC0, 0x4F, 0x68, 0x44, 0xAE } };
static const GUID s_iidDirectInput8A = { 0xBF798030, 0x483A, 0x4DA2, { 0xAA, 0x99, 0x5D, 0x64, 0xED, 0x36, 0x97, 0x00 } };
static const GUID s_iidDirectInput8W = { 0xBF798031, 0x483A, 0x4DA2, { 0xAA, 0x99, 0x5D, 0x64, 0xED, 0x36, 0x97, 0x00 } };
static const GUID s_iidDirectInputDeviceA = { 0x5944E662, 0xAA8A, 0x11CF, { 0xBF, 0xC7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00 } };
static const GUID s_iidDirectInputDeviceW = { 0x5944E663, 0xAA8A, 0x11CF, { 0xBF, 0xC7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00 } };
static const GUID s_iidDirectInputDevice7A = { 0x57D7C6BC, 0x8D13, 0x11D3, { 0x9D, 0x9A, 0x00, 0xC0, 0x4F, 0x68, 0x44, 0xAE } };
static const GUID s_iidDirectInputDevice7W = { 0x57D7C6BD, 0x8D13, 0x11D3, { 0x9D, 0x9A, 0x00, 0xC0, 0x4F, 0x68, 0x44, 0xAE } };
static const GUID s_iidDirectInputDevice8A = { 0x54D41080, 0xDC15, 0x4833, { 0xA4, 0x1B, 0x74, 0x8F, 0x73, 0xA3, 0x81, 0x79 } };
static const GUID s_iidDirectInputDevice8W = { 0x54D41081, 0xDC15, 0x4833, { 0xA4, 0x1B, 0x74, 0x8F, 0x73, 0xA3, 0x81, 0x79 } };

//////////////////////////////////////////////////////////////////////////
// Config

const Char* const DxEmu::Config::FileName = "dxemu.ini";

DxEmu::Config::Config()
{
	setDefaults();
}

void DxEmu::Config::setDefaults()
{
	application.forceSingleCore = False;
	application.debug.enabled = False;

	window.forceWindowed = False;
	window.forceFullscreen = False;
	window.forceGeometry = False;
	// User resize via the window border is always blocked (WS_SIZEBOX removed).
	// This flag only gates programmatic resize (SetWindowPos with a new size).
	window.allowProgrammaticResize = True;
	window.allowMovement = True;
	window.multiMonitor = False;
	window.forcedWidth = 0;
	window.forcedHeight = 0;
	window.forcedBpp = 0;
	window.forcedXPos = 0;
	window.forcedYPos = 0;

	graphics.rendering.texture.minFilter = 0;
	graphics.rendering.texture.magFilter = 0;
	graphics.rendering.texture.maxAnisotropy = 0;

	apiSpecific.directDraw.surfaceSnapshots = 0;
	apiSpecific.directDraw.surfaceBorder = 0;
}

static void trimString(char* string)
{
	if (string == NULL) return;

	char* start = string;
	while (isspace(static_cast<unsigned char>(*start))) start++;

	char* end = start + strlen(start);
	while ((end > start) && isspace(static_cast<unsigned char>(end[-1]))) end--;
	*end = '\0';

	if (start != string) memmove(string, start, static_cast<size_t>(end - start + 1));
}

static int parseBool(const char* value)
{
	if (value == NULL) return 0;
	return ((stricmp(value, "1") == 0) || (stricmp(value, "true") == 0) ||
		(stricmp(value, "yes") == 0) || (stricmp(value, "on") == 0)) ? 1 : 0;
}

Bool DxEmu::Config::loadFromFile(const Char* fileName)
{
	setDefaults();
	if (fileName == NULL) return False;

	FILE* inputFile = fopen(fileName, "r");
	if (inputFile == NULL) return False;

	char line[1024];
	char section[128] = "";
	while (fgets(line, sizeof(line), inputFile) != NULL)
	{
		trimString(line);
		const size_t length = strlen(line);
		if ((length == 0) || (line[0] == ';') || (line[0] == '#')) continue;

		if ((line[0] == '[') && (line[length - 1] == ']'))
		{
			const size_t sectionLength = length - 2;
			const size_t copyLength = (sectionLength < sizeof(section) - 1) ? sectionLength : sizeof(section) - 1;
			memcpy(section, line + 1, copyLength);
			section[copyLength] = '\0';
			trimString(section);
			continue;
		}

		char* separator = strchr(line, '=');
		if (separator == NULL) continue;
		*separator = '\0';
		char* key = line;
		char* value = separator + 1;
		trimString(key);
		trimString(value);

		if (stricmp(section, "application") == 0)
		{
			if (stricmp(key, "forceSingleCore") == 0) application.forceSingleCore = parseBool(value);
			else if (stricmp(key, "debug") == 0) application.debug.enabled = parseBool(value);
		}
		else if (stricmp(section, "window") == 0)
		{
			if (stricmp(key, "forceWindowed") == 0) window.forceWindowed = parseBool(value);
			else if (stricmp(key, "forceFullscreen") == 0) window.forceFullscreen = parseBool(value);
			else if (stricmp(key, "forceGeometry") == 0) window.forceGeometry = parseBool(value);
			else if (stricmp(key, "allowProgrammaticResize") == 0) window.allowProgrammaticResize = parseBool(value);
			else if (stricmp(key, "allowMovement") == 0) window.allowMovement = parseBool(value);
			else if (stricmp(key, "multiMonitor") == 0) window.multiMonitor = parseBool(value);
			else if (stricmp(key, "forcedWidth") == 0) window.forcedWidth = static_cast<DWORD>(atoi(value));
			else if (stricmp(key, "forcedHeight") == 0) window.forcedHeight = static_cast<DWORD>(atoi(value));
			else if (stricmp(key, "forcedBpp") == 0) window.forcedBpp = static_cast<DWORD>(atoi(value));
			else if (stricmp(key, "forcedXPos") == 0) window.forcedXPos = atoi(value);
			else if (stricmp(key, "forcedYPos") == 0) window.forcedYPos = atoi(value);
		}
		else if (stricmp(section, "texture") == 0)
		{
			if (stricmp(key, "minFilter") == 0) graphics.rendering.texture.minFilter = static_cast<Int32u>(atoi(value));
			else if (stricmp(key, "magFilter") == 0) graphics.rendering.texture.magFilter = static_cast<Int32u>(atoi(value));
			else if (stricmp(key, "maxAnisotropy") == 0) graphics.rendering.texture.maxAnisotropy = static_cast<Int32u>(atoi(value));
		}
		else if (stricmp(section, "directDraw") == 0)
		{
			if (stricmp(key, "surfaceSnapshots") == 0) apiSpecific.directDraw.surfaceSnapshots = static_cast<DWORD>(strtoul(value, NULL, 0));
			else if (stricmp(key, "surfaceBorder") == 0) apiSpecific.directDraw.surfaceBorder = static_cast<Int32u>(atoi(value));
		}
	}

	fclose(inputFile);
	return True;
}

//////////////////////////////////////////////////////////////////////////
// ApplicationInfo

DxEmu::ApplicationInfo& DxEmu::ApplicationInfo::getInstance()
{
	static ApplicationInfo instance;
	return instance;
}

//////////////////////////////////////////////////////////////////////////
// Debug output

static SRWLOCK g_logLock = SRWLOCK_INIT;
static HANDLE g_logFile = INVALID_HANDLE_VALUE;
static BOOL g_logFileChecked = FALSE;

void DxEmu::ensureOutputDirectories()
{
	::CreateDirectoryA(DXEMU_PATH_BASE, NULL);
	::CreateDirectoryA(DXEMU_PATH_LOGS, NULL);
	::CreateDirectoryA(DXEMU_PATH_SHADERS, NULL);
}

static void writeDebugLogFile(const char* line, size_t length)
{
	AcquireSRWLockExclusive(&g_logLock);

	if (!g_logFileChecked)
	{
		g_logFileChecked = TRUE;
		DxEmu::ensureOutputDirectories();
		g_logFile = ::CreateFileA(DXEMU_PATH_LOGS "ddraw.log", GENERIC_WRITE,
			FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
	}

	if (g_logFile != INVALID_HANDLE_VALUE)
	{
		DWORD written = 0;
		::WriteFile(g_logFile, line, static_cast<DWORD>(length), &written, NULL);
	}

	ReleaseSRWLockExclusive(&g_logLock);
}

void DxEmu::closeDebugLog()
{
	AcquireSRWLockExclusive(&g_logLock);

	g_logFileChecked = TRUE;
	if (g_logFile != INVALID_HANDLE_VALUE)
	{
		::CloseHandle(g_logFile);
		g_logFile = INVALID_HANDLE_VALUE;
	}

	ReleaseSRWLockExclusive(&g_logLock);
}

void DxEmu::debugLog(const char* module, const char* format, ...)
{
	static ULONGLONG s_firstTick = 0;
	if (s_firstTick == 0)
		s_firstTick = ::GetTickCount64();
	const ULONGLONG elapsedMs = ::GetTickCount64() - s_firstTick;

	char buffer[2048];
	buffer[0] = '\0';
	int length = sprintf_s(buffer, sizeof(buffer), "[%8llu.%03llu] ", elapsedMs / 1000, elapsedMs % 1000);
	if (module != NULL)
		length += sprintf_s(buffer + length, sizeof(buffer) - length, "[%s] ", module);
	if ((format != NULL) && (length >= 0) && (static_cast<size_t>(length) < sizeof(buffer)))
	{
		va_list arguments;
		va_start(arguments, format);
		vsnprintf((buffer + length), (sizeof(buffer) - length), format, arguments);
		va_end(arguments);
	}

	size_t lineLength = strlen(buffer);
	if ((lineLength + 2) < sizeof(buffer))
	{
		buffer[lineLength++] = '\n';
		buffer[lineLength] = '\0';
	}
	writeDebugLogFile(buffer, lineLength);
	OutputDebugStringA(buffer);
}

bool DxEmu::isDebugEnabled()
{
	return DxEmu::ApplicationInfo::getInstance().config.application.debug.enabled ? true : false;
}

void DxEmu::debugLogText(const char* module, const char* text)
{
	if (!DxEmu::isDebugEnabled())
		return;
	DxEmu::debugLog(module, "%s", (text != NULL) ? text : "");
}

void DxEmu::debugLogFlags(const char* module, const char* type, DWORD flags)
{
	DxEmu::debugLog(module, "%s flags = 0x%.8X", (type != NULL) ? type : "Unknown", flags);
}

void DxEmu::hookMethod(void* interfacePointer, int index, void* newFunction, void** originalFunction)
{
	if ((interfacePointer == NULL) || (newFunction == NULL)) return;

	void** vtable = *reinterpret_cast<void***>(interfacePointer);
	if (vtable == NULL) return;
	if (vtable[index] == newFunction) return;

	if (originalFunction != NULL)
	{
		if (*originalFunction == NULL)
			*originalFunction = vtable[index];
	}

	DWORD oldProtect = 0;
	if (VirtualProtect(&vtable[index], sizeof(void*), PAGE_READWRITE, &oldProtect))
	{
		vtable[index] = newFunction;
		VirtualProtect(&vtable[index], sizeof(void*), oldProtect, &oldProtect);
	}
}

//////////////////////////////////////////////////////////////////////////
// GUID helpers

static const GUID s_clsidDirectDraw5 = { 0xD7B70EE0, 0x4340, 0x11CF, { 0xB0, 0x63, 0x00, 0x20, 0xAF, 0xC2, 0xCD, 0x35 } };
static const GUID s_clsidDirectDraw7 = { 0x3C305196, 0x50DB, 0x11D3, { 0x9C, 0xFE, 0x00, 0xC0, 0x4F, 0xD9, 0x30, 0xC5 } };
static const GUID s_clsidDirectInput = { 0x25E609E2, 0xB259, 0x11CF, { 0xBF, 0xC7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00 } };
static const GUID s_clsidDirectInput2 = { 0xD8F1EEE0, 0xF4FD, 0x11D0, { 0x9C, 0x73, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00 } };
static const GUID s_clsidDirectInput7 = { 0x5348F4D1, 0x7F1B, 0x11D1, { 0x8C, 0x18, 0x00, 0xC0, 0x4F, 0xC2, 0xCD, 0x35 } };
static const GUID s_clsidDirectInput8 = { 0x25E609E4, 0xB259, 0x11CF, { 0xBF, 0xC7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00 } };
static const GUID s_clsidAMMultiMediaStream = { 0x49C5C1E4, 0x5C14, 0x11CF, { 0xA4, 0x2C, 0x00, 0xAA, 0x00, 0xB8, 0xA7, 0x90 } };

static DxEmu::InterfaceClass setModuleType(DxEmu::ModuleType* moduleType, DxEmu::ModuleType type, DxEmu::InterfaceClass interfaceClass)
{
	if (moduleType != NULL) *moduleType = type;
	return interfaceClass;
}

DxEmu::InterfaceClass DxEmu::guidToInterfaceClass(REFCLSID rclsid, ModuleType* moduleType)
{
	if (IsEqualGUID(rclsid, s_clsidDirectDraw5) || IsEqualGUID(rclsid, s_clsidDirectDraw7))
		return setModuleType(moduleType, ModuleDirectDraw, ClassIDirectDraw);

	if (IsEqualGUID(rclsid, s_clsidDirectInput) || IsEqualGUID(rclsid, s_clsidDirectInput2) ||
		IsEqualGUID(rclsid, s_clsidDirectInput7) || IsEqualGUID(rclsid, s_clsidDirectInput8))
		return setModuleType(moduleType, ModuleDirectInput, ClassIDirectInput);

	if (IsEqualGUID(rclsid, s_clsidAMMultiMediaStream))
		return setModuleType(moduleType, ModuleDirectShow, ClassIDirectShow);

	return setModuleType(moduleType, ModuleUnknown, ClassIUnknown);
}

DxEmu::InterfaceType DxEmu::guidToInterfaceType(ModuleType moduleType, REFIID riid)
{
	if (moduleType == ModuleDirectDraw)
	{
		if (IsEqualGUID(riid, s_iidDirectDraw)) return TypeIDirectDraw1;
		if (IsEqualGUID(riid, s_iidDirectDraw2)) return TypeIDirectDraw2;
		if (IsEqualGUID(riid, s_iidDirectDraw4)) return TypeIDirectDraw4;
		if (IsEqualGUID(riid, s_iidDirectDraw7)) return TypeIDirectDraw7;
		if (IsEqualGUID(riid, s_iidDirectDrawSurface)) return TypeIDirectDrawSurface1;
		if (IsEqualGUID(riid, s_iidDirectDrawSurface2)) return TypeIDirectDrawSurface2;
		if (IsEqualGUID(riid, s_iidDirectDrawSurface3)) return TypeIDirectDrawSurface3;
		if (IsEqualGUID(riid, s_iidDirectDrawSurface4)) return TypeIDirectDrawSurface4;
		if (IsEqualGUID(riid, s_iidDirectDrawSurface7)) return TypeIDirectDrawSurface7;
		if (IsEqualGUID(riid, s_iidDirectDrawPalette)) return TypeIDirectDrawPalette;
		if (IsEqualGUID(riid, s_iidDirectDrawClipper)) return TypeIDirectDrawClipper;
		if (IsEqualGUID(riid, s_iidDirectDrawColorControl)) return TypeIDirectDrawColorControl;
		if (IsEqualGUID(riid, s_iidDirectDrawGammaControl)) return TypeIDirectDrawGammaControl;
	}
	else if (moduleType == ModuleDirectInput)
	{
		if (IsEqualGUID(riid, s_iidDirectInputA) || IsEqualGUID(riid, s_iidDirectInputW)) return TypeIDirectInput;
		if (IsEqualGUID(riid, s_iidDirectInput7A) || IsEqualGUID(riid, s_iidDirectInput7W)) return TypeIDirectInput7;
		if (IsEqualGUID(riid, s_iidDirectInput8A) || IsEqualGUID(riid, s_iidDirectInput8W)) return TypeIDirectInput8;
		if (IsEqualGUID(riid, s_iidDirectInputDeviceA) || IsEqualGUID(riid, s_iidDirectInputDeviceW)) return TypeIDirectInputDevice;
		if (IsEqualGUID(riid, s_iidDirectInputDevice7A) || IsEqualGUID(riid, s_iidDirectInputDevice7W)) return TypeIDirectInputDevice7;
		if (IsEqualGUID(riid, s_iidDirectInputDevice8A) || IsEqualGUID(riid, s_iidDirectInputDevice8W)) return TypeIDirectInputDevice8;
	}
	return TypeIUnknown;
}

const Char* DxEmu::interfaceTypeToString(InterfaceType type)
{
	switch (type)
	{
		case TypeIDirectDraw1: return "IDirectDraw";
		case TypeIDirectDraw2: return "IDirectDraw2";
		case TypeIDirectDraw3: return "IDirectDraw3";
		case TypeIDirectDraw4: return "IDirectDraw4";
		case TypeIDirectDraw7: return "IDirectDraw7";
		case TypeIDirectDrawSurface1: return "IDirectDrawSurface";
		case TypeIDirectDrawSurface2: return "IDirectDrawSurface2";
		case TypeIDirectDrawSurface3: return "IDirectDrawSurface3";
		case TypeIDirectDrawSurface4: return "IDirectDrawSurface4";
		case TypeIDirectDrawSurface7: return "IDirectDrawSurface7";
		case TypeIDirectDrawPalette: return "IDirectDrawPalette";
		case TypeIDirectDrawClipper: return "IDirectDrawClipper";
		case TypeIDirectDrawColorControl: return "IDirectDrawColorControl";
		case TypeIDirectDrawGammaControl: return "IDirectDrawGammaControl";
		case TypeIDirectInput: return "IDirectInput";
		case TypeIDirectInput2: return "IDirectInput2";
		case TypeIDirectInput7: return "IDirectInput7";
		case TypeIDirectInput8: return "IDirectInput8";
		case TypeIDirectInputDevice: return "IDirectInputDevice";
		case TypeIDirectInputDevice2: return "IDirectInputDevice2";
		case TypeIDirectInputDevice7: return "IDirectInputDevice7";
		case TypeIDirectInputDevice8: return "IDirectInputDevice8";
		case TypeIDirect3D7: return "IDirect3D7";
		case TypeIDirect3DDevice7: return "IDirect3DDevice7";
		case TypeIDirectShow: return "IDirectShow";
		default: return "IUnknown";
	}
}

const Char* DxEmu::interfaceClassToString(InterfaceClass type)
{
	switch (type)
	{
		case ClassIDirectDraw: return "DirectDraw";
		case ClassIDirectDrawSurface: return "DirectDrawSurface";
		case ClassIDirectDrawPalette: return "DirectDrawPalette";
		case ClassIDirectDrawClipper: return "DirectDrawClipper";
		case ClassIDirectDrawColorControl: return "DirectDrawColorControl";
		case ClassIDirectDrawGammaControl: return "DirectDrawGammaControl";
		case ClassIDirectInput: return "DirectInput";
		case ClassIDirectInputDevice: return "DirectInputDevice";
		case ClassIDirectShow: return "DirectShow";
		default: return "Unknown";
	}
}

//////////////////////////////////////////////////////////////////////////
// Window search

struct FindMainWindowContext
{
	DWORD processId;
	HWND lastWindow;
	HWND mainWindow;
	DWORD mainWindowArea;
};

static BOOL CALLBACK findMainWindowCallback(HWND hWnd, LPARAM lParam)
{
	FindMainWindowContext* context = reinterpret_cast<FindMainWindowContext*>(lParam);

	if (!::IsWindowVisible(hWnd)) return TRUE;
	if (::GetWindow(hWnd, GW_OWNER) != NULL) return TRUE;

	if (!::IsWindow(hWnd)) return TRUE;

	DWORD processId = 0;
	::GetWindowThreadProcessId(hWnd, &processId);
	if (processId != context->processId) return TRUE;

	RECT rect;
	if (!::GetClientRect(hWnd, &rect)) return TRUE;
	const DWORD width = GetRectWidth(&rect);
	const DWORD height = GetRectHeight(&rect);
	if ((width < 16) || (height < 16)) return TRUE;

	context->lastWindow = hWnd;

	const DWORD area = width * height;
	if ((context->mainWindow == NULL) || (area > context->mainWindowArea))
	{
		context->mainWindow = hWnd;
		context->mainWindowArea = area;
	}
	return TRUE;
}

HWND DxEmu::findMainWindow(HWND* lastWindow)
{
	FindMainWindowContext context;
	context.processId = ::GetCurrentProcessId();
	context.lastWindow = NULL;
	context.mainWindow = NULL;
	context.mainWindowArea = 0;

	::EnumWindows(findMainWindowCallback, reinterpret_cast<LPARAM>(&context));

	if (lastWindow != NULL) *lastWindow = context.lastWindow;
	return context.mainWindow;
}

//////////////////////////////////////////////////////////////////////////
// Utils implementation

Bool Utils::isFileExists(const Char* fileName)
{
	if (fileName == NULL) return False;
	const DWORD attributes = ::GetFileAttributesA(fileName);
	return ((attributes != INVALID_FILE_ATTRIBUTES) && ((attributes & FILE_ATTRIBUTE_DIRECTORY) == 0)) ? True : False;
}

Int32s Utils::loadResource(LPCSTR resourceName, Void* buffer, Int32u bufferSize)
{
	if ((resourceName == NULL) || (buffer == NULL) || (bufferSize == 0)) return -1;

	HMODULE hModule = ::GetModuleHandleA(NULL);
	if (hModule == NULL) return -1;

	// Try the module that contains this code (the DLL) first
	HMODULE hCurrentModule = NULL;
	if (::GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
		reinterpret_cast<LPCSTR>(&Utils::loadResource), &hCurrentModule) && (hCurrentModule != NULL))
	{
		hModule = hCurrentModule;
	}

	HRSRC hResource = ::FindResourceA(hModule, resourceName, RT_RCDATA);
	if (hResource == NULL) return -1;

	HGLOBAL hData = ::LoadResource(hModule, hResource);
	if (hData == NULL) return -1;

	const DWORD dataSize = ::SizeofResource(hModule, hResource);
	const void* data = ::LockResource(hData);
	if ((data == NULL) || (dataSize == 0)) return -1;

	const Int32u copySize = (dataSize < bufferSize) ? dataSize : bufferSize;
	memcpy(buffer, data, copySize);
	return static_cast<Int32s>(copySize);
}

Void Utils::getSystemTime(SYSTEMTIME& systemTime)
{
	::GetLocalTime(&systemTime);
}

static void queryVersionString(void* versionData, WORD language, WORD codePage, const char* key, char* buffer, size_t bufferSize)
{
	char queryPath[256];
	sprintf_s(queryPath, sizeof(queryPath), "\\StringFileInfo\\%04x%04x\\%s", language, codePage, key);

	LPVOID value = NULL;
	UINT valueSize = 0;
	if (!::VerQueryValueA(versionData, queryPath, &value, &valueSize) || (value == NULL)) return;

	strncpy(buffer, static_cast<LPCSTR>(value), bufferSize - 1);
	buffer[bufferSize - 1] = '\0';
}

Bool Utils::getFileVersionInfo(const Char* fileName, FileVersionInfo& fileVersionInfo)
{
	eraseMemory(&fileVersionInfo, sizeof(fileVersionInfo));
	if (fileName == NULL) return False;

	DWORD handle = 0;
	const DWORD versionSize = ::GetFileVersionInfoSizeA(fileName, &handle);
	if (versionSize == 0) return False;

	void* versionData = malloc(versionSize);
	if (versionData == NULL) return False;

	VS_FIXEDFILEINFO* fixedInfo = NULL;
	UINT fixedInfoSize = 0;
	const Bool loaded = ::GetFileVersionInfoA(fileName, handle, versionSize, versionData) &&
		::VerQueryValueA(versionData, "\\", reinterpret_cast<void**>(&fixedInfo), &fixedInfoSize) && (fixedInfo != NULL);
	if (!loaded)
	{
		free(versionData);
		return False;
	}

	sprintf_s(fileVersionInfo.query.fileVersion, sizeof(fileVersionInfo.query.fileVersion), "%u.%u.%u.%u",
		fixedInfo->dwFileVersionMS >> 16, fixedInfo->dwFileVersionMS & 0xFFFF,
		fixedInfo->dwFileVersionLS >> 16, fixedInfo->dwFileVersionLS & 0xFFFF);
	sprintf_s(fileVersionInfo.query.productVersion, sizeof(fileVersionInfo.query.productVersion), "%u.%u.%u.%u",
		fixedInfo->dwProductVersionMS >> 16, fixedInfo->dwProductVersionMS & 0xFFFF,
		fixedInfo->dwProductVersionLS >> 16, fixedInfo->dwProductVersionLS & 0xFFFF);

	WORD* translation = NULL;
	UINT translationSize = 0;
	if (::VerQueryValueA(versionData, "\\VarFileInfo\\Translation", reinterpret_cast<void**>(&translation), &translationSize) &&
		(translation != NULL) && (translationSize >= sizeof(WORD) * 2))
	{
		queryVersionString(versionData, translation[0], translation[1], "FileDescription",
			fileVersionInfo.query.fileDescription, sizeof(fileVersionInfo.query.fileDescription));
		queryVersionString(versionData, translation[0], translation[1], "ProductName",
			fileVersionInfo.query.productName, sizeof(fileVersionInfo.query.productName));
	}

	strcpy_s(fileVersionInfo.fileVersionText, sizeof(fileVersionInfo.fileVersionText), fileVersionInfo.query.fileVersion);
	strcpy_s(fileVersionInfo.productVersionText, sizeof(fileVersionInfo.productVersionText), fileVersionInfo.query.productVersion);

	free(versionData);
	return True;
}
