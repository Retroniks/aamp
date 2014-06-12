// ----------------------------------------------------------------
// File: renderdrv_opengl_shadercontext_impl.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include "renderdrv_opengl_shadercontext.h"

#define F_ENABLE_RELOAD_SHADERS

// ----------------------------------------------------------------
// Name:		FShaderContext_OpenGL
// Description: N/A
// ----------------------------------------------------------------
FShaderContext_OpenGL::FShaderContext_OpenGL()
{
}

// ----------------------------------------------------------------
// Function:	~FShaderContext_OpenGL
// Description: N/A
// ----------------------------------------------------------------
FShaderContext_OpenGL::~FShaderContext_OpenGL()
{
	DeleteShaderPrograms();
}

// ----------------------------------------------------------------
// Function:	~FShaderContext_OpenGL
// Description: N/A
// ----------------------------------------------------------------
void FShaderContext_OpenGL::Initialize(FRenderDriver* pDrv)
{
	m_Shaders.Reserve(512);

	m_bFeatureHardwarePCF = pDrv->GetFeature(F_RENDER_FEATURE_HARDWARE_PCF);
}

// ----------------------------------------------------------------
// Function:	DeleteShaderPrograms
// Description: N/A
// ----------------------------------------------------------------
void FShaderContext_OpenGL::DeleteShaderPrograms()
{
	auto It = m_Shaders.GetIterator();

	while (It)
	{
		glDeleteProgram(It->m_hProgram);
		++It;
	}

	m_Shaders.Clear();
}

// ----------------------------------------------------------------
// Name:		LoadShaders
// Description: N/A
// ----------------------------------------------------------------
void FShaderContext_OpenGL::LoadShaders(const FString& Path)
{
	FLog::Print("[OpenGLDrv] Loading shaders from '%s'\n", Path.GetPtr());

	FFileSystem::Walk(FPath::DirectoryConstruct(Path), true, this);
}

// ----------------------------------------------------------------
// Function:	ReloadShaders
// Description: N/A
// ----------------------------------------------------------------
void FShaderContext_OpenGL::ReloadShaders()
{
#ifdef F_ENABLE_RELOAD_SHADERS
	DeleteShaderPrograms();

	for (int i = 0; i < m_ShaderFilenames.GetLength(); i++)
		LoadShader(FPath::FilenameConstruct(m_ShaderFilenames[i]));
#endif
}

// ----------------------------------------------------------------
// Function:	UnloadShaders
// Description: N/A
// ----------------------------------------------------------------
void FShaderContext_OpenGL::UnloadShaders()
{
	DeleteShaderPrograms();
	m_ShaderFilenames.Clear();
}

// ----------------------------------------------------------------
// Function:	GetShader
// Description: N/A
// ----------------------------------------------------------------
FShaderContext_OpenGL::LShader* FShaderContext_OpenGL::GetShader(int32 Shader, int32 Variation)
{
	uint64 Key = GetKey(Shader, Variation);

	auto It = m_Shaders.Find(Key);

	if (It)
		return &*It;

	return nullptr;
}

// ----------------------------------------------------------------
// Name:		OnWalkFile
// Description: N/A
// ----------------------------------------------------------------
void FShaderContext_OpenGL::OnWalkFile(const FPath& ParentDirectory, const FPath& Name)
{
	FPath CompletePath = ParentDirectory;
	CompletePath += Name;

	if (CompletePath.GetFileExtension() != "fshader")
		return;

	if (LoadShader(CompletePath))
	{
#ifdef F_ENABLE_RELOAD_SHADERS
		m_ShaderFilenames.PushBack(CompletePath);
#endif
	}
	else
	{
		FLog::Print("[OpenGLDrv] Failed to load shader '%s'\n", Name.GetPtr());
		F_BREAKPOINT;
	}
}

