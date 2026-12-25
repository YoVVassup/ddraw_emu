#include <ddraw/gl_program.hpp>
#include <ddraw/gl_shader.hpp>

//////////////////////////////////////////////////////////////////////////

#if DDRAW_OPENGL

GLProgram::GLProgram()
{
	m_programHandle = InvalidProgram;

	for (Int32u i = 0; i < ShaderCount; i++)
		m_shaderList[i] = NULL;
}

GLProgram::~GLProgram()
{
	GLhandleARB programHandle = static_cast<GLhandleARB>(m_programHandle);
	if (programHandle == InvalidProgram)
		return;

	for (Int32u i = 0; i < ShaderCount; i++)
	{
		if (m_shaderList[i] == NULL)
			continue;

		GLhandleARB shaderHandle = static_cast<GLhandleARB>(m_shaderList[i]->getHandle());

		glDetachObjectARB(programHandle, shaderHandle); // TODO: Is it okay?
		m_shaderList[i] = NULL; 
	}

	glDeleteObjectARB(programHandle);

	GLenum error = glGetError();
	if (error != GL_NO_ERROR)
	{
		DxEmuDebugLog(DxEmu, "Cannot delete program!");
	}

}

Bool GLProgram::isValid() const
{
	return (m_programHandle != InvalidProgram);
}

Bool GLProgram::isBinded() const
{
	if (!isValid())
		return False;

	GLhandleARB programHandle = static_cast<GLhandleARB>(m_programHandle);
	return (glGetHandleARB(GL_PROGRAM_OBJECT_ARB) == programHandle);
}

Bool GLProgram::isAnyBinded()
{
	return (glGetHandleARB(GL_PROGRAM_OBJECT_ARB) != static_cast<GLhandleARB>(InvalidProgram));
}

GLProgram::ProgramHandle GLProgram::getHandle() const
{
	return m_programHandle;
}

Bool GLProgram::attach(GLShader& shader)
{
	if (m_programHandle == InvalidProgram)
	{
		GLhandleARB programHandle = glCreateProgramObjectARB();

		GLenum error = glGetError();
		if ((error != GL_NO_ERROR) || (programHandle == 0))
		{
			DxEmuDebugLog(DxEmu, "Cannot create program!");
			return False;
		} else m_programHandle = static_cast<ProgramHandle>(programHandle);
	}

	GLhandleARB programHandle = static_cast<GLhandleARB>(m_programHandle);

	GLShader** shaderPlaceholder = &m_shaderList[shader.getType()];
	if (*shaderPlaceholder != NULL)
	{
		DxEmuDebugLog(DxEmu, "Trying to re-attach shader!");
		return (*shaderPlaceholder == &shader);
	} else *shaderPlaceholder = &shader;

	GLhandleARB shaderHandle = static_cast<GLhandleARB>((*shaderPlaceholder)->getHandle());

	glAttachObjectARB(programHandle, shaderHandle);

	GLenum error = glGetError();
	if (error != GL_NO_ERROR)
		DxEmuDebugLog(DxEmu, "Cannot attach shader(%d)!", shaderHandle);

	return True;
}

Bool GLProgram::link()
{
	if (!isValid())
		return False;

	GLhandleARB programHandle = static_cast<GLhandleARB>(m_programHandle);

	glLinkProgramARB(programHandle);

	GLenum error = glGetError();
	if (error != GL_NO_ERROR)
		return False;

	return True;
}

Bool GLProgram::bind()
{
	if (!isValid())
		return False;

	GLhandleARB programHandle = static_cast<GLhandleARB>(m_programHandle);

	glUseProgramObjectARB(programHandle);

	GLenum error = glGetError();
	if (error != GL_NO_ERROR)
		return False;

	return True;
}

Bool GLProgram::unbind()
{
	if (!isValid())
		return False;

	glUseProgramObjectARB(InvalidProgram);

	GLenum error = glGetError();
	if (error != GL_NO_ERROR)
		return False;

	return True;
}

GLProgram::LocationType GLProgram::getUniformLocation(const Char* name)
{
	if ((!isValid()) || (name == NULL))
		return InvalidLocation;

	GLint location = glGetUniformLocationARB(static_cast<GLhandleARB>(m_programHandle), static_cast<const GLcharARB*>(name));

	GLenum error = glGetError();
	if (error != GL_NO_ERROR)
		return InvalidLocation;

	return location;
}

