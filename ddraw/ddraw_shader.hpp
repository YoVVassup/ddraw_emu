#pragma once

#include <ddraw/ddraw_common.hpp>

#if DDRAW_OPENGL
	#include <ddraw/gl_program.hpp>
	#include <ddraw/gl_shader.hpp>
#endif // DDRAW_OPENGL

//////////////////////////////////////////////////////////////////////////

class ShaderInfo
{
public:
	enum UniformName
	{
		UniformSrcFlags,
		UniformSrcTexture,
		UniformSrcPalette,
		UniformSrcColorKeyPackedLow,
		UniformSrcColorKeyPackedHigh,
		UniformSrcColorRange,
		UniformSrcColorScale,
		UniformSrcBorder,
		UniformSrcBorderSizes,

		UniformDestFlags,
		UniformDestTexture,
		UniformDestPalette,
		UniformDestColorKeyPackedLow,
		UniformDestColorKeyPackedHigh,
		UniformDestColorRange,
		UniformDestColorScale,
		UniformDestBorder,
		UniformDestBorderSizes,

		UniformFirst = UniformSrcFlags,
		UniformLast = UniformDestBorderSizes,
		UniformCount = (UniformLast + 1)
	};

public:

	const Char* getName() const;

#if DDRAW_OPENGL
	GLProgram* getGLProgram();
	GLProgram::LocationType getUniformLocation(UniformName name);
#endif // DDRAW_OPENGL

	Bool initialize(const Char* name, Int32u resourceId);
	Bool release();

private:
	static const Int32u MaxLocations = UniformCount;
	static const Char* UniformNameStrings[];

	struct LocationInfo
	{
		const Char* name;
	#if DDRAW_OPENGL
		GLProgram::LocationType location;
	#endif // DDRAW_OPENGL
	};

private:
	Char* name;
	LocationInfo locationList[MaxLocations];

#if DDRAW_OPENGL
	GLProgram* glProgramObject;
	GLShader* glVertexShaderObject;
	GLShader* glFragmentShaderObject;
#endif // DDRAW_OPENGL
};

//////////////////////////////////////////////////////////////////////////

class ShaderBank
{
public:
	enum EntryName
	{
		UnknownIndex = -1,

		SurfaceBlitShader,

		FirstIndex = SurfaceBlitShader,
		LastIndex = SurfaceBlitShader,
		EntryCount = (LastIndex + 1)
	};

	ShaderBank();
	~ShaderBank();

	Bool initialize();
	Bool release();

	Bool acquireAccess();
	Bool releaseAccess();

	ShaderInfo& getEntry(EntryName name);

	static ShaderBank& getInstance();

private:
	Bool initializeEntries();

private:
	Bool initialized;
	CRITICAL_SECTION csLockGuard;
#if DDRAW_OPENGL
	HGLRC glContext;
	Int32u glContextGeneration;
#endif
	ShaderInfo entryList[EntryCount];

	static ShaderBank instance;

};