#include <ddraw/ddraw_shader.hpp>
#if DDRAW_OPENGL
	#include <ddraw/gl_render_context.hpp>
#endif // DDRAW_OPENGL

#include "resource.h"

//////////////////////////////////////////////////////////////////////////

const Char* ShaderInfo::UniformNameStrings[MaxLocations] =
{
	"SrcFlags",
	"SrcTexture",
	"SrcPalette",
	"SrcColorKeyPackedLow",
	"SrcColorKeyPackedHigh",
	"SrcColorRange",
	"SrcColorScale",
	"SrcBorder",
	"SrcBorderSizes",

	"DestFlags",
	"DestTexture",
	"DestPalette",
	"DestColorKeyPackedLow",
	"DestColorKeyPackedHigh",
	"DestColorRange",
	"DestColorScale",
	"DestBorder",
	"DestBorderSizes"
};

Bool ShaderInfo::initialize(const Char* name, Int32u resourceId)
{
#if DDRAW_OPENGL

	Utils::eraseMemory(this, sizeof(*this));

	Int32u nameLength = Utils::stringLength(name) + 1;
	this->name = new Char[nameLength];
	Utils::copyMemory(this->name, name, nameLength * sizeof(Char));

	GLProgram* programObject = new GLProgram;
	this->glProgramObject = programObject;

	Char fullPath[1024];
	Int32s baseLength = sprintf_s(fullPath, sizeof(fullPath), "%s%s", DXEMU_PATH_DDRAW_SHADER, name);
	
	static const Char* fileExtList[] = {".vert", ".frag"};
	static const GLShader::ShaderType shaderTypeList[] = {GLShader::ShaderVertex, GLShader::ShaderFragment};
	
	GLShader** shaderObjectList[] = {&this->glVertexShaderObject, &this->glFragmentShaderObject};
	
	for (Int32u i = 0; i < GetArrayLength(shaderObjectList); i++)
	{
		strcpy_s((fullPath + baseLength), (sizeof(fullPath) - baseLength), fileExtList[i]);

		DDrawDebugLog("Loading shader \"%s\"", fullPath);
		GLShader* shaderObject = new GLShader;
		*(shaderObjectList[i]) = shaderObject;

		Bool shaderLoaded;
		DDrawDebugLog("Loading shader from resources...");

		Char shaderBuffer[4096];
		Int32s shaderSize = Utils::loadResource(MAKEINTRESOURCE(resourceId + i), shaderBuffer, sizeof(shaderBuffer));

		if ((shaderSize <= 0) || (shaderSize >= (Int32s)sizeof(shaderBuffer)))
		{
			DDrawErrorLog("Unable to load shader %s%s from resources!", name, fileExtList[i]);
			return False;
		}

		DxEmu::ensureOutputDirectories();
		FILE* outputFile = fopen(fullPath, "w");
		if (outputFile == NULL)
		{
			DDrawErrorLog("Unable to create shader file %s!", fullPath);
		}
		else
		{
			const size_t written = fwrite(shaderBuffer, 1, static_cast<size_t>(shaderSize), outputFile);
			const int closeResult = fclose(outputFile);
			if ((written != static_cast<size_t>(shaderSize)) || (closeResult != 0))
				DDrawErrorLog("Unable to write shader file %s!", fullPath);
		}

		shaderBuffer[shaderSize] = '\0';
		shaderLoaded = shaderObject->loadFromString(shaderBuffer, shaderTypeList[i]);

		if (!shaderLoaded)
		{
			DDrawErrorLog("Unable to load shader %s, cannot continue!", name);
			return False;
		}

		if (!shaderObject->compile())
		{
			DDrawErrorLog("Unable to compile shader %s! Shader extensions may be unavailable.", name);
			return False;
		}

		if (!programObject->attach(*shaderObject))
		{
			DDrawErrorLog("Unable to attach shader %s!", name);
			return False;
		}
	}

	if (!programObject->link())
	{
		DDrawErrorLog("Unable to link shader %s!", name);
		return False;
	}
	//assert(programObject->bind());
	//assert(programObject->unbind());

	for (Int32u i = 0; i < GetArrayLength(ShaderInfo::locationList); i++)
	{
		LocationInfo& location = this->locationList[i];
		location.location = GLProgram::InvalidLocation;
	}

	return True;

#elif DDRAW_DIRECT3D
	return False;
#else
	return False;
#endif // DDRAW_OPENGL
}

