#include <ddraw/gl_render_context.hpp>

//////////////////////////////////////////////////////////////////////////

#if DDRAW_OPENGL

static LONG s_contextGeneration = 0;

Int32u GLRenderContext::getContextGeneration()
{
	return static_cast<Int32u>(::InterlockedCompareExchange(&s_contextGeneration, 0, 0));
}

GLRenderContext::GLRenderContext()
{
	m_hDC = NULL;
	m_hRC = NULL;
}

GLRenderContext::~GLRenderContext()
{
	destroy();
}

const GLRenderContext::FormatDescriptor& GLRenderContext::getFormatDescriptor() const
{
	return m_formatDescriptor;
}

Bool GLRenderContext::isValid() const
{
	return (m_hRC != NULL);
}

Bool GLRenderContext::isBinded() const
{
	HGLRC hRC = m_hRC;
	return (wglGetCurrentContext() == hRC);
}

Bool GLRenderContext::isAnyBinded()
{
	return (wglGetCurrentContext() != NULL);
}

Bool GLRenderContext::bind()
{
	HDC hDC = m_hDC;
	HGLRC hRC = m_hRC;

	if ((hRC != NULL) && (wglGetCurrentContext() == hRC))
		return True;

	BOOL result = wglMakeCurrent(hDC, hRC);
	if (result == FALSE)
	{
		DxEmuDebugLog(DxEmu, "$OpenGL Cannot bind context!");
		return False;
	}

	return True;
}

Bool GLRenderContext::unbind()
{
	if (!isBinded())
		return True;

	// wglMakeCurrent(NULL, NULL) flushes pending commands, so glFinish is not needed here.
	BOOL result = wglMakeCurrent(NULL, NULL);
	if (result == FALSE)
	{
		DxEmuDebugLog(DxEmu, "$OpenGL Cannot unbind current context!");
		return False;
	}

	return True;
}

