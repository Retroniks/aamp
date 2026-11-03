// ----------------------------------------------------------------
// File: gpu_opengl_shaderregistry.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <glad/gl.h>
#include <framework/graphics/gpu/gpu_shader.h>
#include "gpu_opengl_context.h"

// ----------------------------------------------------------------
// Function:	IsSamplerType
// Description:	N/A
// ----------------------------------------------------------------
static bool IsSamplerType(GLenum Type)
{
	switch (Type)
	{
		case GL_SAMPLER_2D:
		case GL_SAMPLER_3D:
		case GL_SAMPLER_CUBE:
		case GL_SAMPLER_2D_SHADOW:
		case GL_SAMPLER_2D_ARRAY:
		case GL_SAMPLER_2D_ARRAY_SHADOW:
		case GL_SAMPLER_CUBE_SHADOW:
		case GL_INT_SAMPLER_2D:
		case GL_INT_SAMPLER_3D:
		case GL_INT_SAMPLER_CUBE:
		case GL_INT_SAMPLER_2D_ARRAY:
		case GL_UNSIGNED_INT_SAMPLER_2D:
		case GL_UNSIGNED_INT_SAMPLER_3D:
		case GL_UNSIGNED_INT_SAMPLER_CUBE:
		case GL_UNSIGNED_INT_SAMPLER_2D_ARRAY:
			return true;
		default:
			return false;
	}
}

// ----------------------------------------------------------------
// Function:	PatchUniformBindings
// Description:	In OpenGL < 4.2, layout(binding=N) is not supported for
//				samplers or uniform blocks. Assign them to their binding
//				points in declaration order to better match F_SAMPLER/F_UNIFORM indices
// ----------------------------------------------------------------
static void PatchUniformBindings(GLuint hProgram)
{
	char aName[512];

	glUseProgram(hProgram);

	// Assign each sampler to texture unit in declaration order
	{
		GLint nActiveUniforms = 0;
		glGetProgramiv(hProgram, GL_ACTIVE_UNIFORMS, &nActiveUniforms);

		int SamplerUnit = 0;
		for (int i = 0; i < nActiveUniforms; i++)
		{
			GLint Size;
			GLenum Type;
			GLsizei NameLength;
			glGetActiveUniform(hProgram, i, sizeof(aName), &NameLength, &Size, &Type, aName);

			if (!IsSamplerType(Type))
				continue;

			const auto Location = glGetUniformLocation(hProgram, aName);
			if (Location != -1)
				glUniform1i(Location, SamplerUnit);

			SamplerUnit++;
		}
	}

	// Assign each uniform block to binding point in declaration order
	{
		GLint nActiveBlocks = 0;
		glGetProgramiv(hProgram, GL_ACTIVE_UNIFORM_BLOCKS, &nActiveBlocks);

		for (int i = 0; i < nActiveBlocks; i++)
		{
			GLsizei NameLength;
			glGetActiveUniformBlockName(hProgram, i, sizeof(aName), &NameLength, aName);

			const auto BlockIndex = glGetUniformBlockIndex(hProgram, aName);
			if (BlockIndex != GL_INVALID_INDEX)
				glUniformBlockBinding(hProgram, BlockIndex, i);
		}
	}
}