Bool GLProgram::getUniform(LocationType location, Int32u valueCount, Void* valueList, Int32u valueSize, ValueType valueType)
{
	if (location == InvalidLocation)
		return False;

	GLhandleARB programHandle = static_cast<GLhandleARB>(m_programHandle);

	switch (valueType)
	{
		case ValueInteger:
		{
			glGetUniformivARB(programHandle, location, static_cast<GLint*>(valueList));
			break;
		}
		case ValueFloat:
		{
			glGetUniformfvARB(programHandle, location, static_cast<GLfloat*>(valueList));
			break;
		}
	}

	GLenum error = glGetError();
	if (error != GL_NO_ERROR)
		return False;

	return True;
}

Bool GLProgram::setUniform(LocationType location, Int32u valueCount, const Void* valueList, Int32u valueSize, ValueType valueType)
{
	if (location == InvalidLocation)
		return False;

	switch (valueSize)
	{
		case 1:
		{
			switch (valueType)
			{
				case ValueInteger:
				{
					glUniform1ivARB(location, static_cast<GLint>(valueCount), 
						static_cast<const GLint*>(valueList));
					break;
				}
				case ValueFloat:
				{
					glUniform1fvARB(location, static_cast<GLint>(valueCount), 
						static_cast<const GLfloat*>(valueList));
					break;
				}
			}

			break;
		}
		case 2:
		{
			switch (valueType)
			{
				case ValueInteger:
				{
					glUniform2ivARB(location, static_cast<GLint>(valueCount), 
						static_cast<const GLint*>(valueList));
					break;
				}
				case ValueFloat:
				{
					glUniform2fvARB(location, static_cast<GLint>(valueCount), 
						static_cast<const GLfloat*>(valueList));
					break;
				}
			}

			break;
		}
		case 3:
		{
			switch (valueType)
			{
				case ValueInteger:
				{
					glUniform3ivARB(location, static_cast<GLint>(valueCount), 
						static_cast<const GLint*>(valueList));
					break;
				}
				case ValueFloat:
				{
					glUniform3fvARB(location, static_cast<GLint>(valueCount), 
						static_cast<const GLfloat*>(valueList));
					break;
				}
			}

			break;
		}
		case 4:
		{
			switch (valueType)
			{
				case ValueInteger:
				{
					glUniform4ivARB(location, static_cast<GLint>(valueCount), 
						static_cast<const GLint*>(valueList));
					break;
				}
				case ValueFloat:
				{
					glUniform4fvARB(location, static_cast<GLint>(valueCount), 
						static_cast<const GLfloat*>(valueList));
					break;
				}
			}

			break;
		}
		default:
		{
			return False;
		}
	}

	GLenum error = glGetError();
	if (error != GL_NO_ERROR)
		return False;

	return True;
}

//////////////////////////////////////////////////////////////////////////
// START OF 1D VERSION
//////////////////////////////////////////////////////////////////////////

Bool GLProgram::getUniform1f(LocationType location, Int32u valueCount, Param1f* valueList)
{
	return getUniform(location, valueCount, valueList, 1, ValueFloat);
}

Bool GLProgram::setUniform1f(LocationType location, Int32u valueCount, const Param1f* valueList)
{
	return setUniform(location, valueCount, valueList, 1, ValueFloat);
}

Bool GLProgram::getUniform1i(LocationType location, Int32u valueCount, Param1i* valueList)
{
	return getUniform(location, valueCount, valueList, 1, ValueInteger);
}

Bool GLProgram::setUniform1i(LocationType location, Int32u valueCount, const Param1i* valueList)
{
	return setUniform(location, valueCount, valueList, 1, ValueInteger);
}

Bool GLProgram::getUniform1f(LocationType location, Param1f& value)
{
	return getUniform(location, 1, &value, 1, ValueFloat);
}

Bool GLProgram::setUniform1f(LocationType location, const Param1f& value)
{
	return setUniform(location, 1, &value, 1, ValueFloat);
}

Bool GLProgram::getUniform1i(LocationType location, Param1i& value)
{
	return getUniform(location, 1, &value, 1, ValueInteger);
}

Bool GLProgram::setUniform1i(LocationType location, const Param1i& value)
{
	return setUniform(location, 1, &value, 1, ValueInteger);
}

//////////////////////////////////////////////////////////////////////////
// START OF 2D VERSION
//////////////////////////////////////////////////////////////////////////