Bool GLRenderContext::create(HWND hWnd, HDC hDC, FormatDescriptor& formatDescriptor)
{
	if ((hWnd == NULL) || (hDC == NULL))
		return False;

	if (formatDescriptor.colorBufferDepth > 24)
	{
		if (formatDescriptor.colorBufferDepth == 32)
			formatDescriptor.colorBufferAlpha = 8;

		formatDescriptor.colorBufferDepth = 24;
	}

	if (formatDescriptor.multisampleCount > 16)
		formatDescriptor.multisampleCount = 16;
	else if ((formatDescriptor.multisampleCount % 2) != 0)
		formatDescriptor.multisampleCount += 1; // make it even

	DxEmuDebugLog(DxEmu, "$OpenGL Creating context...");

	// http://www.opengl.org/registry/specs/ARB/wgl_pixel_format.txt
	
	// prepare variables
	//HWND hWnd = graphicsContextData.hWnd;
	//HDC hDC = graphicsContextData.hDC;
	HGLRC hRC = NULL;
	
	BYTE iColorBits = static_cast<BYTE>(formatDescriptor.colorBufferDepth);
	BYTE iAlphaBits = static_cast<BYTE>(formatDescriptor.colorBufferAlpha);
	BYTE iDepthBits = static_cast<BYTE>(formatDescriptor.depthBufferDepth);
	BYTE iStencilBits = static_cast<BYTE>(formatDescriptor.stencilBufferDepth);
	
	BOOL bCompatibilityMode = static_cast<BOOL>(formatDescriptor.compatibilityMode);
	BOOL bDirectRendering = static_cast<BOOL>(formatDescriptor.directRendering);
	BOOL bDoubleBuffered = static_cast<BOOL>(formatDescriptor.doubleBuffered);
	BOOL bMultisampleEnable = static_cast<BOOL>(formatDescriptor.multisampleCount);
	INT iMultisampleCount = static_cast<INT>(formatDescriptor.multisampleCount);
	INT iSwapInterval = static_cast<INT>(formatDescriptor.swapInterval);
	BOOL bStereoscopic = static_cast<BOOL>(formatDescriptor.stereoscopic);

	// fill pixel format descriptor
	PIXELFORMATDESCRIPTOR pfd = {0};
	pfd.nSize = sizeof(pfd);
	pfd.nVersion = 1;
	pfd.dwFlags = PFD_SUPPORT_OPENGL | PFD_SWAP_EXCHANGE;
	pfd.iPixelType = PFD_TYPE_RGBA;
	pfd.cColorBits = iColorBits;
	pfd.cAlphaBits = iAlphaBits;
	pfd.cDepthBits = iDepthBits;
	pfd.cStencilBits = iStencilBits;
	pfd.iLayerType = PFD_MAIN_PLANE;

	if (bDoubleBuffered == TRUE)
		pfd.dwFlags |= PFD_DOUBLEBUFFER;

	if (bStereoscopic == TRUE)
		pfd.dwFlags |= PFD_STEREO;

	if (bDirectRendering == FALSE)
		pfd.dwFlags |= PFD_GENERIC_FORMAT;

	if (hWnd != NULL)
		pfd.dwFlags |= PFD_DRAW_TO_WINDOW | PFD_SUPPORT_COMPOSITION;
	else pfd.dwFlags |= PFD_DRAW_TO_BITMAP;

	// determine which version of the context we will create
	INT iContextVersion;
	if ((bCompatibilityMode == FALSE) && (wglCreateContextAttribsARB != NULL))
		iContextVersion = 30; // OpenGL v3.0
	else if ((wglChoosePixelFormatARB != NULL) && (wglGetPixelFormatAttribivARB != NULL))
		iContextVersion = 21; // OpenGL v2.1
	else iContextVersion = 12; // OpenGL v1.2

	// disable multisampling on legacy version
	if (iContextVersion < 21)
	{
		bMultisampleEnable = FALSE;
		iMultisampleCount = 0;
	}

	// create context
	if (iContextVersion == 21)
	{	
		INT iFormats[32];
		UINT nNumFormats = 0;
		UINT nMaxFormats = GetArrayLength(iFormats);

		while (nNumFormats == 0)
		{
			// wglChoosePixelFormatARB is supported, try to choose and set pixel format with it
			INT iAttribIList[] =
			{
				((hWnd != NULL) ? WGL_DRAW_TO_WINDOW_ARB : WGL_DRAW_TO_BITMAP_ARB), GL_TRUE,
				WGL_SUPPORT_OPENGL_ARB,	GL_TRUE,
				WGL_DOUBLE_BUFFER_ARB,	((bDoubleBuffered == TRUE) ? GL_TRUE : GL_FALSE),
				WGL_ACCELERATION_ARB,	((bDirectRendering == TRUE) ? WGL_FULL_ACCELERATION_ARB : WGL_NO_ACCELERATION_ARB),
				WGL_SWAP_METHOD_ARB,	WGL_SWAP_EXCHANGE_ARB,
				WGL_PIXEL_TYPE_ARB,		WGL_TYPE_RGBA_ARB,
				WGL_COLOR_BITS_ARB,		iColorBits,
				WGL_ALPHA_BITS_ARB,		iAlphaBits,
				WGL_DEPTH_BITS_ARB,		iDepthBits,
				WGL_STENCIL_BITS_ARB,	iStencilBits,
				WGL_STEREO_ARB,			((bStereoscopic == TRUE) ? GL_TRUE : GL_FALSE),
				WGL_SAMPLE_BUFFERS_ARB,	((bMultisampleEnable == TRUE) ? GL_TRUE : GL_FALSE),
				WGL_SAMPLES_ARB,		((bMultisampleEnable == TRUE) ? iMultisampleCount : 0),
				0, 0
			};

			if ((wglChoosePixelFormatARB(hDC, iAttribIList, NULL, nMaxFormats, iFormats, &nNumFormats) == FALSE) || (nNumFormats == 0))
			{
				nNumFormats = 0;

				if (bMultisampleEnable == TRUE)
				{
					if (iMultisampleCount >= 2)
						iMultisampleCount -= 2; // decrease multisampling factor
					else bMultisampleEnable = FALSE; // disable multisampling
				}
				else if (iStencilBits > 0)
					iStencilBits /= 2;
				else if (iDepthBits > 0)
					iDepthBits /= 2;
				else break;
			}
		}

		if (nNumFormats > nMaxFormats)
			nNumFormats = nMaxFormats;

		// try to set one of returned pixel format
		UINT nAttributes = 3;
		INT iAttribIList[] = {WGL_ACCELERATION_ARB, WGL_SAMPLE_BUFFERS_ARB, WGL_SAMPLES_ARB, 0, 0};
		INT iValuesIList[4];

		BOOL bResult = FALSE;
		for (UINT iFormatIndex = 0; iFormatIndex < nNumFormats; iFormatIndex++)
		{
			INT iPixelFormat = iFormats[iFormatIndex];

			memset(iValuesIList, 0, sizeof(iValuesIList));
			if (!wglGetPixelFormatAttribivARB(hDC, iPixelFormat, 0, nAttributes, iAttribIList, iValuesIList))
				continue;

			if (iValuesIList[0] != WGL_FULL_ACCELERATION_ARB)
			{
				// format doesn't support hardware acceleration
				if ((iFormatIndex + 1) != nNumFormats)
					continue; 

				// if its last format, we will use it
			}

			if ((bMultisampleEnable == TRUE) && 
				((iValuesIList[1] == GL_FALSE) || (iValuesIList[2] < iMultisampleCount)))
			{
				// format doesn't support multisampling, or its lower than requested
				if ((iFormatIndex + 1) != nNumFormats)
					continue; 

				// if its last format, we will use it
				iMultisampleCount = iValuesIList[2];
			}

			bResult = wglSetPixelFormat(hDC, iPixelFormat, &pfd);
			if (bResult == TRUE)
				break;
		}

		if (bResult != FALSE)
			hRC = wglCreateContext(hDC);
	}
	else
	{
		INT iFormat = wglChoosePixelFormat(hDC, &pfd);
		BOOL bResult = wglSetPixelFormat(hDC, iFormat, &pfd);
		if (bResult == FALSE)
		{
			DxEmuDebugLog(DxEmu, "$OpenGL Could not select pixel format!");
			return False;
		}

		hRC = wglCreateContext(hDC);
	}

	if (hRC == NULL)
	{
		DxEmuDebugLog(DxEmu, "$OpenGL Cannot create context!");
		return False;
	}

	BOOL bResult = wglMakeCurrent(hDC, hRC);
	if (bResult == FALSE)
	{
		wglDeleteContext(hRC);
		DxEmuDebugLog(DxEmu, "$OpenGL Cannot make context current!");
		return False;
	}

	if (iContextVersion >= 30)
	{	// we will create new context, compatible with OpenGL v3.0

		// http://sites.google.com/site/opengltutorialsbyaks/introduction-to-opengl-3-2---tutorial-01
		// http://www.opengl.org/wiki/Tutorial:_OpenGL_3.1_The_First_Triangle_%28C%2B%2B/Win%29
		// http://www.flashbang.se/archives/146
		// http://developer.amd.com/gpu_assets/GL3_WhitePaper.pdf

		HGLRC hOldRC = hRC;

		const GLubyte* versionString = glGetString(GL_VERSION); 

		INT iVersionMajor = 0;
		INT iVersionMinor = 0; 

		if (versionString != NULL)
		{
			iVersionMajor = (versionString[0] - '0');
			if (iVersionMajor >= 3)
			{
				GLint versionMajor, versionMinor;
				glGetIntegerv(GL_MAJOR_VERSION, &versionMajor);
				glGetIntegerv(GL_MINOR_VERSION, &versionMinor);

				iVersionMajor = static_cast<INT>(versionMajor);
				iVersionMinor = static_cast<INT>(versionMinor);
			} else iVersionMinor = (versionString[2] - '0');
		}

		// something went wrong?
		if (iVersionMajor < 3)
		{
			iVersionMajor = 3;
			iVersionMinor = 0;
		}

		const INT iAttribIList[] =
		{
			WGL_CONTEXT_MAJOR_VERSION_ARB,	iVersionMajor,
			WGL_CONTEXT_MINOR_VERSION_ARB,	iVersionMinor,
			WGL_CONTEXT_FLAGS_ARB,			WGL_CONTEXT_FORWARD_COMPATIBLE_BIT_ARB,
			0, 0
		};

		hRC = wglCreateContextAttribsARB(hDC, NULL, iAttribIList);
		if (hRC != NULL)
		{
			// delete old context
			wglMakeCurrent(NULL, NULL);
			wglDeleteContext(hOldRC);

			wglMakeCurrent(hDC, hRC);
		}
		else
		{
			DxEmuDebugLog(DxEmu, "$OpenGL Cannot create OpenGL v3 context!");
			hRC = hOldRC;
		}
	}

	if (wglSwapIntervalEXT != NULL)
	{
		bResult = wglSwapIntervalEXT(iSwapInterval);

		if (bResult == FALSE)
		{
			DxEmuDebugLog(DxEmu, "$OpenGL Unable to turn vsync %s!", ((iSwapInterval != 0) ? "on" : "off"));
			iSwapInterval = (wglGetSwapIntervalEXT != NULL) ? wglGetSwapIntervalEXT() : 0;
		}	
	}
	else
	{
		if (iSwapInterval != 0)
		{
			DxEmuDebugLog(DxEmu, "$OpenGL Unable to switch vsync (unsupported)!");
			iSwapInterval = 0;
		}
	}

	m_hDC = hDC;
	m_hRC = hRC;
	::InterlockedIncrement(&s_contextGeneration);

	formatDescriptor.colorBufferDepth = static_cast<Int32u>(iColorBits);
	formatDescriptor.colorBufferAlpha = static_cast<Int32u>(iAlphaBits);
	formatDescriptor.depthBufferDepth = static_cast<Int32u>(iDepthBits);
	formatDescriptor.stencilBufferDepth = static_cast<Int32u>(iStencilBits);

	formatDescriptor.directRendering = static_cast<Bool>(bDirectRendering == TRUE);
	formatDescriptor.doubleBuffered = static_cast<Bool>(bDoubleBuffered == TRUE);
	formatDescriptor.multisampleCount = static_cast<Int32u>(iMultisampleCount);
	formatDescriptor.swapInterval = static_cast<Int32u>(iSwapInterval);
	
	DxEmuDebugLog(DxEmu, "$OpenGL Color depth: %dbit", formatDescriptor.colorBufferDepth);
	DxEmuDebugLog(DxEmu, "$OpenGL Color alpha: %dbit", formatDescriptor.colorBufferAlpha);
	DxEmuDebugLog(DxEmu, "$OpenGL Depth buffer: %dbit", formatDescriptor.depthBufferDepth);
	DxEmuDebugLog(DxEmu, "$OpenGL Stencil buffer: %dbit", formatDescriptor.stencilBufferDepth);
	DxEmuDebugLog(DxEmu, "$OpenGL Multisample anti-aliasing: %dx", formatDescriptor.multisampleCount);
	DxEmuDebugLog(DxEmu, "$OpenGL VSync swap interval: %d", formatDescriptor.swapInterval);

	DxEmuDebugLog(DxEmu, "$OpenGL Context created successfully!");

	m_formatDescriptor = formatDescriptor;
	
	return True;
}

