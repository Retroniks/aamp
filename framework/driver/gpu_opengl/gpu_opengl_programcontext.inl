// ----------------------------------------------------------------
// File: gpu_opengl_programcontext.inl
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#define F_ENABLE_RELOAD_SHADERS

#include <framework/base/container/propertyutil.h>

// ----------------------------------------------------------------
// Function:	~FGpuProgram_OpenGL
// Description: N/A
// ----------------------------------------------------------------
FGpuProgram_OpenGL::~FGpuProgram_OpenGL()
{
	glDeleteProgram(m_hProgram);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Name:		GetProgramKey
// Description: N/A
// ----------------------------------------------------------------
static uint64 GetProgramKey(uint32 ProgramHash, uint32 Combination)
{
	return uint64(ProgramHash) | (uint64(Combination) << 32);
}

// ----------------------------------------------------------------
// Name:		FGpuProgramContext_OpenGL
// Description: N/A
// ----------------------------------------------------------------
FGpuProgramContext_OpenGL::FGpuProgramContext_OpenGL()
{
}

// ----------------------------------------------------------------
// Function:	~FGpuProgramContext_OpenGL
// Description: N/A
// ----------------------------------------------------------------
FGpuProgramContext_OpenGL::~FGpuProgramContext_OpenGL()
{
	DeletePrograms();
}

// ----------------------------------------------------------------
// Function:	~FGpuProgramContext_OpenGL
// Description: N/A
// ----------------------------------------------------------------
void FGpuProgramContext_OpenGL::Initialize(FGpuContext* pGpuContext)
{
	m_Programs.Reserve(512);
	m_bFeatureHardwarePCF = pGpuContext->GetFeature(F_GPU_FEATURE_HARDWARE_PCF);
}

// ----------------------------------------------------------------
// Name:		LoadPrograms
// Description: N/A
// ----------------------------------------------------------------
void FGpuProgramContext_OpenGL::LoadPrograms(const FString& Path)
{
	FLog::Print("[OpenGLDrv] Loading programs from '%s'\n", Path.GetPtr());

	FFileSystem::Walk(FPath::DirectoryConstruct(Path), true, this);

	// Clear temp buffers
	m_VertexProgramTempSource.Clear();
	m_GeometryProgramTempSource.Clear();
	m_FragmentProgramTempSource.Clear();
	m_VertexProgramTempSource.OptimizeCapacity();
	m_GeometryProgramTempSource.OptimizeCapacity();
	m_FragmentProgramTempSource.OptimizeCapacity();
}

// ----------------------------------------------------------------
// Function:	ReloadPrograms
// Description: N/A
// ----------------------------------------------------------------
void FGpuProgramContext_OpenGL::ReloadPrograms()
{
#ifdef F_ENABLE_RELOAD_SHADERS
	DeletePrograms();

	for (int i = 0; i < m_Filenames.GetNum(); i++)
		LoadProgram(FPath::FilenameConstruct(m_Filenames[i]));
#endif
}

// ----------------------------------------------------------------
// Function:	UnloadPrograms
// Description: N/A
// ----------------------------------------------------------------
void FGpuProgramContext_OpenGL::UnloadPrograms()
{
	DeletePrograms();
	m_Filenames.Clear();
}

// ----------------------------------------------------------------
// Function:	GetProgram
// Description: N/A
// ----------------------------------------------------------------
FGpuProgram_OpenGL* FGpuProgramContext_OpenGL::GetProgram(uint32 ProgramHash, uint32 Combination)
{
	const uint64 Key = GetProgramKey(ProgramHash, Combination);
	const auto It = m_Programs.Find(Key);

	if (It)
		return *It;

	return nullptr;
}

// ----------------------------------------------------------------
// Name:		OnWalkFile
// Description: N/A
// ----------------------------------------------------------------
void FGpuProgramContext_OpenGL::OnWalkFile(const FPath& ParentDirectory, const FPath& Name)
{
	FPath CompletePath = ParentDirectory;
	CompletePath += Name;

	if (CompletePath.GetFileExtension() != "fshader")
		return;

	if (LoadProgram(CompletePath))
	{
#ifdef F_ENABLE_RELOAD_SHADERS
		m_Filenames.PushBack(CompletePath);
#endif
	}
	else
	{
		FLog::Print("[OpenGLDrv] Failed to load program '%s'\n", Name.GetPtr());
		F_BREAKPOINT;
	}
}

// ----------------------------------------------------------------
// Name:		LoadProgram
// Description: N/A
// ----------------------------------------------------------------
bool FGpuProgramContext_OpenGL::LoadProgram(const FPath& Filename)
{
	// Parse file
	FPropertyMap<FStringKey> PropertyMap;
	if (!FPropertyUtil::ParseText(Filename, PropertyMap))
	{
		FLog::Print("[OpenGLDrv] Failed to parse program '%s'\n", Filename.GetString().GetPtr());
		return false;
	}

	// Get content
	LProgramContent ProgramContent;

	for (auto It = PropertyMap.GetIterator(); It; ++It)
	{
		if (It.GetKey() == "Flags")
		{
			F_ASSERT(ProgramContent.m_Flags.IsEmpty());
			const int nFlags = It->GetArrayLength();
			const auto* pFlags = It->GetArray();

			ProgramContent.m_Flags.SetNum(nFlags);
			for (int i = 0; i < nFlags; i++)
				pFlags[i].GetProperty().GetValue(ProgramContent.m_Flags[i]);
		}
		else if (It.GetKey() == "Outputs")
		{
			ProgramContent.m_Outputs = It->GetMap();
		}
		else if (It.GetKey() == "Samplers")
		{
			ProgramContent.m_Samplers = It->GetMap();
		}
		else if (It.GetKey() == "Header")
		{
			F_ASSERT(ProgramContent.m_HeaderSource.IsEmpty());
			It->GetProperty().GetValue(ProgramContent.m_HeaderSource);
			ResolveIncludes(Filename, ProgramContent.m_HeaderSource);
		}
		else if (It.GetKey() == "VertexProgram")
		{
			F_ASSERT(ProgramContent.m_VertexSource.IsEmpty());
			It->GetProperty().GetValue(ProgramContent.m_VertexSource);
			ResolveIncludes(Filename, ProgramContent.m_VertexSource);
		}
		else if (It.GetKey() == "GeometryProgram")
		{
			F_ASSERT(ProgramContent.m_GeometrySource.IsEmpty());
			It->GetProperty().GetValue(ProgramContent.m_GeometrySource);
			ResolveIncludes(Filename, ProgramContent.m_GeometrySource);
		}
		else if (It.GetKey() == "FragmentProgram")
		{
			F_ASSERT(ProgramContent.m_FragmentSource.IsEmpty());
			It->GetProperty().GetValue(ProgramContent.m_FragmentSource);
			ResolveIncludes(Filename, ProgramContent.m_FragmentSource);
		}
		else
		{
			FLog::Error("Unknown block '%s' in program '%s'", It.GetKey().GetPtr(), Filename.GetPtr());
			return false;
		}
	}

	// Compute hash of program name
	FPath ProgramName(Filename);
	ProgramName.StripFileExtension();
	ProgramName.StripDirectories();

	const uint32 ProgramHash = FHash32(ProgramName);

	// Compile combinations
	const int nFlags = ProgramContent.m_Flags.GetNum();
	const int nCombinations = 1 << nFlags;

	for (int iCombination = 0; iCombination < nCombinations; iCombination++)
	{
		uint32 Combination = 0;

		for (int iFlag = 0; iFlag < nFlags; iFlag++)
		{
			const int FlagValue = 1 << iFlag;
			if (iCombination & FlagValue)
				Combination |= FlagValue;
		}

		FGpuProgram_OpenGL* pProgram = CompileCombination(ProgramContent, Combination);
		if (pProgram == nullptr)
			return false;

		const uint64 Key = GetProgramKey(ProgramHash, Combination);
		m_Programs[Key] = pProgram;
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	DeletePrograms
// Description: N/A
// ----------------------------------------------------------------
void FGpuProgramContext_OpenGL::DeletePrograms()
{
	for (auto It = m_Programs.GetIterator(); It; ++It)
		delete *It;

	m_Programs.Clear();
}

// ----------------------------------------------------------------
// Function:	ResolveIncludes
// Description: N/A
// ----------------------------------------------------------------
bool FGpuProgramContext_OpenGL::ResolveIncludes(const FString& Filename, FString& rSource)
{
	int iIncludeDirective;
	FString IncludeSource;

	while ((iIncludeDirective = rSource.Find("#include")) != F_STRING_INVALID_POSITION)
	{
		const int iNewLine = rSource.Find('\n', iIncludeDirective);
		F_ASSERT(iNewLine != F_STRING_INVALID_POSITION);

		FString IncludeFilename = rSource.GetSubstring(iIncludeDirective, iNewLine);
		IncludeFilename.Replace("#include ", "");
		IncludeFilename.RemoveAll('"');
		IncludeFilename.RemoveAll('\r');

		FPath IncludePath = FPath::FilenameConstruct(Filename);
		IncludePath.StripFilename();
		IncludePath.Concatenate(FPath::FilenameConstruct(IncludeFilename));

		rSource.RemoveRange(iIncludeDirective, iNewLine - 1);

		// Read include source
		FBlockFileReader File;
		if (!File.Open(IncludePath))
		{
			FLog::Print("  error: include file '%s' in '%s' not found.\n", Filename.GetPtr(), IncludePath.GetPtr());
			F_ASSERT(false);
			continue;
		}

		IncludeSource.SetLength((int)File.GetSize());
		File.Read(IncludeSource.GetPtr(), File.GetSize());

		// Resolve includes recursively
		ResolveIncludes(IncludePath, IncludeSource);

		// Insert include source
		rSource.InsertAt(iIncludeDirective, IncludeSource);
	}

	return true;
}

// ----------------------------------------------------------------
// Name:		CompileProgram
// Description: N/A
// ----------------------------------------------------------------
static bool CompileProgram(GLuint hProgram)
{
	int Status = 0;
	int LogLength = 0;

	glCompileShader(hProgram);
	glGetShaderiv(hProgram, GL_COMPILE_STATUS, &Status);
	glGetShaderiv(hProgram, GL_INFO_LOG_LENGTH, &LogLength);

	if (!Status && LogLength > 0)
	{
		char* pLog = new char[LogLength + 1];

		glGetShaderInfoLog(hProgram, LogLength, nullptr, pLog);

		FLog::Print("[OpenGLDrv] Program compilation error: %s\n", pLog);
		F_SAFEARRAYDELETE(pLog);
	}

	return Status != 0;
}

// ----------------------------------------------------------------
// Function:	CompileCombination
// Description: N/A
// ----------------------------------------------------------------
FGpuProgram_OpenGL* FGpuProgramContext_OpenGL::CompileCombination(const LProgramContent& ProgramContent, uint32 Combination)
{
	const bool bVertexProgramPresent = ProgramContent.m_VertexSource.GetLength() > 0;
	const bool bGeometryProgramPresent = ProgramContent.m_GeometrySource.GetLength() > 0;
	const bool bFragmentProgramPresent = ProgramContent.m_FragmentSource.GetLength() > 0;

	m_VertexProgramTempSource.Clear();
	m_GeometryProgramTempSource.Clear();
	m_FragmentProgramTempSource.Clear();

	if (bVertexProgramPresent)
	{
		m_VertexProgramTempSource += "#version 420\n";
		m_VertexProgramTempSource += "#define VERTEXPROGRAM\n";
		m_VertexProgramTempSource += "layout(std140) uniform;\n";
		m_VertexProgramTempSource += "precision highp float;\n";
	}
	if (bGeometryProgramPresent)
	{
		m_GeometryProgramTempSource += "#version 420\n";
		m_GeometryProgramTempSource += "#extension GL_EXT_geometry_shader4 : enable\n";
		m_GeometryProgramTempSource += "#define GEOMETRYPROGRAM\n";
		m_GeometryProgramTempSource += "layout(std140) uniform;\n";
		m_GeometryProgramTempSource += "precision highp float;\n";
	}
	if (bFragmentProgramPresent)
	{
		m_FragmentProgramTempSource += "#version 420\n";
		m_FragmentProgramTempSource += "#define FRAGMENTPROGRAM\n";
		m_FragmentProgramTempSource += "layout(std140) uniform;\n";
		m_FragmentProgramTempSource += "precision highp float;\n";

		if (m_bFeatureHardwarePCF)
			m_FragmentProgramTempSource += "#define FEATURE_HARDWARE_PCF\n";
	}

	if (Combination != 0)
	{
		const int nFlags = ProgramContent.m_Flags.GetNum();
		for (int iFlag = 0; iFlag < nFlags; iFlag++)
		{
			const bool bFlagEnabled = (Combination & (1 << iFlag)) != 0;
			if (!bFlagEnabled)
				continue;

			if (bVertexProgramPresent)
			{
				m_VertexProgramTempSource += "#define ";
				m_VertexProgramTempSource += ProgramContent.m_Flags[iFlag];
				m_VertexProgramTempSource += "\n";
			}
			if (bGeometryProgramPresent)
			{
				m_GeometryProgramTempSource += "#define ";
				m_GeometryProgramTempSource += ProgramContent.m_Flags[iFlag];
				m_GeometryProgramTempSource += "\n";
			}
			if (bFragmentProgramPresent)
			{
				m_FragmentProgramTempSource += "#define ";
				m_FragmentProgramTempSource += ProgramContent.m_Flags[iFlag];
				m_FragmentProgramTempSource += "\n";
			}
		}
	}

	if (bVertexProgramPresent)
	{
		m_VertexProgramTempSource += ProgramContent.m_HeaderSource;
		m_VertexProgramTempSource += ProgramContent.m_VertexSource;
	}
	if (bGeometryProgramPresent)
	{
		m_GeometryProgramTempSource += ProgramContent.m_HeaderSource;
		m_GeometryProgramTempSource += ProgramContent.m_GeometrySource;
	}
	if (bFragmentProgramPresent)
	{
		m_FragmentProgramTempSource += ProgramContent.m_HeaderSource;
		m_FragmentProgramTempSource += ProgramContent.m_FragmentSource;
	}

	// Compile vertex program
	GLuint hVertexProgram = 0;

	if (bVertexProgramPresent)
	{
		const char* pSource = m_VertexProgramTempSource.GetPtr();
		const int Length = m_VertexProgramTempSource.GetLength();

		hVertexProgram = glCreateShader(GL_VERTEX_SHADER);
		glShaderSource(hVertexProgram, 1, &pSource, &Length);

		if (!CompileProgram(hVertexProgram))
		{
			glDeleteShader(hVertexProgram);
			return nullptr;
		}
	}

	// Compile geometry program
	GLuint hGeometryProgram = 0;

	if (bGeometryProgramPresent)
	{
		const char* pSource = m_GeometryProgramTempSource.GetPtr();
		const int Length = m_GeometryProgramTempSource.GetLength();

		hGeometryProgram = glCreateShader(GL_GEOMETRY_SHADER);
		glShaderSource(hGeometryProgram, 1, &pSource, &Length);

		if (!CompileProgram(hGeometryProgram))
		{
			glDeleteShader(hGeometryProgram);
			return nullptr;
		}
	}

	// Compile fragment program
	GLuint hFragmentProgram = 0;

	if (bFragmentProgramPresent)
	{
		const char* pSource = m_FragmentProgramTempSource.GetPtr();
		const int Length = m_FragmentProgramTempSource.GetLength();

		hFragmentProgram = glCreateShader(GL_FRAGMENT_SHADER);
		glShaderSource(hFragmentProgram, 1, &pSource, &Length);

		if (!CompileProgram(hFragmentProgram))
		{
			glDeleteShader(hFragmentProgram);
			return nullptr;
		}
	}

	// Link
	const GLuint hProgram = glCreateProgram();
	{
		int LogLength = 0;
		int Status = 0;

		// Attach programs
		if (hVertexProgram != 0)
			glAttachShader(hProgram, hVertexProgram);
		if (hGeometryProgram != 0)
			glAttachShader(hProgram, hGeometryProgram);
		if (hFragmentProgram != 0)
			glAttachShader(hProgram, hFragmentProgram);

		// Delete unused objects
		glDeleteShader(hVertexProgram);
		glDeleteShader(hGeometryProgram);
		glDeleteShader(hFragmentProgram);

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
		glGetProgramiv(hProgram, GL_LINK_STATUS, &Status);
		glGetProgramiv(hProgram, GL_INFO_LOG_LENGTH, &LogLength);

		if (!Status && LogLength > 0)
		{
			char* pLog = new char [LogLength + 1];

			glGetProgramInfoLog(hProgram, LogLength, nullptr, pLog);
			glDeleteProgram(hProgram);

			FLog::Print("[OpenGLDrv] pProgram link error: %s\n", pLog);

			F_SAFEARRAYDELETE(pLog);

			return nullptr;
		}
	}

	// Prepare
	{
		for (auto It = ProgramContent.m_Outputs.GetIterator(); It; ++It)
		{
			const auto& OutputName = It.GetKey();
			int OutputLocation = 0;
			It->GetProperty().GetValue(OutputLocation);

			glBindFragDataLocation(hProgram, OutputLocation, OutputName.GetPtr());
		}

		for (auto It = ProgramContent.m_Samplers.GetIterator(); It; ++It)
		{
			const auto& SamplerName = It.GetKey();
			int SamplerUnit = 0;
			It->GetProperty().GetValue(SamplerUnit);

			const int hUniform = glGetUniformLocation(hProgram, SamplerName.GetPtr());
			if (hUniform != GL_INVALID_INDEX)
			{
				glUseProgram(hProgram);
				glUniform1i(hUniform, SamplerUnit);
			}
		}
	}

	return new FGpuProgram_OpenGL(hProgram);
}