Bool GLProgram::getUniform2f(LocationType location, Int32u valueCount, Param2f* valueList)
{
	return getUniform(location, valueCount, valueList->v, 2, ValueFloat);
}

Bool GLProgram::setUniform2f(LocationType location, Int32u valueCount, const Param2f* valueList)
{
	return setUniform(location, valueCount, valueList->v, 2, ValueFloat);
}

Bool GLProgram::getUniform2i(LocationType location, Int32u valueCount, Param2i* valueList)
{
	return getUniform(location, valueCount, valueList->v, 2, ValueInteger);
}

Bool GLProgram::setUniform2i(LocationType location, Int32u valueCount, const Param2i* valueList)
{
	return setUniform(location, valueCount, valueList->v, 2, ValueInteger);
}

Bool GLProgram::getUniform2f(LocationType location, Param2f& value)
{
	return getUniform(location, 1, value.v, 2, ValueFloat);
}

Bool GLProgram::setUniform2f(LocationType location, const Param2f& value)
{
	return setUniform(location, 1, value.v, 2, ValueFloat);
}

Bool GLProgram::getUniform2i(LocationType location, Param2i& value)
{
	return getUniform(location, 1, value.v, 2, ValueInteger);
}

Bool GLProgram::setUniform2i(LocationType location, const Param2i& value)
{
	return setUniform(location, 1, value.v, 2, ValueInteger);
}

//////////////////////////////////////////////////////////////////////////
// START OF 3D VERSION
//////////////////////////////////////////////////////////////////////////

Bool GLProgram::getUniform3f(LocationType location, Int32u valueCount, Param3f* valueList)
{
	return getUniform(location, valueCount, valueList->v, 3, ValueFloat);
}

Bool GLProgram::setUniform3f(LocationType location, Int32u valueCount, const Param3f* valueList)
{
	return setUniform(location, valueCount, valueList->v, 3, ValueFloat);
}

Bool GLProgram::getUniform3i(LocationType location, Int32u valueCount, Param3i* valueList)
{
	return getUniform(location, valueCount, valueList->v, 3, ValueInteger);
}

Bool GLProgram::setUniform3i(LocationType location, Int32u valueCount, const Param3i* valueList)
{
	return setUniform(location, valueCount, valueList->v, 3, ValueInteger);
}

Bool GLProgram::getUniform3f(LocationType location, Param3f& value)
{
	return getUniform(location, 1, value.v, 3, ValueFloat);
}

Bool GLProgram::setUniform3f(LocationType location, const Param3f& value)
{
	return setUniform(location, 1, value.v, 3, ValueFloat);
}

Bool GLProgram::getUniform3i(LocationType location, Param3i& value)
{
	return getUniform(location, 1, value.v, 3, ValueInteger);
}

Bool GLProgram::setUniform3i(LocationType location, const Param3i& value)
{
	return setUniform(location, 1, value.v, 3, ValueInteger);
}

//////////////////////////////////////////////////////////////////////////
// START OF 4D VERSION
//////////////////////////////////////////////////////////////////////////

Bool GLProgram::getUniform4f(LocationType location, Int32u valueCount, Param4f* valueList)
{
	return getUniform(location, valueCount, valueList->v, 4, ValueFloat);
}

Bool GLProgram::setUniform4f(LocationType location, Int32u valueCount, const Param4f* valueList)
{
	return setUniform(location, valueCount, valueList->v, 4, ValueFloat);
}

Bool GLProgram::getUniform4i(LocationType location, Int32u valueCount, Param4i* valueList)
{
	return getUniform(location, valueCount, valueList->v, 4, ValueInteger);
}

Bool GLProgram::setUniform4i(LocationType location, Int32u valueCount, const Param4i* valueList)
{
	return setUniform(location, valueCount, valueList->v, 4, ValueInteger);
}

Bool GLProgram::getUniform4f(LocationType location, Param4f& value)
{
	return getUniform(location, 1, value.v, 4, ValueFloat);
}

Bool GLProgram::setUniform4f(LocationType location, const Param4f& value)
{
	return setUniform(location, 1, value.v, 4, ValueFloat);
}

Bool GLProgram::getUniform4i(LocationType location, Param4i& value)
{
	return getUniform(location, 1, value.v, 4, ValueInteger);
}

Bool GLProgram::setUniform4i(LocationType location, const Param4i& value)
{
	return setUniform(location, 1, value.v, 4, ValueInteger);
}

#endif // DDRAW_OPENGL