Bool GLRenderContext::create(const GLRenderContext& renderContext)
{
	if (!renderContext.isValid())
		return False;

	BOOL bCompabilityMode = renderContext.m_formatDescriptor.compatibilityMode;
	HDC hDC = renderContext.m_hDC;
	HGLRC hRC1 = renderContext.m_hRC;
	HGLRC hRC2 = NULL;

	BOOL bShared = FALSE;

	// we have context already created, so create shared context
	if ((bCompabilityMode == FALSE) && (wglCreateContextAttribsARB != NULL))
	{	// new way

		// get OpenGL version, result is in format like 2.1.21551
		const GLubyte* versionString = glGetString(GL_VERSION);

		INT iVersionMajor = 0;
		INT iVersionMinor = 0; 

		if (versionString != NULL)
		{
			iVersionMajor = (versionString[0] - '0');
			if (iVersionMajor >= 3)
			{
				GLint versionMajor, versionMinor;
				glGetIntegerv(GL_MAJOR_VERSION, &versionMajor);
				glGetIntegerv(GL_MINOR_VERSION, &versionMinor);

				iVersionMajor = static_cast<INT>(versionMajor);
				iVersionMinor = static_cast<INT>(versionMinor);
			} else iVersionMinor = (versionString[2] - '0');
		}

		// something went wrong?
		if (iVersionMajor < 3)
		{
			iVersionMajor = 3;
			iVersionMinor = 0;
		}

		const INT iAttribIList[] =
		{
			WGL_CONTEXT_MAJOR_VERSION_ARB,	iVersionMajor,
			WGL_CONTEXT_MINOR_VERSION_ARB,	iVersionMinor,
			WGL_CONTEXT_FLAGS_ARB, WGL_CONTEXT_FORWARD_COMPATIBLE_BIT_ARB,
			0, 0
		};

		hRC2 = wglCreateContextAttribsARB(hDC, hRC1, iAttribIList);
		bShared = (hRC2 != NULL);
	}
	else
	{	// old way

		hRC2 = wglCreateContext(hDC);

		if (hRC2 != NULL)
			bShared = wglShareLists(hRC1, hRC2);
	}

	if (hRC2 == NULL)
	{
		DxEmuDebugLog(DxEmu, "$OpenGL Could not create context!");
		return FALSE;
	}

	if (bShared == FALSE)
		DxEmuDebugLog(DxEmu, "$OpenGL Could not share lists!"); // its not fatal error

	m_hDC = hDC;
	m_hRC = hRC2;
	::InterlockedIncrement(&s_contextGeneration);
	m_formatDescriptor = renderContext.m_formatDescriptor;

	return True;
}

