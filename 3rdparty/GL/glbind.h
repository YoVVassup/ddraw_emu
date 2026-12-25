#pragma once

#include <windows.h>
#include <GL/gl.h>

//////////////////////////////////////////////////////////////////////////
// GLBind replacement: declares OpenGL and WGL extension entry points that
// ddraw uses. GL 1.1 functions are linked from opengl32; extension functions
// are loaded at runtime by glbind_init() in 3rdparty/glbind.cpp.

#ifndef GL_BGRA
#define GL_BGRA 0x80E1
#endif
#ifndef GL_BGR
#define GL_BGR 0x80E0
#endif
#ifndef GL_UNSIGNED_SHORT_5_6_5
#define GL_UNSIGNED_SHORT_5_6_5 0x8363
#endif
#ifndef GL_CLAMP_TO_EDGE
#define GL_CLAMP_TO_EDGE 0x812F
#endif
#ifndef GL_ALPHA8
#define GL_ALPHA8 0x803C
#endif
#ifndef GL_RGB5_A1
#define GL_RGB5_A1 0x8057
#endif
#ifndef GL_RGB8
#define GL_RGB8 0x8051
#endif
#ifndef GL_RGBA8
#define GL_RGBA8 0x8058
#endif
#ifndef GL_UNSIGNED_SHORT_1_5_5_5_REV
#define GL_UNSIGNED_SHORT_1_5_5_5_REV 0x8366
#endif
#ifndef GL_GENERATE_MIPMAP
#define GL_GENERATE_MIPMAP 0x8191
#endif
#ifndef GL_TEXTURE_MAX_ANISOTROPY_EXT
#define GL_TEXTURE_MAX_ANISOTROPY_EXT 0x84FE
#endif
#ifndef GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT
#define GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT 0x84FF
#endif
#ifndef GL_TEXTURE_PRIORITY
#define GL_TEXTURE_PRIORITY 0x8066
#endif
#ifndef GL_MAJOR_VERSION
#define GL_MAJOR_VERSION 0x821B
#endif
#ifndef GL_MINOR_VERSION
#define GL_MINOR_VERSION 0x821C
#endif
#ifndef GL_TEXTURE_FREE_MEMORY_ATI
#define GL_TEXTURE_FREE_MEMORY_ATI 0x87FC
#endif
#ifndef GL_RENDERBUFFER_FREE_MEMORY_ATI
#define GL_RENDERBUFFER_FREE_MEMORY_ATI 0x87FD
#endif
#ifndef GL_VBO_FREE_MEMORY_ATI
#define GL_VBO_FREE_MEMORY_ATI 0x87FB
#endif
#ifndef GL_GPU_MEM_INFO_CURRENT_AVAILABLE_MEM_NVX
#define GL_GPU_MEM_INFO_CURRENT_AVAILABLE_MEM_NVX 0x9049
#endif
#ifndef GL_GPU_MEM_INFO_TOTAL_AVAILABLE_MEM_NVX
#define GL_GPU_MEM_INFO_TOTAL_AVAILABLE_MEM_NVX 0x9048
#endif
#ifndef GL_OBJECT_COMPILE_STATUS_ARB
#define GL_OBJECT_COMPILE_STATUS_ARB 0x8B81
#endif
#ifndef GL_OBJECT_INFO_LOG_LENGTH_ARB
#define GL_OBJECT_INFO_LOG_LENGTH_ARB 0x8B84
#endif
#ifndef GL_VERTEX_SHADER_ARB
#define GL_VERTEX_SHADER_ARB 0x8B31
#endif
#ifndef GL_FRAGMENT_SHADER_ARB
#define GL_FRAGMENT_SHADER_ARB 0x8B30
#endif
#ifndef GL_PROGRAM_OBJECT_ARB
#define GL_PROGRAM_OBJECT_ARB 0x8B40
#endif
#ifndef GL_PIXEL_PACK_BUFFER_ARB
#define GL_PIXEL_PACK_BUFFER_ARB 0x88EB
#endif
#ifndef GL_PIXEL_UNPACK_BUFFER_ARB
#define GL_PIXEL_UNPACK_BUFFER_ARB 0x88EC
#endif
#ifndef GL_STREAM_DRAW
#define GL_STREAM_DRAW 0x88E0
#endif
#ifndef GL_STREAM_READ
#define GL_STREAM_READ 0x88E1
#endif
#ifndef GL_STREAM_DRAW_ARB
#define GL_STREAM_DRAW_ARB 0x88E0
#endif
#ifndef GL_STREAM_READ_ARB
#define GL_STREAM_READ_ARB 0x88E1
#endif
#ifndef GL_READ_ONLY
#define GL_READ_ONLY 0x88B8
#endif
#ifndef GL_WRITE_ONLY
#define GL_WRITE_ONLY 0x88B9
#endif
#ifndef GL_READ_ONLY_ARB
#define GL_READ_ONLY_ARB 0x88B8
#endif
#ifndef GL_WRITE_ONLY_ARB
#define GL_WRITE_ONLY_ARB 0x88B9
#endif
#ifndef GL_READ_WRITE_ARB
#define GL_READ_WRITE_ARB 0x88BA
#endif
#ifndef GL_FRAMEBUFFER_EXT
#define GL_FRAMEBUFFER_EXT 0x8D40
#endif
#ifndef GL_READ_FRAMEBUFFER_EXT
#define GL_READ_FRAMEBUFFER_EXT 0x8CA8
#endif
#ifndef GL_DRAW_FRAMEBUFFER_EXT
#define GL_DRAW_FRAMEBUFFER_EXT 0x8CA9
#endif
#ifndef GL_RENDERBUFFER_EXT
#define GL_RENDERBUFFER_EXT 0x8D41
#endif
#ifndef GL_COLOR_ATTACHMENT0_EXT
#define GL_COLOR_ATTACHMENT0_EXT 0x8CE0
#endif
#ifndef GL_DEPTH_ATTACHMENT_EXT
#define GL_DEPTH_ATTACHMENT_EXT 0x8D00
#endif
#ifndef GL_DEPTH_COMPONENT16
#define GL_DEPTH_COMPONENT16 0x81A5
#endif
#ifndef GL_DEPTH_COMPONENT24
#define GL_DEPTH_COMPONENT24 0x81A6
#endif
#ifndef GL_DEPTH_COMPONENT32
#define GL_DEPTH_COMPONENT32 0x81A7
#endif
#ifndef GL_FRAMEBUFFER_COMPLETE_EXT
#define GL_FRAMEBUFFER_COMPLETE_EXT 0x8CD5
#endif
#ifndef GL_TEXTURE0_ARB
#define GL_TEXTURE0_ARB 0x84C0
#endif
#ifndef GL_TEXTURE1_ARB
#define GL_TEXTURE1_ARB 0x84C1
#endif
#ifndef GL_TEXTURE2_ARB
#define GL_TEXTURE2_ARB 0x84C2
#endif
#ifndef GL_TEXTURE3_ARB
#define GL_TEXTURE3_ARB 0x84C3
#endif
#ifndef GL_STENCIL_TEST
#define GL_STENCIL_TEST 0x0B90
#endif
#ifndef GL_PACK_ROW_LENGTH
#define GL_PACK_ROW_LENGTH 0x0D02
#endif
#ifndef GL_UNPACK_ROW_LENGTH
#define GL_UNPACK_ROW_LENGTH 0x0CF2
#endif
#ifndef GL_UNPACK_SKIP_ROWS
#define GL_UNPACK_SKIP_ROWS 0x0CF3
#endif
#ifndef GL_UNPACK_SKIP_PIXELS
#define GL_UNPACK_SKIP_PIXELS 0x0CF4
#endif

