#include <GL/glbind.h>

#include <stdio.h>
#include <stdarg.h>
#include <string.h>

//////////////////////////////////////////////////////////////////////////
// GLBind replacement implementation.
// Loads OpenGL extension entry points with wglGetProcAddress. A temporary
// legacy context is created because wglGetProcAddress needs a current
// context on Windows.

extern "C" {
	BOOL (WINAPI *wglChoosePixelFormatARB)(HDC, const int*, const FLOAT*, UINT, int*, UINT*) = NULL;
	BOOL (WINAPI *wglGetPixelFormatAttribivARB)(HDC, int, int, UINT, const int*, int*) = NULL;
	HGLRC (WINAPI *wglCreateContextAttribsARB)(HDC, HGLRC, const int*) = NULL;
	const char* (WINAPI *wglGetExtensionsStringARB)(HDC) = NULL;
	BOOL (WINAPI *wglSwapIntervalEXT)(int) = NULL;
	int (WINAPI *wglGetSwapIntervalEXT)(void) = NULL;
	PFNWGLGETGPUIDSAMDPROC wglGetGPUIDsAMD = NULL;
	PFNWGLGETGPUINFOAMDPROC wglGetGPUInfoAMD = NULL;
	PFNWGLGETCONTEXTGPUIDAMDPROC wglGetContextGPUIDAMD = NULL;

	GLhandleARB (APIENTRY *glCreateShaderObjectARB)(GLenum) = NULL;
	GLhandleARB (APIENTRY *glCreateProgramObjectARB)(void) = NULL;
	void (APIENTRY *glAttachObjectARB)(GLhandleARB, GLhandleARB) = NULL;
	void (APIENTRY *glDetachObjectARB)(GLhandleARB, GLhandleARB) = NULL;
	void (APIENTRY *glDeleteObjectARB)(GLhandleARB) = NULL;
	void (APIENTRY *glShaderSourceARB)(GLhandleARB, GLsizei, const GLcharARB* const*, const GLint*) = NULL;
	void (APIENTRY *glCompileShaderARB)(GLhandleARB) = NULL;
	void (APIENTRY *glLinkProgramARB)(GLhandleARB) = NULL;
	void (APIENTRY *glUseProgramObjectARB)(GLhandleARB) = NULL;
	void (APIENTRY *glGetObjectParameterivARB)(GLhandleARB, GLenum, GLint*) = NULL;
	void (APIENTRY *glGetInfoLogARB)(GLhandleARB, GLsizei, GLsizei*, GLcharARB*) = NULL;
	GLhandleARB (APIENTRY *glGetHandleARB)(GLenum) = NULL;
	GLint (APIENTRY *glGetUniformLocationARB)(GLhandleARB, const GLcharARB*) = NULL;
	void (APIENTRY *glGetUniformfvARB)(GLhandleARB, GLint, GLfloat*) = NULL;
	void (APIENTRY *glGetUniformivARB)(GLhandleARB, GLint, GLint*) = NULL;
	void (APIENTRY *glUniform1fvARB)(GLint, GLsizei, const GLfloat*) = NULL;
	void (APIENTRY *glUniform1ivARB)(GLint, GLsizei, const GLint*) = NULL;
	void (APIENTRY *glUniform2fvARB)(GLint, GLsizei, const GLfloat*) = NULL;
	void (APIENTRY *glUniform2ivARB)(GLint, GLsizei, const GLint*) = NULL;
	void (APIENTRY *glUniform3fvARB)(GLint, GLsizei, const GLfloat*) = NULL;
	void (APIENTRY *glUniform3ivARB)(GLint, GLsizei, const GLint*) = NULL;
	void (APIENTRY *glUniform4fvARB)(GLint, GLsizei, const GLfloat*) = NULL;
	void (APIENTRY *glUniform4ivARB)(GLint, GLsizei, const GLint*) = NULL;

	void (APIENTRY *glActiveTextureARB)(GLenum) = NULL;
	void (APIENTRY *glClientActiveTextureARB)(GLenum) = NULL;
	void (APIENTRY *glGenBuffersARB)(GLsizei, GLuint*) = NULL;
	void (APIENTRY *glBindBufferARB)(GLenum, GLuint) = NULL;
	void (APIENTRY *glBufferDataARB)(GLenum, GLsizeiptrARB, const void*, GLenum) = NULL;
	void* (APIENTRY *glMapBufferARB)(GLenum, GLenum) = NULL;
	GLboolean (APIENTRY *glUnmapBufferARB)(GLenum) = NULL;
	void (APIENTRY *glDeleteBuffers)(GLsizei, const GLuint*) = NULL;

	void (APIENTRY *glGenFramebuffersEXT)(GLsizei, GLuint*) = NULL;
	void (APIENTRY *glBindFramebufferEXT)(GLenum, GLuint) = NULL;
	void (APIENTRY *glDeleteFramebuffersEXT)(GLsizei, const GLuint*) = NULL;
	GLenum (APIENTRY *glCheckFramebufferStatusEXT)(GLenum) = NULL;
	void (APIENTRY *glFramebufferTexture2DEXT)(GLenum, GLenum, GLenum, GLuint, GLint) = NULL;
	void (APIENTRY *glFramebufferRenderbufferEXT)(GLenum, GLenum, GLenum, GLuint) = NULL;

	void (APIENTRY *glGenRenderbuffersEXT)(GLsizei, GLuint*) = NULL;
	void (APIENTRY *glBindRenderbufferEXT)(GLenum, GLuint) = NULL;
	void (APIENTRY *glDeleteRenderbuffersEXT)(GLsizei, const GLuint*) = NULL;
	void (APIENTRY *glRenderbufferStorageEXT)(GLenum, GLenum, GLsizei, GLsizei) = NULL;

	void (APIENTRY *glBlitFramebufferEXT)(GLint, GLint, GLint, GLint, GLint, GLint, GLint, GLint, GLbitfield, GLenum) = NULL;
}