// ----------------------------------------------------------------
// Name:		LoadShader
// Description: N/A
// ----------------------------------------------------------------
bool FShaderContext_OpenGL::LoadShader(const FPath& Filename)
{
	// Read shader
	FBlockFileReader File;

	if (!File.Open(Filename))
	{
		FLog::Print("[OpenGLDrv] '%s' not found\n", Filename.GetString().GetPtr());
		return false;
	}

	// Compute shader hash name
	FPath HashName(Filename);
	HashName.StripFileExtension();
	HashName.StripDirectories();

	uint32 Hash = FHash32(HashName);

	// Return if this shader already is loaded
	if (m_Shaders.Find(GetKey(Hash, 0)).IsValid())
		return false;

	// Read shader
	LShaderContent ShaderContent;
	FArray<FString> VariationFlags;
	FPath Path = Filename;
	Path.StripFilename();

	ParseShader(File, Path, ShaderContent);
	ParseVariationFlags(ShaderContent, VariationFlags);

	//if (Vendor == F_RENDER_VENDOR_ATI)
	//	CShaderFactory::AddGlobalDefine("D_ATI");
	//else if (Vendor == F_RENDER_VENDOR_INTEL)
	//	CShaderFactory::AddGlobalDefine("D_INTEL");
	//else if (Vendor == F_RENDER_VENDOR_NVIDIA)
	//	CShaderFactory::AddGlobalDefine("D_NVIDIA");

	// Compile base
	{
		LShader Shader;
		if (!CompileCombination(Shader, ShaderContent, nullptr))
			return false;

		uint64 Key = GetKey(Hash, 0);
		m_Shaders[Key] = Shader;
	}

	// Compile combinations
	FArray< FArrayPOD<int> > Combination = GenCombination(VariationFlags.GetLength());

	for (int i = Combination.GetLength(); i--;)
	{
		const FArrayPOD<int> &iFlags = Combination[i];

		LShader Shader;
		int32 CombinationKey = 0;
		FArray<FString> FlagCombination;

		for (int j = iFlags.GetLength(); j--;)
		{
			int iFlag = iFlags[j];
			FlagCombination.PushBack(VariationFlags[iFlag]);
			CombinationKey |= 1 << iFlag;
		}

		if (!CompileCombination(Shader, ShaderContent, &FlagCombination))
			return false;

		uint64 Key = GetKey(Hash, CombinationKey);
		m_Shaders[Key] = Shader;
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	CompileCombination
// Description: N/A
// ----------------------------------------------------------------
bool FShaderContext_OpenGL::CompileCombination(LShader& rShader, const LShaderContent& ShaderContent, const FArray<FString>* pFlagCombination)
{
	FString VertexProgramSource;
	FString GeometryProgramSource;
	FString FragmentProgramSource;

	const bool bVertexProgramPresent = ShaderContent.m_VertexProgramSource.GetLength() > 0;
	const bool bGeometryProgramPresent = ShaderContent.m_GeometryProgramSource.GetLength() > 0;
	const bool bFragmentProgramPresent = ShaderContent.m_FragmentProgramSource.GetLength() > 0;

	if (bVertexProgramPresent)
	{
		VertexProgramSource += "#version 150\n";
		VertexProgramSource += "#define VERTEXPROGRAM\n";
		VertexProgramSource += "layout(std140) uniform;\n";
		VertexProgramSource += "precision highp float;\n";
	}
	if (bGeometryProgramPresent)
	{
		GeometryProgramSource += "#version 150\n";
		GeometryProgramSource += "#extension GL_EXT_geometry_shader4 : enable\n";
		GeometryProgramSource += "#define GEOMETRYPROGRAM\n";
		GeometryProgramSource += "layout(std140) uniform;\n";
		GeometryProgramSource += "precision highp float;\n";
	}
	if (bFragmentProgramPresent)
	{
		FragmentProgramSource += "#version 150\n";
		FragmentProgramSource += "#define FRAGMENTPROGRAM\n";
		FragmentProgramSource += "layout(std140) uniform;\n";
		FragmentProgramSource += "precision highp float;\n";

		if (m_bFeatureHardwarePCF)
			FragmentProgramSource += "#define FEATURE_HARDWARE_PCF\n";
	}

	if (pFlagCombination)
	{
		for (int i = pFlagCombination->GetLength(); i--;)
		{
			if (bVertexProgramPresent)
			{
				VertexProgramSource += "#define ";
				VertexProgramSource += (*pFlagCombination)[i];
				VertexProgramSource += "\n";
			}
			if (bGeometryProgramPresent)
			{
				GeometryProgramSource += "#define ";
				GeometryProgramSource += (*pFlagCombination)[i];
				GeometryProgramSource += "\n";
			}
			if (bFragmentProgramPresent)
			{
				FragmentProgramSource += "#define ";
				FragmentProgramSource += (*pFlagCombination)[i];
				FragmentProgramSource += "\n";
			}
		}
	}

	if (bVertexProgramPresent)
		VertexProgramSource += ShaderContent.m_VertexProgramSource;
	if (bGeometryProgramPresent)
		GeometryProgramSource += ShaderContent.m_GeometryProgramSource;
	if (bFragmentProgramPresent)
		FragmentProgramSource += ShaderContent.m_FragmentProgramSource;

	// Compile vertex program
	int hVertexProgram = 0;

	if (bVertexProgramPresent)
	{
		const char* pSource = VertexProgramSource.GetPtr();
		const int Length = VertexProgramSource.GetLength();

		hVertexProgram = glCreateShader(GL_VERTEX_SHADER);
		glShaderSource(hVertexProgram, 1, &pSource, &Length);

		if (!CompileProgram(hVertexProgram))
		{
			glDeleteShader(hVertexProgram);
			return false;
		}
	}

	// Compile geometry program
	int hGeometryProgram = 0;

	if (bGeometryProgramPresent)
	{
		const char* pSource = GeometryProgramSource.GetPtr();
		const int Length = GeometryProgramSource.GetLength();

		hGeometryProgram = glCreateShader(GL_GEOMETRY_SHADER);
		glShaderSource(hGeometryProgram, 1, &pSource, &Length);

		if (!CompileProgram(hGeometryProgram))
		{
			glDeleteShader(hGeometryProgram);
			return false;
		}
	}
	// Compile fragment program
	int hFragmentProgram = 0;

	if (bFragmentProgramPresent)
	{
		const char* pSource = FragmentProgramSource.GetPtr();
		const int Length = FragmentProgramSource.GetLength();

		hFragmentProgram = glCreateShader(GL_FRAGMENT_SHADER);
		glShaderSource(hFragmentProgram, 1, &pSource, &Length);

		if (!CompileProgram(hFragmentProgram))
		{
			glDeleteShader(hFragmentProgram);
			return false;
		}
	}

	// Link
	{
		int Status = 0;
		int LogLength = 0;
		int hProgram = glCreateProgram();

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
		glBindAttribLocation(hProgram, F_RENDER_VATTRIB_POSITION,		"VPosition");
		glBindAttribLocation(hProgram, F_RENDER_VATTRIB_NORMAL,		"VNormal");
		glBindAttribLocation(hProgram, F_RENDER_VATTRIB_TANGENT,		"VTangent");
		glBindAttribLocation(hProgram, F_RENDER_VATTRIB_TEXCOORD0,	"VTexCoord0");
		glBindAttribLocation(hProgram, F_RENDER_VATTRIB_TEXCOORD1,	"VTexCoord1");
		glBindAttribLocation(hProgram, F_RENDER_VATTRIB_COLOR,		"VColor");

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

			FLog::Print("[OpenGLDrv] Shader link error: %s\n", pLog);

			F_SAFEARRAYDELETE(pLog);

			return false;
		}

		rShader.m_hProgram = hProgram;
	}

	// Setup
	SetupShaderProgram(rShader, ShaderContent);

	return true;
}

// ----------------------------------------------------------------
// Name:		ParseShader
// Description: N/A
// ----------------------------------------------------------------
void FShaderContext_OpenGL::ParseShader(FInputStream& rStream, const FPath& Path, LShaderContent& rOutput, LSection InitialSection)
{
	FString Line;
	LSection Section = InitialSection;

	int LineNumber = 1;
	bool bInsertLineNumberHint = false;
	bool bGeometryProgramPresent = false;

	// Read file
	while (!rStream.IsEOF())
	{
		FStreamUtil::ReadLine(rStream, Line);
		LineNumber++;

		// #include
		if (Line.BeginsWith("#include "))
		{
			FString Filename = Line;
			Filename.Replace("#include ", "");
			Filename.RemoveAll('"');

			FPath NewPath = Path;
			NewPath.Concatenate(FPath::FilenameConstruct(Filename));

			// Read file
			FBlockFileReader FileStream;

			if (!FileStream.Open(NewPath))
			{
				FLog::Print("  error: include file '%s' in '%s' not found.\n", Filename.GetPtr(), rStream.GetDebugName().GetPtr());
				F_ASSERT(false);
				continue;
			}

			ParseShader(FileStream, Path, rOutput, Section);

			bInsertLineNumberHint = true;
		}
		// Setup
		else if (Line == "#setup")
		{
			Section = SECTION_SETUP;
		}
		// Shared
		else if (Line == "#allprogram")
		{
			Section = SECTION_ALLPROGRAM;
			bInsertLineNumberHint = true;
		}
		// Vertex Shader
		else if (Line == "#vertexprogram")
		{
			Section = SECTION_VERTEXPROGRAM;
			bInsertLineNumberHint = true;
		}
		// Vertex Shader
		else if (Line == "#geometryprogram")
		{
			Section = SECTION_GEOMETRYPROGRAM;
			bInsertLineNumberHint = true;
			bGeometryProgramPresent = true;
		}
		// Fragment Shader
		else if (Line == "#fragmentprogram")
		{
			Section = SECTION_FRAGMENTPROGRAM;
			bInsertLineNumberHint = true;
		}
		else if (Section == SECTION_SETUP)
		{
			rOutput.m_Setup.PushBack(Line);
		}
		else
		{
			Line += '\n';

			if (Section == SECTION_VERTEXPROGRAM || Section == SECTION_ALLPROGRAM)
				rOutput.m_VertexProgramSource += Line;
			if (Section == SECTION_GEOMETRYPROGRAM || Section == SECTION_ALLPROGRAM)
				rOutput.m_GeometryProgramSource += Line;
			if (Section == SECTION_FRAGMENTPROGRAM || Section == SECTION_ALLPROGRAM)
				rOutput.m_FragmentProgramSource += Line;
		}

		// Line number hinting
		if (bInsertLineNumberHint)
		{
			const FString LinePreprocess = FStringFormat("#line %i", LineNumber);
			if (Section == SECTION_VERTEXPROGRAM || Section == SECTION_ALLPROGRAM)
				rOutput.m_VertexProgramSource += LinePreprocess;
			if (Section == SECTION_GEOMETRYPROGRAM || Section == SECTION_ALLPROGRAM)
				rOutput.m_GeometryProgramSource += LinePreprocess;
			if (Section == SECTION_FRAGMENTPROGRAM || Section == SECTION_ALLPROGRAM)
				rOutput.m_FragmentProgramSource += LinePreprocess;

			bInsertLineNumberHint = false;
		}
	}

	if (!bGeometryProgramPresent)
		rOutput.m_GeometryProgramSource.Clear();
}

// ----------------------------------------------------------------
// Name:		CompileProgram
// Description: N/A
// ----------------------------------------------------------------
bool FShaderContext_OpenGL::CompileProgram(int hProgram)
{
	int Status = 0;
	int LogLength = 0;

	glCompileShader(hProgram);
	glGetShaderiv(hProgram, GL_COMPILE_STATUS, &Status);
	glGetShaderiv(hProgram, GL_INFO_LOG_LENGTH, &LogLength);

	if (!Status && LogLength > 0)
	{
		char* pLog = new char [LogLength + 1];

		glGetShaderInfoLog(hProgram, LogLength, nullptr, pLog);

		FLog::Print("[OpenGLDrv] Shader compilation error: %s\n", pLog);
		F_SAFEARRAYDELETE(pLog);
	}

	return Status != 0;
}

// ----------------------------------------------------------------
// Function:	ParseVariationFlags
// Description: N/A
// ----------------------------------------------------------------
void FShaderContext_OpenGL::ParseVariationFlags(const LShaderContent& ShaderContent, FArray<FString>& rVariationFlags)
{
	char pName[256];

	for (int i = 0; i < ShaderContent.m_Setup.GetLength(); i++)
	{
		const FString& Line = ShaderContent.m_Setup[i];

		F_ASSERT(Line.GetLength() < 255);

		if (Line.BeginsWith("bind_variation"))
		{
			*pName = 0;

			FStringTools::Parse(Line.GetPtr(), "%*s %s", pName);

			if (*pName)
				rVariationFlags.PushBack(pName);
		}
	}
}

// ----------------------------------------------------------------
// Function:	SetupShaderProgram
// Description: N/A
// ----------------------------------------------------------------
void FShaderContext_OpenGL::SetupShaderProgram(LShader& rShader, const LShaderContent& ShaderContent)
{
	int hProgram = rShader.m_hProgram;
	char pName[256];

	for (int i = 0; i < ShaderContent.m_Setup.GetLength(); i++)
	{
		const FString& Line = ShaderContent.m_Setup[i];

		F_ASSERT(Line.GetLength() < 255);

		if (Line.BeginsWith("bind_sampler"))
		{
			int iSamplerUnit = 0;
			FStringTools::Parse(Line.GetPtr(), "%*s %s %i", pName, &iSamplerUnit);

			int hUniform = glGetUniformLocation(hProgram, pName);
			if (hUniform != GL_INVALID_INDEX)
			{
				glUseProgram(hProgram);
				glUniform1i(hUniform, iSamplerUnit);
			}
		}
		else if (Line.BeginsWith("bind_output"))
		{
			int iOutput = 0;
			FStringTools::Parse(Line.GetPtr(), "%*s %s %i", pName, &iOutput);

			glBindFragDataLocation(hProgram, iOutput, pName);
		}
		else if (Line.BeginsWith("bind_uniform"))
		{
			int iBindingPoint = 0;
			FStringTools::Parse(Line.GetPtr(), "%*s %s %i", pName, &iBindingPoint);

			int iBlock = glGetUniformBlockIndex(hProgram, pName);
			if (iBlock != GL_INVALID_INDEX)
				glUniformBlockBinding(hProgram, iBlock, iBindingPoint);
		}
	}
}

// ----------------------------------------------------------------
// Function:	GenCombination
// Description: N/A
// ----------------------------------------------------------------
FArray< FArrayPOD<int> > FShaderContext_OpenGL::GenCombination(int n)
{
	// Horrible horrible code

	if (n > 1)
	{
		FArray< FArrayPOD<int> > res;
		FArray< FArrayPOD<int> > c = GenCombination(n-1);

		res.Append(c);

		FArrayInplace<FArrayPOD<int>, 1, false> a;
		a.Expand(1);
		a[0].PushBack(n-1);

		res.Append(a);

		for (int i = 0; i < c.GetLength(); i++)
		{
			FArrayPOD<int> t;
			FArrayPOD<int> b;
			b.PushBack(n-1);

			t.Append(c[i]);
			t.Append(b);

			FArrayInplace< FArrayPOD<int>, 1, false > k;
			k.PushBack(t);

			res.Append(k);
		}

		return res;
	}
	else if (n == 1)
	{
		FArray< FArrayPOD<int> > a;
		a.Expand(1);
		a[0].PushBack(0);
		return a;
	}

	return FArray< FArrayPOD<int> >();
}