typedef char GLcharARB;
typedef unsigned int GLhandleARB;
typedef char GLchar;

//////////////////////////////////////////////////////////////////////////
// WGL extensions

#define WGL_DRAW_TO_WINDOW_ARB 0x2001
#define WGL_DRAW_TO_BITMAP_ARB 0x2002
#define WGL_ACCELERATION_ARB 0x2003
#define WGL_SWAP_METHOD_ARB 0x2007
#define WGL_SUPPORT_OPENGL_ARB 0x2010
#define WGL_DOUBLE_BUFFER_ARB 0x2011
#define WGL_STEREO_ARB 0x2012
#define WGL_PIXEL_TYPE_ARB 0x2013
#define WGL_COLOR_BITS_ARB 0x2014
#define WGL_ALPHA_BITS_ARB 0x2015
#define WGL_DEPTH_BITS_ARB 0x2022
#define WGL_STENCIL_BITS_ARB 0x2023
#define WGL_NO_ACCELERATION_ARB 0x2025
#define WGL_FULL_ACCELERATION_ARB 0x2027
#define WGL_SWAP_EXCHANGE_ARB 0x2028
#define WGL_TYPE_RGBA_ARB 0x202B
#define WGL_SAMPLE_BUFFERS_ARB 0x2041
#define WGL_SAMPLES_ARB 0x2042
#define WGL_CONTEXT_MAJOR_VERSION_ARB 0x2091
#define WGL_CONTEXT_MINOR_VERSION_ARB 0x2092
#define WGL_CONTEXT_FLAGS_ARB 0x2094
#define WGL_CONTEXT_FORWARD_COMPATIBLE_BIT_ARB 0x0002
#define WGL_GPU_RAM_AMD 0x21A3

