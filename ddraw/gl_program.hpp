#pragma once

#include <ddraw/ddraw_common.hpp>

//////////////////////////////////////////////////////////////////////////

#if DDRAW_OPENGL

class GLShader;

class GLProgram
{
public:
	typedef Int32s LocationType;
	static const LocationType InvalidLocation = LocationType(-1);

	typedef Int32f Param1f;
	typedef Int32s Param1i;

	template<typename Type>
	union Param2d
	{
		struct
		{
			Type v1;
			Type v2;
		};
		Type v[2];
	};

	typedef Param2d<Int32f> Param2f;
	typedef Param2d<Int32s> Param2i;

	template<typename Type>
	union Param3d
	{
		struct
		{
			Type v1;
			Type v2;
			Type v3;
		};
		Type v[3];
	};

	typedef Param3d<Int32f> Param3f;
	typedef Param3d<Int32s> Param3i;

	template<typename Type>
	union Param4d
	{
		struct
		{
			Type v1;
			Type v2;
			Type v3;
			Type v4;
		};
		Type v[4];
	};

	typedef Param4d<Int32f> Param4f;
	typedef Param4d<Int32s> Param4i;

public:

	GLProgram();
	~GLProgram();

	Bool isValid() const;
	Bool isBinded() const;
	static Bool isAnyBinded();

	Bool attach(GLShader& shader);
	Bool link();

	Bool bind();
	Bool unbind();

	LocationType getUniformLocation(const Char* name);

	// 1D
	Bool getUniform1f(LocationType location, Int32u valueCount, Param1f* valueList);
	Bool setUniform1f(LocationType location, Int32u valueCount, const Param1f* valueList);

	Bool getUniform1i(LocationType location, Int32u valueCount, Param1i* valueList);
	Bool setUniform1i(LocationType location, Int32u valueCount, const Param1i* valueList);

	Bool getUniform1f(LocationType location, Param1f& value);
	Bool setUniform1f(LocationType location, const Param1f& value);

	Bool getUniform1i(LocationType location, Param1i& value);
	Bool setUniform1i(LocationType location, const Param1i& value);

	// 2D
	Bool getUniform2f(LocationType location, Int32u valueCount, Param2f* valueList);
	Bool setUniform2f(LocationType location, Int32u valueCount, const Param2f* valueList);

	Bool getUniform2i(LocationType location, Int32u valueCount, Param2i* valueList);
	Bool setUniform2i(LocationType location, Int32u valueCount, const Param2i* valueList);

	Bool getUniform2f(LocationType location, Param2f& value);
	Bool setUniform2f(LocationType location, const Param2f& value);

	Bool getUniform2i(LocationType location, Param2i& value);
	Bool setUniform2i(LocationType location, const Param2i& value);

	// 3D
	Bool getUniform3f(LocationType location, Int32u valueCount, Param3f* valueList);
	Bool setUniform3f(LocationType location, Int32u valueCount, const Param3f* valueList);

	Bool getUniform3i(LocationType location, Int32u valueCount, Param3i* valueList);
	Bool setUniform3i(LocationType location, Int32u valueCount, const Param3i* valueList);

	Bool getUniform3f(LocationType location, Param3f& value);
	Bool setUniform3f(LocationType location, const Param3f& value);

	Bool getUniform3i(LocationType location, Param3i& value);
	Bool setUniform3i(LocationType location, const Param3i& value);

	// 4D
	Bool getUniform4f(LocationType location, Int32u valueCount, Param4f* valueList);
	Bool setUniform4f(LocationType location, Int32u valueCount, const Param4f* valueList);

	Bool getUniform4i(LocationType location, Int32u valueCount, Param4i* valueList);
	Bool setUniform4i(LocationType location, Int32u valueCount, const Param4i* valueList);

	Bool getUniform4f(LocationType location, Param4f& value);
	Bool setUniform4f(LocationType location, const Param4f& value);

	Bool getUniform4i(LocationType location, Param4i& value);
	Bool setUniform4i(LocationType location, const Param4i& value);

protected:
	enum ValueType
	{
		ValueInteger,
		ValueFloat
	};

	static const Int32u ShaderCount = 2;
	typedef GLShader* ShaderList[ShaderCount];

	typedef Int32u ProgramHandle;
	static const ProgramHandle InvalidProgram = 0;

protected:
	ProgramHandle getHandle() const;

private:
	// Generic
	Bool getUniform(LocationType location, Int32u valueCount, Void* valueList, Int32u valueSize, ValueType valueType);
	Bool setUniform(LocationType location, Int32u valueCount, const Void* valueList, Int32u valueSize, ValueType valueType);

private:
	ProgramHandle m_programHandle;
	ShaderList m_shaderList;

};

#endif // DDRAW_OPENGL