static GLBindPrintCallback g_printCallback = NULL;
static int g_initResult = -1;
static BOOL g_missingRequiredProc = FALSE;

static void glbindPrint(const char* format, ...)
{
	if (g_printCallback == NULL) return;

	char buffer[1024];
	va_list arguments;
	va_start(arguments, format);
	vsnprintf(buffer, sizeof(buffer), format, arguments);
	va_end(arguments);

	buffer[sizeof(buffer) - 1] = '\0';
	g_printCallback(buffer);
}

void glbind_set_callback(GLBindPrintCallback callback)
{
	g_printCallback = callback;
}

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

static PROC getProcAddressGL(const char* name)
{
	PROC proc = ::wglGetProcAddress(name);
	const INT_PTR value = reinterpret_cast<INT_PTR>(proc);

	// wglGetProcAddress returns 0, 1, 2, 3 or -1 when a function is not found.
	if ((value == 0) || (value == 1) || (value == 2) || (value == 3) || (value == -1))
	{
		HMODULE hOpenGL = ::GetModuleHandleA("opengl32.dll");
		proc = (hOpenGL != NULL) ? ::GetProcAddress(hOpenGL, name) : NULL;
	}

	return proc;
}

static void loadExtensions()
{
	#define LOAD_PROC(ProcName, Symbol, Required) \
		do { \
			Symbol = reinterpret_cast<decltype(Symbol)>(getProcAddressGL(ProcName)); \
			if (Symbol == NULL) \
			{ \
				if (Required) g_missingRequiredProc = TRUE; \
				glbindPrint("GLBind: missing %s%s", ProcName, (Required) ? " (required)" : ""); \
			} \
		} while (0)

	// WGL extensions are optional: the renderer has fallbacks for old contexts.
	LOAD_PROC("wglChoosePixelFormatARB", wglChoosePixelFormatARB, FALSE);
	LOAD_PROC("wglGetPixelFormatAttribivARB", wglGetPixelFormatAttribivARB, FALSE);
	LOAD_PROC("wglCreateContextAttribsARB", wglCreateContextAttribsARB, FALSE);
	LOAD_PROC("wglGetExtensionsStringARB", wglGetExtensionsStringARB, FALSE);
	LOAD_PROC("wglSwapIntervalEXT", wglSwapIntervalEXT, FALSE);
	LOAD_PROC("wglGetSwapIntervalEXT", wglGetSwapIntervalEXT, FALSE);
	LOAD_PROC("wglGetGPUIDsAMD", wglGetGPUIDsAMD, FALSE);
	LOAD_PROC("wglGetGPUInfoAMD", wglGetGPUInfoAMD, FALSE);
	LOAD_PROC("wglGetContextGPUIDAMD", wglGetContextGPUIDAMD, FALSE);

	// Shader objects (ARB_shader_objects) are required by the renderer.
	LOAD_PROC("glCreateShaderObjectARB", glCreateShaderObjectARB, TRUE);
	LOAD_PROC("glCreateProgramObjectARB", glCreateProgramObjectARB, TRUE);
	LOAD_PROC("glAttachObjectARB", glAttachObjectARB, TRUE);
	LOAD_PROC("glDetachObjectARB", glDetachObjectARB, TRUE);
	LOAD_PROC("glDeleteObjectARB", glDeleteObjectARB, TRUE);
	LOAD_PROC("glShaderSourceARB", glShaderSourceARB, TRUE);
	LOAD_PROC("glCompileShaderARB", glCompileShaderARB, TRUE);
	LOAD_PROC("glLinkProgramARB", glLinkProgramARB, TRUE);
	LOAD_PROC("glUseProgramObjectARB", glUseProgramObjectARB, TRUE);
	LOAD_PROC("glGetObjectParameterivARB", glGetObjectParameterivARB, TRUE);
	LOAD_PROC("glGetInfoLogARB", glGetInfoLogARB, TRUE);
	LOAD_PROC("glGetHandleARB", glGetHandleARB, TRUE);
	LOAD_PROC("glGetUniformLocationARB", glGetUniformLocationARB, TRUE);
	LOAD_PROC("glGetUniformfvARB", glGetUniformfvARB, TRUE);
	LOAD_PROC("glGetUniformivARB", glGetUniformivARB, TRUE);
	LOAD_PROC("glUniform1fvARB", glUniform1fvARB, TRUE);
	LOAD_PROC("glUniform1ivARB", glUniform1ivARB, TRUE);
	LOAD_PROC("glUniform2fvARB", glUniform2fvARB, TRUE);
	LOAD_PROC("glUniform2ivARB", glUniform2ivARB, TRUE);
	LOAD_PROC("glUniform3fvARB", glUniform3fvARB, TRUE);
	LOAD_PROC("glUniform3ivARB", glUniform3ivARB, TRUE);
	LOAD_PROC("glUniform4fvARB", glUniform4fvARB, TRUE);
	LOAD_PROC("glUniform4ivARB", glUniform4ivARB, TRUE);
	LOAD_PROC("glActiveTextureARB", glActiveTextureARB, TRUE);
	LOAD_PROC("glClientActiveTextureARB", glClientActiveTextureARB, TRUE);

	// Pixel buffer extensions are optional.
	LOAD_PROC("glGenBuffersARB", glGenBuffersARB, FALSE);
	LOAD_PROC("glBindBufferARB", glBindBufferARB, FALSE);
	LOAD_PROC("glBufferDataARB", glBufferDataARB, FALSE);
	LOAD_PROC("glMapBufferARB", glMapBufferARB, FALSE);
	LOAD_PROC("glUnmapBufferARB", glUnmapBufferARB, FALSE);
	glDeleteBuffers = reinterpret_cast<decltype(glDeleteBuffers)>(getProcAddressGL("glDeleteBuffers"));
	if (glDeleteBuffers == NULL)
		glDeleteBuffers = reinterpret_cast<decltype(glDeleteBuffers)>(getProcAddressGL("glDeleteBuffersARB"));
	if (glDeleteBuffers == NULL)
		glbindPrint("GLBind: missing glDeleteBuffers");

	// Framebuffer objects and blit are required by the renderer.
	LOAD_PROC("glGenFramebuffersEXT", glGenFramebuffersEXT, TRUE);
	LOAD_PROC("glBindFramebufferEXT", glBindFramebufferEXT, TRUE);
	LOAD_PROC("glDeleteFramebuffersEXT", glDeleteFramebuffersEXT, TRUE);
	LOAD_PROC("glCheckFramebufferStatusEXT", glCheckFramebufferStatusEXT, TRUE);
	LOAD_PROC("glFramebufferTexture2DEXT", glFramebufferTexture2DEXT, TRUE);
	LOAD_PROC("glFramebufferRenderbufferEXT", glFramebufferRenderbufferEXT, TRUE);
	LOAD_PROC("glGenRenderbuffersEXT", glGenRenderbuffersEXT, TRUE);
	LOAD_PROC("glBindRenderbufferEXT", glBindRenderbufferEXT, TRUE);
	LOAD_PROC("glDeleteRenderbuffersEXT", glDeleteRenderbuffersEXT, TRUE);
	LOAD_PROC("glRenderbufferStorageEXT", glRenderbufferStorageEXT, TRUE);
	LOAD_PROC("glBlitFramebufferEXT", glBlitFramebufferEXT, TRUE);

	#undef LOAD_PROC
}