// ----------------------------------------------------------------
// Function:	ValidateStorageBufferBindings
// Description:	Reject programs that use SSBO binding slots unavailable on the device
// ----------------------------------------------------------------
static bool ValidateStorageBufferBindings(GLuint hProgram, int nMaxBindings, const FGpuShaderBinary& Shader, uint32 Combination)
{
	if (nMaxBindings == 0)
		return true;

	GLint nStorageBlocks = 0;
	glGetProgramInterfaceiv(hProgram, GL_SHADER_STORAGE_BLOCK, GL_ACTIVE_RESOURCES, &nStorageBlocks);

	const GLenum Property = GL_BUFFER_BINDING;
	for (GLint iBlock = 0; iBlock < nStorageBlocks; iBlock++)
	{
		GLint Binding = 0;
		glGetProgramResourceiv(hProgram, GL_SHADER_STORAGE_BLOCK, GLuint(iBlock), 1, &Property, 1, nullptr, &Binding);
		if (Binding < nMaxBindings)
			continue;

		FLog::Error("[OpenGLDrv] Shader storage buffer binding exceeds device limit: shader='%s' combination=%u binding=%d max=%d", Shader.GetName().GetPtr(), Combination, Binding, nMaxBindings - 1);
		return false;
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	FGpuShaderRegistry_OpenGL
// Description:	N/A
// ----------------------------------------------------------------
FGpuShaderRegistry_OpenGL::FGpuShaderRegistry_OpenGL(FGpuContext* pGpuContext, const FString& Version)
{
	m_Version = Version;
	m_Format = m_Version.ParseInt32() >= 400 ? FGpuShaderFormat::OPENGL4 : FGpuShaderFormat::OPENGL3;
	m_Shaders.Reserve(512);
	m_bSupportsHardwarePCF = pGpuContext->GetCapabilities().m_bSupportsHardwarePCF;
	m_bSupportsComputeShader = pGpuContext->GetCapabilities().m_bSupportsComputeShader;
	if (pGpuContext->GetCapabilities().m_bSupportsStorageBuffer)
		glGetIntegerv(GL_MAX_SHADER_STORAGE_BUFFER_BINDINGS, &m_nMaxStorageBufferBindings);
}

// ----------------------------------------------------------------
// Function:	~FGpuShaderRegistry_OpenGL
// Description:	N/A
// ----------------------------------------------------------------
FGpuShaderRegistry_OpenGL::~FGpuShaderRegistry_OpenGL()
{
	UnloadShaders();
}

// ----------------------------------------------------------------
// Function:	StageShaderBinary
// Description:	N/A
// ----------------------------------------------------------------
void FGpuShaderRegistry_OpenGL::StageShaderBinary(FGpuShaderBinary&& Binary)
{
	F_CRITICAL_SECTION_SCOPE(m_StagedMutex);
	m_StagedBinaries.PushBack(FMove(Binary));
}

// ----------------------------------------------------------------
// Function:	CommitStagedShaderBinaries
// Description:	N/A
// ----------------------------------------------------------------
bool FGpuShaderRegistry_OpenGL::CommitStagedShaderBinaries()
{
	// Taken before loading, so a worker staging during the load is picked up by the next commit
	FArray<FGpuShaderBinary> Staged;
	{
		F_CRITICAL_SECTION_SCOPE(m_StagedMutex);
		FSwap(Staged, m_StagedBinaries);
	}

	return Staged.IsNonEmpty() && LoadShaders(Staged);
}

// ----------------------------------------------------------------
// Function:	LoadShaders
// Description:	N/A
// ----------------------------------------------------------------
bool FGpuShaderRegistry_OpenGL::LoadShaders(const FArray<FGpuShaderBinary>& Shaders)
{
	bool bReplacedAny = false;

	for (const FGpuShaderBinary& Shader : Shaders)
	{
		if (!Shader.ContainsFormat(m_Format))
		{
			if (m_Format == FGpuShaderFormat::OPENGL3 && Shader.ContainsFormat(FGpuShaderFormat::OPENGL4))
				FLog::Warning("[OpenGLDrv] Skipping shader '%s' (needs OpenGL 4)", Shader.GetName().GetPtr());
			else
				FLog::Error("[OpenGLDrv] Shader '%s' was not compiled for OpenGL %d", Shader.GetName().GetPtr(), m_Format == FGpuShaderFormat::OPENGL3 ? 3 : 4);
			continue;
		}

		const int nCombinations = Shader.GetNumCombinations();
		for (int Combination = 0; Combination < nCombinations; Combination++)
		{
			const FGpuShaderIR& IR = Shader.GetIR(m_Format, Combination);

			// Skip compute-only shaders if compute is not supported on this context
			if (!m_bSupportsComputeShader && IR.ContainsStage(FGpuShaderStage::COMPUTE) && !IR.ContainsStage(FGpuShaderStage::VERTEX))
			{
				FLog::DebugInfo("[OpenGLDrv] Skipping compute shader '%s' (not supported on this context)", Shader.GetName().GetPtr());
				continue;
			}

			const auto Key = Shader.GetUniqueKey(Combination);

			const GLuint hShader = CompileCombination(Shader, Combination);
			if (hShader == 0)
				continue;

			if (const auto Existing = m_Shaders.Find(Key); Existing.IsValid())
			{
				glDeleteProgram(*Existing);
				m_Shaders.Remove(Existing);
				bReplacedAny = true;
			}

			m_Shaders[Key] = hShader;
		}
	}

	return bReplacedAny;
}

// ----------------------------------------------------------------
// Function:	UnloadShaders
// Description:	N/A
// ----------------------------------------------------------------
void FGpuShaderRegistry_OpenGL::UnloadShaders()
{
	for (auto It = m_Shaders.GetIterator(); It.IsValid(); ++It)
		glDeleteProgram(*It);

	m_Shaders.Clear();
}

// ----------------------------------------------------------------
// Function:	GetShader
// Description:	N/A
// ----------------------------------------------------------------
GLuint FGpuShaderRegistry_OpenGL::GetShader(uint32 NameHash, uint32 Combination)
{
	const auto Key = FGpuShaderBinary::GetUniqueKey(NameHash, Combination);
	const auto It = m_Shaders.Find(Key);

	if (It.IsValid())
		return *It;

	return 0;
}

// ----------------------------------------------------------------
// Function:	CompileStageSource
// Description:	N/A
// ----------------------------------------------------------------
static GLuint CompileStageSource(const FGpuShaderBinary& Shader, int Combination, FGpuShaderStage Stage, const FString& Source)
{
	const GLchar* pSource = Source.GetPtr();
	const GLint SourceLength = Source.GetLength();

	GLint CompileStatus = 0;
	GLint CompileLogLength = 0;
	GLuint hShader = 0;

	switch (Stage)
	{
	case FGpuShaderStage::VERTEX:
		hShader = glCreateShader(GL_VERTEX_SHADER);
		break;
	case FGpuShaderStage::FRAGMENT:
		hShader = glCreateShader(GL_FRAGMENT_SHADER);
		break;
	case FGpuShaderStage::COMPUTE:
		hShader = glCreateShader(GL_COMPUTE_SHADER);
		break;
	}

	if (hShader == 0)
	{
		FLog::Error("[OpenGLDrv] Failed to create shader object: shader='%s' combination=%d stage=%d", Shader.GetName().GetPtr(), Combination, int(Stage));
		return 0;
	}

	glShaderSource(hShader, 1, &pSource, &SourceLength);
	glCompileShader(hShader);
	glGetShaderiv(hShader, GL_COMPILE_STATUS, &CompileStatus);
	glGetShaderiv(hShader, GL_INFO_LOG_LENGTH, &CompileLogLength);

	if (CompileStatus == GL_FALSE)
	{
		FString CompileLog;
		CompileLog.SetLength(CompileLogLength);

		glGetShaderInfoLog(hShader, CompileLogLength, nullptr, CompileLog.GetPtr());
		glDeleteShader(hShader);
		hShader = 0;

		FLog::Error("[OpenGLDrv] Shader compile error: shader='%s' combination=%d stage=%d error='%s'", Shader.GetName().GetPtr(), Combination, int(Stage), CompileLog.GetPtr());
	}

	return hShader;
}

// ----------------------------------------------------------------
// Function:	CompileCombination
// Description:	N/A
// ----------------------------------------------------------------
GLuint FGpuShaderRegistry_OpenGL::CompileCombination(const FGpuShaderBinary& Shader, uint32 Combination)
{
	const FGpuShaderIR& ShaderIR = Shader.GetIR(m_Format, Combination);

	FString Source;
	FArrayInplace<GLuint, F_GPU_MAX_SHADER_STAGES> StageShaders;

	// Create program
	GLuint hProgram = glCreateProgram();
	if (hProgram == 0)
	{
		FLog::Error("[OpenGLDrv] Failed to create program object: shader='%s' combination=%d", Shader.GetName().GetPtr(), Combination);
		return 0;
	}

	// Compile stages
	for (int iStage = 0; iStage < F_GPU_MAX_SHADER_STAGES; iStage++)
	{
		const FGpuShaderStage Stage = FGpuShaderStage(iStage);
		if (!ShaderIR.ContainsStage(Stage))
			continue;

		const auto& ByteCode = ShaderIR.GetByteCode(Stage);

		// Load source, which starts with its version line
		Source = FString((const char*)ByteCode.GetPtr(), ByteCode.GetNum());

		// The version line has to stay first
		if (Stage == FGpuShaderStage::FRAGMENT && m_bSupportsHardwarePCF)
			Source.InsertAt(Source.Find('\n') + 1, FString("#define F_SUPPORTS_HARDWARE_PCF\n"));

		// Compile source
		const GLuint hStageShader = CompileStageSource(Shader, Combination, Stage, Source);
		if (hStageShader == 0)
		{
			for (const GLuint hCompiledStage : StageShaders)
				glDeleteShader(hCompiledStage);

			glDeleteProgram(hProgram);
			return 0;
		}

		StageShaders.PushBack(hStageShader);
	}

	// Check that at least one stage was compiled
	if (StageShaders.IsEmpty())
	{
		glDeleteProgram(hProgram);
		FLog::Error("[OpenGLDrv] No shader stages were compiled: shader='%s' combination=%d", Shader.GetName().GetPtr(), Combination);
		return 0;
	}

	// Attach stages
	for (const auto hStageShader : StageShaders)
	{
		glAttachShader(hProgram, hStageShader);
		glDeleteShader(hStageShader);
	}

	// Bind attrib indices
	glBindAttribLocation(hProgram, F_GPU_VATTRIB_POSITION,	"VPosition");
	glBindAttribLocation(hProgram, F_GPU_VATTRIB_NORMAL,	"VNormal");
	glBindAttribLocation(hProgram, F_GPU_VATTRIB_TANGENT,	"VTangent");
	glBindAttribLocation(hProgram, F_GPU_VATTRIB_TEXCOORD0,	"VTexCoord0");
	glBindAttribLocation(hProgram, F_GPU_VATTRIB_TEXCOORD1,	"VTexCoord1");
	glBindAttribLocation(hProgram, F_GPU_VATTRIB_COLOR,		"VColor");

	// Link
	glLinkProgram(hProgram);

	// Query link status
	GLint LinkStatus = 0;
	GLint LinkLogLength = 0;
	glGetProgramiv(hProgram, GL_LINK_STATUS, &LinkStatus);
	glGetProgramiv(hProgram, GL_INFO_LOG_LENGTH, &LinkLogLength);

	if (LinkStatus == GL_FALSE)
	{
		FString LinkLog;
		LinkLog.SetLength(LinkLogLength);

		glGetProgramInfoLog(hProgram, LinkLogLength, nullptr, LinkLog.GetPtr());
		glDeleteProgram(hProgram);
		hProgram = 0;

		FLog::Error("[OpenGLDrv] Shader link error: shader='%s' combination=%d error='%s'", Shader.GetName().GetPtr(), Combination, LinkLog.GetPtr());
		return 0;
	}
	if (!ValidateStorageBufferBindings(hProgram, m_nMaxStorageBufferBindings, Shader, Combination))
	{
		glDeleteProgram(hProgram);
		return 0;
	}

	if (m_Version.ParseInt32() < 420)
		PatchUniformBindings(hProgram);

	return hProgram;
}