typedef ptrdiff_t GLsizeiptrARB;

extern "C" {
	// Standard WGL entry points (wglCreateContext, wglMakeCurrent, ...) are
	// declared by <windows.h> (wingdi.h). wglSwapBuffers is missing in some SDKs.
	BOOL WINAPI wglSwapBuffers(HDC hDC);

	extern BOOL (WINAPI *wglChoosePixelFormatARB)(HDC hdc, const int* piAttribIList, const FLOAT* pfAttribFList, UINT nMaxFormats, int* piFormats, UINT* nNumFormats);
	extern BOOL (WINAPI *wglGetPixelFormatAttribivARB)(HDC hdc, int iPixelFormat, int iLayerPlane, UINT nAttributes, const int* piAttributes, int* piValues);
	extern HGLRC (WINAPI *wglCreateContextAttribsARB)(HDC hDC, HGLRC hShareContext, const int* attribList);
	extern const char* (WINAPI *wglGetExtensionsStringARB)(HDC hdc);
	extern BOOL (WINAPI *wglSwapIntervalEXT)(int interval);
	extern int (WINAPI *wglGetSwapIntervalEXT)(void);

	typedef UINT (WINAPI *PFNWGLGETGPUIDSAMDPROC)(UINT maxCount, UINT* ids);
	typedef INT (WINAPI *PFNWGLGETGPUINFOAMDPROC)(UINT id, INT property, GLenum dataType, UINT size, VOID* data);
	typedef UINT (WINAPI *PFNWGLGETCONTEXTGPUIDAMDPROC)(HGLRC hCtx);
	extern PFNWGLGETGPUIDSAMDPROC wglGetGPUIDsAMD;
	extern PFNWGLGETGPUINFOAMDPROC wglGetGPUInfoAMD;
	extern PFNWGLGETCONTEXTGPUIDAMDPROC wglGetContextGPUIDAMD;

	// GLBind helper: like ChoosePixelFormat, but accepts a descriptor pointer
	BOOL WINAPI wglChoosePixelFormat(HDC hDC, const PIXELFORMATDESCRIPTOR* pixelFormatDescriptor);
	BOOL WINAPI wglSetPixelFormat(HDC hDC, int iPixelFormat, const PIXELFORMATDESCRIPTOR* pixelFormatDescriptor);

	//////////////////////////////////////////////////////////////////////////
	// OpenGL ARB/EXT extensions (loaded dynamically)

	extern GLhandleARB (APIENTRY *glCreateShaderObjectARB)(GLenum shaderType);
	extern GLhandleARB (APIENTRY *glCreateProgramObjectARB)(void);
	extern void (APIENTRY *glAttachObjectARB)(GLhandleARB containerObj, GLhandleARB obj);
	extern void (APIENTRY *glDetachObjectARB)(GLhandleARB containerObj, GLhandleARB attachedObj);
	extern void (APIENTRY *glDeleteObjectARB)(GLhandleARB obj);
	extern void (APIENTRY *glShaderSourceARB)(GLhandleARB shaderObj, GLsizei count, const GLcharARB* const* string, const GLint* length);
	extern void (APIENTRY *glCompileShaderARB)(GLhandleARB shaderObj);
	extern void (APIENTRY *glLinkProgramARB)(GLhandleARB programObj);
	extern void (APIENTRY *glUseProgramObjectARB)(GLhandleARB programObj);
	extern void (APIENTRY *glGetObjectParameterivARB)(GLhandleARB obj, GLenum pname, GLint* params);
	extern void (APIENTRY *glGetInfoLogARB)(GLhandleARB obj, GLsizei maxLength, GLsizei* length, GLcharARB* infoLog);
	extern GLhandleARB (APIENTRY *glGetHandleARB)(GLenum pname);
	extern GLint (APIENTRY *glGetUniformLocationARB)(GLhandleARB programObj, const GLcharARB* name);
	extern void (APIENTRY *glGetUniformfvARB)(GLhandleARB programObj, GLint location, GLfloat* params);
	extern void (APIENTRY *glGetUniformivARB)(GLhandleARB programObj, GLint location, GLint* params);
	extern void (APIENTRY *glUniform1fvARB)(GLint location, GLsizei count, const GLfloat* value);
	extern void (APIENTRY *glUniform1ivARB)(GLint location, GLsizei count, const GLint* value);
	extern void (APIENTRY *glUniform2fvARB)(GLint location, GLsizei count, const GLfloat* value);
	extern void (APIENTRY *glUniform2ivARB)(GLint location, GLsizei count, const GLint* value);
	extern void (APIENTRY *glUniform3fvARB)(GLint location, GLsizei count, const GLfloat* value);
	extern void (APIENTRY *glUniform3ivARB)(GLint location, GLsizei count, const GLint* value);
	extern void (APIENTRY *glUniform4fvARB)(GLint location, GLsizei count, const GLfloat* value);
	extern void (APIENTRY *glUniform4ivARB)(GLint location, GLsizei count, const GLint* value);

	extern void (APIENTRY *glActiveTextureARB)(GLenum texture);
	extern void (APIENTRY *glClientActiveTextureARB)(GLenum texture);
	extern void (APIENTRY *glGenBuffersARB)(GLsizei n, GLuint* buffers);
	extern void (APIENTRY *glBindBufferARB)(GLenum target, GLuint buffer);
	extern void (APIENTRY *glBufferDataARB)(GLenum target, GLsizeiptrARB size, const void* data, GLenum usage);
	extern void* (APIENTRY *glMapBufferARB)(GLenum target, GLenum access);
	extern GLboolean (APIENTRY *glUnmapBufferARB)(GLenum target);
	extern void (APIENTRY *glDeleteBuffers)(GLsizei n, const GLuint* buffers);

	extern void (APIENTRY *glGenFramebuffersEXT)(GLsizei n, GLuint* framebuffers);
	extern void (APIENTRY *glBindFramebufferEXT)(GLenum target, GLuint framebuffer);
	extern void (APIENTRY *glDeleteFramebuffersEXT)(GLsizei n, const GLuint* framebuffers);
	extern GLenum (APIENTRY *glCheckFramebufferStatusEXT)(GLenum target);
	extern void (APIENTRY *glFramebufferTexture2DEXT)(GLenum target, GLenum attachment, GLenum textarget, GLuint texture, GLint level);
	extern void (APIENTRY *glFramebufferRenderbufferEXT)(GLenum target, GLenum attachment, GLenum renderbuffertarget, GLuint renderbuffer);

	extern void (APIENTRY *glGenRenderbuffersEXT)(GLsizei n, GLuint* renderbuffers);
	extern void (APIENTRY *glBindRenderbufferEXT)(GLenum target, GLuint renderbuffer);
	extern void (APIENTRY *glDeleteRenderbuffersEXT)(GLsizei n, const GLuint* renderbuffers);
	extern void (APIENTRY *glRenderbufferStorageEXT)(GLenum target, GLenum internalformat, GLsizei width, GLsizei height);

	extern void (APIENTRY *glBlitFramebufferEXT)(GLint srcX0, GLint srcY0, GLint srcX1, GLint srcY1, GLint dstX0, GLint dstY0, GLint dstX1, GLint dstY1, GLbitfield mask, GLenum filter);
}

//////////////////////////////////////////////////////////////////////////
// GLBind API

#define GLBIND_VERSION_ALL 0
#define GLBIND_VENDOR_ALL 0
#define GLBIND_OPTION_CREATE_CONTEXT 0x01
#define GLBIND_OPTION_DRIVER_OPENGL 0x02

typedef void (*GLBindPrintCallback)(const char* message);

void glbind_set_callback(GLBindPrintCallback callback);
// Returns 0 on success, non-zero if the temporary WGL context or a required OpenGL extension is unavailable.
int glbind_init(const char* libraryPath, int version, int vendor, int options);
int glbind_check_extension(const char* extension);