Bool ShaderInfo::release()
{
#if DDRAW_OPENGL

	delete[] this->name;

	delete this->glProgramObject;
	delete this->glVertexShaderObject;
	delete this->glFragmentShaderObject;

	Utils::eraseMemory(this, sizeof(*this));
	return True;

#elif DDRAW_DIRECT3D
	return False;
#else
	return False;
#endif // DDRAW_OPENGL
}

const Char* ShaderInfo::getName() const
{
	return this->name;
}

#if DDRAW_OPENGL
GLProgram* ShaderInfo::getGLProgram()
{
	return this->glProgramObject;
}

GLProgram::LocationType ShaderInfo::getUniformLocation(UniformName name)
{
	LocationInfo& locationInfo = this->locationList[name];
	if (locationInfo.location != GLProgram::InvalidLocation)
		return locationInfo.location;

	if (locationInfo.name != NULL)
		return GLProgram::InvalidLocation;

	locationInfo.name = UniformNameStrings[name];
	locationInfo.location = this->glProgramObject->getUniformLocation(locationInfo.name);

	return locationInfo.location;
}
#endif // DDRAW_OPENGL

ShaderBank::ShaderBank()
{
	initialize();
}

ShaderBank::~ShaderBank()
{
	release();
}

static Void decorateShaderName(Char* name, Char* output, Int32u maxSize)
{
	Char* start = name;
	while (*name != '\0')
	{
		if (isupper(*name))
		{
			/*if ((name[0] == 'I') && (name[5] == '\0'))
				break; // skip Index*/

			if (name != start)
				*(output++) = '_';

			*(output++) = Char(tolower(*(name++)));
		} else *(output++) = *(name++);
	}

	*output = '\0';
}

Bool ShaderBank::initializeEntries()
{
	Char decoratedName[128];
	#define InitShader(Name) \
		decorateShaderName(#Name, decoratedName, sizeof(decoratedName)); \
		this->entryList[Name].initialize(decoratedName, (IDR_SHADER_BASE + (Name * 2)));

	InitShader(SurfaceBlitShader);

	#undef InitShader

	this->initialized = True;
	return True;
}

Bool ShaderBank::initialize()
{
	DDrawDebugLog("Initializing shader bank...");

	Utils::eraseMemory(this, sizeof(*this));
	InitMutex(&csLockGuard);

	acquireAccess();

	#if DDRAW_OPENGL
		this->glContext = wglGetCurrentContext();
		this->glContextGeneration = GLRenderContext::getContextGeneration();
	#endif

	initializeEntries();
	releaseAccess();
	return True;
}

Bool ShaderBank::release()
{
	acquireAccess();

	for (Int32u i = 0; i < GetArrayLength(ShaderBank::entryList); i++)
	{
		ShaderInfo& shaderInfo = this->entryList[i];
		shaderInfo.release();
	}

	releaseAccess();
	DeleteMutex(&csLockGuard);

	Utils::eraseMemory(this, sizeof(*this));
	return True;
}

Bool ShaderBank::acquireAccess()
{
	LockMutex(&csLockGuard);
	return True;
}

Bool ShaderBank::releaseAccess()
{
	UnlockMutex(&csLockGuard);
	return True;
}

ShaderInfo& ShaderBank::getEntry(EntryName name)
{
	if (!this->initialized)
		initialize();
	#if DDRAW_OPENGL
	else if ((this->glContext != wglGetCurrentContext()) ||
		(this->glContextGeneration != GLRenderContext::getContextGeneration()))
	{
		// GL program handles belong to the previous context. Reload the shaders
		// in the current context. The generation check also catches a reused
		// HGLRC handle after the old context was destroyed.
		DDrawDebugLog("OpenGL context changed, reloading shaders...");
		for (Int32u i = 0; i < GetArrayLength(this->entryList); i++)
			this->entryList[i].release();

		this->glContext = wglGetCurrentContext();
		this->glContextGeneration = GLRenderContext::getContextGeneration();
		initializeEntries();
	}
	#endif

	return this->entryList[name];
}

ShaderBank& ShaderBank::getInstance()
{
	static ShaderBank instance;
	return instance;
}