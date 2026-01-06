#pragma once

#include <ddraw/ddraw_common.hpp>

//////////////////////////////////////////////////////////////////////////

#if DDRAW_OPENGL

class GLRenderContext
{
public:
	struct FormatDescriptor
	{
		Bool compatibilityMode;
		Bool directRendering;
		Bool doubleBuffered;
		Int32u swapInterval;
		Bool stereoscopic;

		Int32u colorBufferDepth;
		Int32u colorBufferAlpha;
		Int32u depthBufferDepth;
		Int32u stencilBufferDepth;
		Int32u multisampleCount;
	};

public:

	GLRenderContext();
	~GLRenderContext();

	const FormatDescriptor& getFormatDescriptor() const;

	Bool isValid() const;
	Bool isBinded() const;
	static Bool isAnyBinded();

	Bool bind();
	Bool unbind();
	
	Bool create(HWND hWnd, HDC hDC, FormatDescriptor& formatDescriptor);
	Bool create(const GLRenderContext& renderContext);
	Bool destroy();

	Bool swapBuffers();

	Bool checkExtension(const Char* extension);

protected:

private:	
	HDC m_hDC;
	HGLRC m_hRC;
	FormatDescriptor m_formatDescriptor;
};

#endif // DDRAW_OPENGL