Bool GLRenderContext::destroy()
{
	if (!unbind())
		return False;

	HGLRC hRC = m_hRC;
	if (hRC == NULL)
		return False;

	BOOL bDeleted = wglDeleteContext(hRC);
	if (bDeleted == FALSE)
	{
		DxEmuDebugLog(DxEmu, "Cannot delete context!");
		return False;
	}

	m_hRC = NULL;
	::InterlockedIncrement(&s_contextGeneration);
	return True;
}

Bool GLRenderContext::swapBuffers()
{
	HDC hDC = m_hDC;
	BOOL bResult = wglSwapBuffers(hDC); //wglSwapLayerBuffers(hDC, WGL_SWAP_MAIN_PLANE);
	
	return (bResult != FALSE);
}

Bool GLRenderContext::checkExtension(const Char* extension)
{
#if 0
	return (glbind_check_extension(extension) == GL_TRUE);
#else
	if (extension == NULL)
		return False;

	const Char* extensionsString = reinterpret_cast<const Char*>(glGetString(GL_EXTENSIONS));
	if (extensionsString == NULL)
		return False;

	const Char* extensionsStringExt = NULL;
	while (extensionsString[0] != '\0')
	{
		const Char* string = strstr(extensionsString, extension);
		if (string == NULL)
		{
			if (extensionsStringExt != NULL)
				return False; // already checked

			if (wglGetExtensionsStringARB == NULL)
				return False;

			extensionsStringExt = reinterpret_cast<const Char*>(wglGetExtensionsStringARB((m_hDC != NULL) ? m_hDC : wglGetCurrentDC()));

			if (extensionsStringExt == NULL)
				return False;

			extensionsString = extensionsStringExt;
			continue;
		}

		// check if its not part of another extension, with same prefix
		Int32u length = strlen(extension);
		if ((string[length] == ' ') || (string[length] == '\0'))
			return True; 

		// its part of another extension, so skip this
		extensionsString = string + length;
	}

	return False;
#endif
}

#endif // DDRAW_OPENGL