static BOOL createDummyContextAndLoad()
{
	BOOL result = FALSE;
	HWND hWnd = NULL;
	HDC hDC = NULL;
	HGLRC hRC = NULL;

	const HINSTANCE hInstance = ::GetModuleHandleA(NULL);
	const char* const className = "DxEmuGLBindDummy";

	WNDCLASSA windowClass;
	memset(&windowClass, 0, sizeof(windowClass));
	windowClass.style = CS_OWNDC;
	windowClass.lpfnWndProc = DefWindowProcA;
	windowClass.hInstance = hInstance;
	windowClass.lpszClassName = className;
	const BOOL classRegistered = (::RegisterClassA(&windowClass) != 0);

	do
	{
		hWnd = ::CreateWindowExA(0, className, "DxEmuGLBindDummy", WS_POPUP,
			0, 0, 1, 1, NULL, NULL, hInstance, NULL);
		if (hWnd == NULL)
		{
			glbindPrint("GLBind: cannot create dummy window [error = %lu]", ::GetLastError());
			break;
		}

		hDC = ::GetDC(hWnd);
		if (hDC == NULL)
		{
			glbindPrint("GLBind: cannot get dummy window device context");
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
			glbindPrint("GLBind: cannot set dummy pixel format [error = %lu]", ::GetLastError());
			break;
		}

		hRC = ::wglCreateContext(hDC);
		if (hRC == NULL)
		{
			glbindPrint("GLBind: wglCreateContext failed [error = %lu]", ::GetLastError());
			break;
		}

		const HGLRC hPreviousRC = ::wglGetCurrentContext();
		const HDC hPreviousDC = ::wglGetCurrentDC();

		if (!::wglMakeCurrent(hDC, hRC))
		{
			glbindPrint("GLBind: wglMakeCurrent failed [error = %lu]", ::GetLastError());
			break;
		}

		g_missingRequiredProc = FALSE;
		loadExtensions();

		const GLubyte* versionString = ::glGetString(GL_VERSION);
		if (versionString != NULL)
			glbindPrint("GLBind: OpenGL %s", reinterpret_cast<const char*>(versionString));
		else glbindPrint("GLBind: cannot query OpenGL version");

		result = (versionString != NULL) && !g_missingRequiredProc;

		// Restore the context that was current before this temporary context.
		if (hPreviousRC != NULL)
		{
			if (!::wglMakeCurrent(hPreviousDC, hPreviousRC))
			{
				glbindPrint("GLBind: cannot restore previous OpenGL context");
				result = FALSE;
			}
		}
		else if (!::wglMakeCurrent(NULL, NULL))
		{
			glbindPrint("GLBind: cannot release dummy OpenGL context");
			result = FALSE;
		}
	} while (0);

	if (hRC != NULL)
	{
		if (::wglGetCurrentContext() == hRC)
			::wglMakeCurrent(NULL, NULL);

		if (!::wglDeleteContext(hRC))
			glbindPrint("GLBind: wglDeleteContext failed [error = %lu]", ::GetLastError());
	}

	if (hDC != NULL)
		::ReleaseDC(hWnd, hDC);

	if (hWnd != NULL)
		::DestroyWindow(hWnd);

	if (classRegistered)
		::UnregisterClassA(className, hInstance);

	return result;
}

int glbind_init(const char* libraryPath, int version, int vendor, int options)
{
	// Arguments are kept for API compatibility with the original GLBind.
	(void)libraryPath;
	(void)version;
	(void)vendor;
	(void)options;

	if (g_initResult >= 0)
		return g_initResult;

	g_initResult = createDummyContextAndLoad() ? 0 : 1;
	glbindPrint((g_initResult == 0) ? "GLBind initialized" : "GLBind initialization failed");
	return g_initResult;
}

int glbind_check_extension(const char* extension)
{
	if (extension == NULL) return 0;

	const char* extensionsString = reinterpret_cast<const char*>(::glGetString(GL_EXTENSIONS));
	return ((extensionsString != NULL) && (strstr(extensionsString, extension) != NULL)) ? 1 : 0;
}
