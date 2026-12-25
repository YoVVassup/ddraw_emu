#include <ddraw/ddraw_common.hpp>

//////////////////////////////////////////////////////////////////////////

#if DDRAW_OPENGL

#include <stdio.h>
#include <string.h>

// Helpers used by the OpenGL renderer around Win32 pixel format calls.
extern "C" {

BOOL WINAPI wglChoosePixelFormat(HDC hDC, const PIXELFORMATDESCRIPTOR* pixelFormatDescriptor)
{
	if ((hDC == NULL) || (pixelFormatDescriptor == NULL)) return 0;
	return ::ChoosePixelFormat(hDC, pixelFormatDescriptor);
}

BOOL WINAPI wglSetPixelFormat(HDC hDC, int iPixelFormat, const PIXELFORMATDESCRIPTOR* pixelFormatDescriptor)
{
	if ((hDC == NULL) || (pixelFormatDescriptor == NULL)) return FALSE;
	return ::SetPixelFormat(hDC, iPixelFormat, pixelFormatDescriptor);
}

} // extern "C"

static Bool loadOpenGLFromDummyContext()
{
	Bool result = False;
	HWND hWnd = NULL;
	HDC hDC = NULL;
	HGLRC hRC = NULL;

	const HINSTANCE hInstance = ::GetModuleHandleA(NULL);
	const char* const className = "DxEmuGLDummy";

	WNDCLASSA windowClass;
	memset(&windowClass, 0, sizeof(windowClass));
	windowClass.style = CS_OWNDC;
	windowClass.lpfnWndProc = DefWindowProcA;
	windowClass.hInstance = hInstance;
	windowClass.lpszClassName = className;
	const BOOL classRegistered = (::RegisterClassA(&windowClass) != 0);

	do
	{
		hWnd = ::CreateWindowExA(0, className, "DxEmuGLDummy", WS_POPUP,
			0, 0, 1, 1, NULL, NULL, hInstance, NULL);
		if (hWnd == NULL)
		{
			DDrawDebugLog("OpenGL loader: cannot create dummy window [error = %lu]", ::GetLastError());
			break;
		}

		hDC = ::GetDC(hWnd);
		if (hDC == NULL)
		{
			DDrawDebugLog("OpenGL loader: cannot get dummy window device context");
			break;
		}

		PIXELFORMATDESCRIPTOR pfd;
		memset(&pfd, 0, sizeof(pfd));
		pfd.nSize = sizeof(pfd);
		pfd.nVersion = 1;
		pfd.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
		pfd.iPixelType = PFD_TYPE_RGBA;
		pfd.cColorBits = 24;
		pfd.iLayerType = PFD_MAIN_PLANE;

		const int format = ::ChoosePixelFormat(hDC, &pfd);
		if ((format == 0) || !::SetPixelFormat(hDC, format, &pfd))
		{
			DDrawDebugLog("OpenGL loader: cannot set dummy pixel format [error = %lu]", ::GetLastError());
			break;
		}

		hRC = ::wglCreateContext(hDC);
		if (hRC == NULL)
		{
			DDrawDebugLog("OpenGL loader: wglCreateContext failed [error = %lu]", ::GetLastError());
			break;
		}

		const HGLRC hPreviousRC = ::wglGetCurrentContext();
		const HDC hPreviousDC = ::wglGetCurrentDC();

		if (!::wglMakeCurrent(hDC, hRC))
		{
			DDrawDebugLog("OpenGL loader: wglMakeCurrent failed [error = %lu]", ::GetLastError());
			break;
		}

		const int wglLoaded = gladLoaderLoadWGL(hDC);
		const int glLoaded = wglLoaded ? gladLoaderLoadGL() : 0;

		if (glLoaded != 0)
		{
			DDrawDebugLog("OpenGL loader: OpenGL %s", reinterpret_cast<const char*>(glGetString(GL_VERSION)));
		}
		else
		{
			DDrawDebugLog("OpenGL loader: glad failed to load OpenGL");
		}

		result = (glLoaded != 0)
			&& (GLAD_GL_ARB_shader_objects != 0)
			&& (GLAD_GL_ARB_multitexture != 0)
			&& (GLAD_GL_EXT_framebuffer_object != 0)
			&& (GLAD_GL_EXT_framebuffer_blit != 0);

		if (!result)
			DDrawDebugLog("OpenGL loader: required OpenGL extensions are missing");

		// Restore the context that was current before this temporary context.
		if (hPreviousRC != NULL)
		{
			if (!::wglMakeCurrent(hPreviousDC, hPreviousRC))
			{
				DDrawDebugLog("OpenGL loader: cannot restore previous OpenGL context");
				result = False;
			}
		}
		else if (!::wglMakeCurrent(NULL, NULL))
		{
			DDrawDebugLog("OpenGL loader: cannot release dummy OpenGL context");
			result = False;
		}
	} while (0);

	if (hRC != NULL)
	{
		if (::wglGetCurrentContext() == hRC)
			::wglMakeCurrent(NULL, NULL);

		if (!::wglDeleteContext(hRC))
			DDrawDebugLog("OpenGL loader: wglDeleteContext failed [error = %lu]", ::GetLastError());
	}

	if (hDC != NULL)
		::ReleaseDC(hWnd, hDC);

	if (hWnd != NULL)
		::DestroyWindow(hWnd);

	if (classRegistered)
		::UnregisterClassA(className, hInstance);

	return result;
}

Bool initializeOpenGLLoader()
{
	return loadOpenGLFromDummyContext();
}

#endif // DDRAW_OPENGL
