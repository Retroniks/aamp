// ----------------------------------------------------------------
// File: renderdrv_opengl_shadercontext.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/io/file.h>
#include <framework/base/io/streamutil.h>
#include <framework/base/io/filesystem.h>
#include <framework/base/adt/map.h>
#include <framework/base/adt/path.h>

// ----------------------------------------------------------------
// Class:		FShaderContext_OpenGL
// Description: OpenGL shader context
// ----------------------------------------------------------------
class FShaderContext_OpenGL : public FTraverseCallback
{
public:
	enum LSection
	{
		SECTION_VOID,
		SECTION_SETUP,
		SECTION_ALLPROGRAM,
		SECTION_VERTEXPROGRAM,
		SECTION_GEOMETRYPROGRAM,
		SECTION_FRAGMENTPROGRAM
	};

	struct LShaderContent
	{
		FString m_VertexProgramSource;		// #vertexprogram block
		FString m_GeometryProgramSource;	// #fragmentprogram block
		FString m_FragmentProgramSource;	// #fragmentprogram block
		FArray<FString> m_Setup;			// #setup block
	};

	struct LShader
	{
		LShader() : m_hProgram(0) { }
		~LShader() { }

		GLuint m_hProgram;
	};

	FShaderContext_OpenGL();
	~FShaderContext_OpenGL();

	void Initialize(FRenderDriver* pDrv);

	void LoadShaders(const FString& Path);
	void ReloadShaders();
	void UnloadShaders();

	LShader* GetShader(int32 Shader, int32 Variation);

private:
	void OnTraverseFile(const FPath& ParentDirectory, const char* pName);

	bool LoadShader(const FPath& Filename);
	void ParseShader(FInputStream&, const FPath&, LShaderContent&, LSection = SECTION_VOID);
	void ParseVariationFlags(const LShaderContent&, FArray<FString>& rVariationFlags);

	bool CompileProgram(int hProgram);
	bool CompileCombination(LShader&, const LShaderContent&, const FArray<FString>* pFlagCombination);

	void SetupShaderProgram(LShader&, const LShaderContent&);
	void DeleteShaderPrograms();

	FArray< FArrayPOD<int> > GenCombination(int n);

	uint64 GetKey(uint32 Shader, uint32 Variation) { return uint64(Shader) | (uint64(Variation)<<32); }

private:
	FMap<uint64, LShader> m_Shaders;
	FArray<FString> m_ShaderFilenames;

	bint m_bFeatureHardwarePCF;
};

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
	FMap<uint64, LShader>::LIterator It = m_Shaders.GetIterator();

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
	FTraceMessage("[OpenGLDrv] Loading shaders from directory... ");

	FFileSystem::Traverse(FPath::DirectoryConstruct(Path), true, this);

	FTraceMessage("OK\n");
}

// ----------------------------------------------------------------
// Function:	ReloadShaders
// Description: N/A
// ----------------------------------------------------------------
void FShaderContext_OpenGL::ReloadShaders()
{
#ifndef F_CONFIG_RELEASE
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

	FMap<uint64, LShader>::LIterator It = m_Shaders.Find(Key);

	if (It)
		return &*It;

	return nullptr;
}

// ----------------------------------------------------------------
// Name:		OnTraverseFile
// Description: N/A
// ----------------------------------------------------------------
void FShaderContext_OpenGL::OnTraverseFile(const FPath& ParentDirectory, const char* pName)
{
	FPath CompletePath = ParentDirectory;
	CompletePath.SetFilename(pName);

	if (CompletePath.GetFileExtension() != "glsl")
		return;

	if (LoadShader(CompletePath))
	{
#ifndef F_CONFIG_RELEASE
		m_ShaderFilenames.PushBack(CompletePath);
#endif
	}
	else
	{
		FTraceMessage("[OpenGLDrv] Failed to load shader '%s'\n", pName);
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
		FTraceMessage("[OpenGLDrv] '%s' not found\n", Filename.GetString().GetPtr());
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

	F_RENDER_CHECKERRORS;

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

	bool bVertexProgramPresent = ShaderContent.m_VertexProgramSource.GetLength() > 0;
	bool bGeometryProgramPresent = ShaderContent.m_GeometryProgramSource.GetLength() > 0;
	bool bFragmentProgramPresent = ShaderContent.m_FragmentProgramSource.GetLength() > 0;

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
			char* pLog = FNew char [LogLength + 1];

			glGetProgramInfoLog(hProgram, LogLength, nullptr, pLog);
			glDeleteProgram(hProgram);

			FTraceMessage("[OpenGLDrv] Shader link error: %s\n", pLog);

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

	bool bGeometryProgramPresent = false;

	// Read file
	while (!rStream.IsEOF())
	{
		FStreamUtil::ReadLine(rStream, Line);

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
				FTraceMessage("  error: include file '%s' not found.\n", Filename.GetPtr());
				F_ASSERT(false);
				continue;
			}

			ParseShader(FileStream, Path, rOutput, Section);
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
		}
		// Vertex Shader
		else if (Line == "#vertexprogram")
		{
			Section = SECTION_VERTEXPROGRAM;
		}
		// Vertex Shader
		else if (Line == "#geometryprogram")
		{
			Section = SECTION_GEOMETRYPROGRAM;
			bGeometryProgramPresent = true;
		}
		// Fragment Shader
		else if (Line == "#fragmentprogram")
		{
			Section = SECTION_FRAGMENTPROGRAM;
		}
		else if (Section == SECTION_SETUP)
		{
			rOutput.m_Setup.PushBack(Line);
		}
		else
		{
			Line += '\n';

			if (Section == SECTION_ALLPROGRAM)
			{
				rOutput.m_VertexProgramSource += Line;
				rOutput.m_GeometryProgramSource += Line;
				rOutput.m_FragmentProgramSource += Line;
			}
			else if (Section == SECTION_VERTEXPROGRAM)
				rOutput.m_VertexProgramSource += Line;
			else if (Section == SECTION_GEOMETRYPROGRAM)
				rOutput.m_GeometryProgramSource += Line;
			else if (Section == SECTION_FRAGMENTPROGRAM)
				rOutput.m_FragmentProgramSource += Line;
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

	F_RENDER_CHECKERRORS;

	if (!Status && LogLength > 0)
	{
		char* pLog = FNew char [LogLength + 1];

		glGetShaderInfoLog(hProgram, LogLength, nullptr, pLog);

		FTraceMessage("[OpenGLDrv] Shader compilation error: %s\n", pLog);
		F_SAFEARRAYDELETE(pLog);
	}

	F_RENDER_CHECKERRORS;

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

		FArrayInplace<FArrayPOD<int>, 1> a(false);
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

			FArrayInplace< FArrayPOD<int>, 1 > k(false);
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
