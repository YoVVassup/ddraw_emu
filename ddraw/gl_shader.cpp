#include <ddraw/gl_shader.hpp>

#if DDRAW_OPENGL

//////////////////////////////////////////////////////////////////////////

static const GLenum EnumToShaderType[] =
{
	GL_VERTEX_SHADER_ARB, GL_FRAGMENT_SHADER_ARB
};

//////////////////////////////////////////////////////////////////////////

GLShader::GLShader()
{
	m_shaderHandle = InvalidShader;
	m_shaderType = ShaderVertex;
}

GLShader::~GLShader()
{
	GLhandleARB shaderHandle = static_cast<GLhandleARB>(m_shaderHandle);
	if (shaderHandle == InvalidShader)
		return;

	glDeleteObjectARB(shaderHandle);

	GLenum error = glGetError();
	if (error != GL_NO_ERROR)
		DxEmuDebugLog(DxEmu, "Cannot delete shader (%d)!", m_shaderHandle);
}

Bool GLShader::isValid() const
{
	return (m_shaderHandle != InvalidShader);
}

GLShader::ShaderHandle GLShader::getHandle() const
{
	return m_shaderHandle;
}

GLShader::ShaderType GLShader::getType() const
{
	return m_shaderType;
}

Bool GLShader::compile()
{
	if (!isValid())
		return False;

	GLhandleARB shaderHandle = static_cast<GLhandleARB>(m_shaderHandle);

	glCompileShaderARB(shaderHandle);
	GLenum error = glGetError();

	GLint compiled = GL_FALSE;
	glGetObjectParameterivARB(shaderHandle, GL_OBJECT_COMPILE_STATUS_ARB, &compiled);

	if ((error != GL_NO_ERROR) || (compiled == GL_FALSE))
	{
		DxEmuDebugLog(DxEmu, "Cannot compile shader!");

		GLint messageLength = 0;
		glGetObjectParameterivARB(shaderHandle, GL_OBJECT_INFO_LOG_LENGTH_ARB, &messageLength);

		if (messageLength > 0)
		{
			GLcharARB* messageBuffer = new GLcharARB[messageLength + 2];

			glGetInfoLogARB(shaderHandle, messageLength, &messageLength, messageBuffer);

			messageBuffer[messageLength + 0] = '\n'; // new line
			messageBuffer[messageLength + 1] = '\0'; // cstring

			DxEmuDebugLog(DxEmu, "Shader status: %s", static_cast<Char*>(messageBuffer));

			delete[] messageBuffer;
		} else DxEmuDebugLog(DxEmu, "Cannot obtain the error message!");

		return False;
	}

	return True;
}

Bool GLShader::loadFromString(const Char* string, ShaderType type)
{
	if ((isValid()) || (string == NULL))
		return False;

	GLenum shaderType = EnumToShaderType[type];
	GLhandleARB shaderHandle = glCreateShaderObjectARB(shaderType);

	GLenum error = glGetError();
	if ((error != GL_NO_ERROR) || (shaderHandle == 0))
		return False;

	const GLcharARB* source = static_cast<const GLcharARB*>(string);
	GLint length = static_cast<GLint>(Utils::stringLength(string));

	glShaderSourceARB(shaderHandle, 1, &source, &length);
	error = glGetError();
	if (error != GL_NO_ERROR)
	{
		glDeleteObjectARB(shaderHandle);
		return False;
	}

	m_shaderType = type;
	m_shaderHandle = static_cast<Int32u>(shaderHandle);
	return True;
}

Bool GLShader::loadFromFile(const Char* fileName, ShaderType type)
{
	if ((isValid()) || (fileName == NULL))
		return False;

	FILE* inputFile = fopen(fileName, "r");
	if (inputFile == NULL)
		return False;

	fseek(inputFile, 0, SEEK_END);
	Int32u fileSize = ftell(inputFile);
	fseek(inputFile, 0, SEEK_SET);

	Char* buffer = new Char[fileSize + 1];
	fread(buffer, fileSize, 1, inputFile);
	fclose(inputFile);

	buffer[fileSize] = '\0';

	Bool result = loadFromString(buffer, type);

	delete[] buffer;
	return result;
}

#endif // DDRAW_OPENGL