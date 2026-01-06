#pragma once

#include <ddraw/ddraw_common.hpp>

//////////////////////////////////////////////////////////////////////////

#if DDRAW_OPENGL

class GLShader
{
public:
	enum ShaderType
	{
		ShaderVertex,
		ShaderFragment
	};

public:
	GLShader();
	~GLShader();

	Bool isValid() const;
	ShaderType getType() const;

	Bool loadFromString(const Char* string, ShaderType type);
	Bool loadFromFile(const Char* fileName, ShaderType type);

	Bool compile();

protected:
	typedef Int32u ShaderHandle;
	static const ShaderHandle InvalidShader = 0;

protected:
	ShaderHandle getHandle() const;

private:
	ShaderType m_shaderType;
	ShaderHandle m_shaderHandle;

	//////////////////////////////////////////////////////////////////////////

	friend class GLProgram;
};

#endif // DDRAW_OPENGL