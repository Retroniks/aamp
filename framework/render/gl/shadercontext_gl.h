// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: shadercontext_gl.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/map.h>
#include <framework/base/file.h>
#include <framework/base/system.h>
#include <framework/base/filepath.h>
#include <framework/base/streamutil.h>

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FShaderContext_GL
// Description: OpenGL Shader Context
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FShaderContext_GL : public FTraverseCallback
{
	enum ESection
	{
		SECTION_VOID,
		SECTION_SETUP,
		SECTION_ALLPROGRAM,
		SECTION_VERTEXPROGRAM,
		SECTION_FRAGMENTPROGRAM
	};

	struct SShaderContent
	{
		FString m_VertexProgramSource;		// #vertexprogram block
		FString m_FragmentProgramSource;		// #fragmentprogram block
		FArray<FString> m_Setup;		// #setup block
	};

public:
	struct SShader
	{
		SShader() : m_hProgram(0) { }
		~SShader() { }

		uint m_hProgram;
	};

	FShaderContext_GL();
	~FShaderContext_GL();

	void LoadShaders(const char *pPath);
	void ReloadShaders();
	void UnloadShaders();

	SShader* GetShader(int32 Shader, int32 Variation);

private:
	void OnFile(const FFilePath &ParentDirectory, const char *pName);

	bool LoadShader(const FFilePath &Filename);
	void ParseShader(FInputStream &, const FFilePath &, SShaderContent &, ESection = SECTION_VOID);
	void ParseVariationFlags(const SShaderContent &, FArray<FString> &rVariationFlags);

	bool CompileProgram(int hProgram);
	bool CompileCombination(SShader &, const SShaderContent &, const FArray<FString> *pFlagCombination);

	void SetupShaderProgram(SShader &, const SShaderContent &);
	void DeleteShaderPrograms();

	FArray< FArrayPOD<int> > GenCombination(int n);

	uint64 GetKey(uint32 Shader, uint32 Variation) { return uint64(Shader) | (uint64(Variation)<<32); }

private:
	FMap<uint64, SShader> m_Shaders;
	FArray<FString> m_ShaderFilenames;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		FShaderContext_GL
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FShaderContext_GL::FShaderContext_GL()
{
	m_Shaders.Reserve(512);
}
			  
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	~FShaderContext_GL
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FShaderContext_GL::~FShaderContext_GL()
{
	DeleteShaderPrograms();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	DeleteShaderPrograms
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FShaderContext_GL::DeleteShaderPrograms()
{
	FMap<uint64, SShader>::FIterator It = m_Shaders.GetIterator();

	while (It)
	{
		glDeleteProgram(It->m_hProgram);
		++It;
	}

	m_Shaders.Clear();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		LoadShaders
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FShaderContext_GL::LoadShaders(const char *pPath)
{
	FTraverseDirectory(pPath, false, this);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ReloadShaders
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FShaderContext_GL::ReloadShaders()
{
#ifndef F_CONF_RELEASE
	DeleteShaderPrograms();

	for (int i = 0; i < m_ShaderFilenames.GetSize(); i++)
		LoadShader(m_ShaderFilenames[i]);
#endif
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	UnloadShaders
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FShaderContext_GL::UnloadShaders()
{
	DeleteShaderPrograms();
	m_ShaderFilenames.Clear();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetShader
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FShaderContext_GL::SShader* FShaderContext_GL::GetShader(int32 Shader, int32 Variation)
{
	uint64 Key = GetKey(Shader, Variation);

	FMap<uint64, SShader>::FIterator It = m_Shaders.Find(Key);

	if (It)
		return &*It;

	return 0x0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		OnFile
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FShaderContext_GL::OnFile(const FFilePath &ParentDirectory, const char *pName)
{
	FFilePath CompletePath = ParentDirectory;
	CompletePath.SetFilename(pName);

	if (CompletePath.GetExtension() != "glsl")
		return;

	if (LoadShader(CompletePath))
	{
#ifndef F_CONF_RELEASE
		m_ShaderFilenames.PushBack(CompletePath);
#endif
	}
	else
	{
		FTraceMsg("Failed to load shader '%s'\n", pName);
		F_BREAKPOINT;
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		LoadShader
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FShaderContext_GL::LoadShader(const FFilePath &Filename)
{
	// Read shader
	FBlockFileReader File;

	if (!File.Open(Filename))
	{
		FTraceMsg("FShaderContext_GL: '%s' not found\n", Filename.GetString().GetPtr());
		return false;
	}

	// Compute shader hash name
	FFilePath HashName(Filename);
	HashName.StripExtension();
	HashName.StripPath();

	uint32 Hash = FHash32(HashName);

	// Return if this shader already is loaded
	if (m_Shaders.Find(GetKey(Hash, 0)).IsValid())
		return false;

	// Read shader
	SShaderContent ShaderContent;
	FArray<FString> VariationFlags;
	FFilePath Path = Filename;
	Path.StripFilename();

	ParseShader(File, Path, ShaderContent);
	ParseVariationFlags(ShaderContent, VariationFlags);

	//if (Vendor == RD_VENDOR_ATI)
	//	CShaderFactory::AddGlobalDefine("D_ATI");
	//else if (Vendor == RD_VENDOR_INTEL)
	//	CShaderFactory::AddGlobalDefine("D_INTEL");
	//else if (Vendor == RD_VENDOR_NVIDIA)
	//	CShaderFactory::AddGlobalDefine("D_NVIDIA");

	// Compile base
	{
		SShader Shader;
		if (!CompileCombination(Shader, ShaderContent, 0x0))
			return false;

		uint64 Key = GetKey(Hash, 0);
		m_Shaders[Key] = Shader;
	}

	// Compile combinations
	FArray< FArrayPOD<int> > Combination = GenCombination(VariationFlags.GetSize());

	for (int i = Combination.GetSize(); i--;)
	{
		const FArrayPOD<int> &iFlags = Combination[i];

		SShader Shader;
		int32 CombinationKey = 0;
		FArray<FString> FlagCombination;

		for (int j = iFlags.GetSize(); j--;)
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

	RD_CHECKERRORS;

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CompileCombination
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FShaderContext_GL::CompileCombination(SShader &rShader, const SShaderContent &ShaderContent, const FArray<FString> *pFlagCombination)
{
	FString VertexProgramSource;
	FString FragmentProgramSource;

	VertexProgramSource += "#version 150\n";
	VertexProgramSource += "#define VERTEXPROGRAM\n";
	VertexProgramSource += "layout(std140) uniform;\n";
	VertexProgramSource += "precision highp float;\n";

	FragmentProgramSource += "#version 150\n";
	FragmentProgramSource += "#define FRAGMENTPROGRAM\n";
	FragmentProgramSource += "layout(std140) uniform;\n";
	FragmentProgramSource += "precision highp float;\n";

	if (pFlagCombination)
	{
		for (int i = pFlagCombination->GetSize(); i--;)
		{
			VertexProgramSource += "#define ";
			VertexProgramSource += (*pFlagCombination)[i];
			VertexProgramSource += "\n";
			FragmentProgramSource += "#define ";
			FragmentProgramSource += (*pFlagCombination)[i];
			FragmentProgramSource += "\n";
		}
	}

	VertexProgramSource += ShaderContent.m_VertexProgramSource;
	FragmentProgramSource += ShaderContent.m_FragmentProgramSource;

	// Compile vertex program
	int hVertexProgram = 0;

	if (VertexProgramSource.GetLength() > 0)
	{
		const char *pSource = VertexProgramSource.GetPtr();
		const int Length = VertexProgramSource.GetLength();

		hVertexProgram = glCreateShader(GL_VERTEX_SHADER);
		glShaderSource(hVertexProgram, 1, &pSource, &Length);

		if (!CompileProgram(hVertexProgram))
		{
			glDeleteShader(hVertexProgram);
			return false;
		}
	}

	// Compile fragment program
	int hFragmentProgram = 0;

	if (FragmentProgramSource.GetLength() > 0)
	{
		const char *pSource = FragmentProgramSource.GetPtr();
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
		if (hFragmentProgram != 0)
			glAttachShader(hProgram, hFragmentProgram);
		//for (int i = 0; i < VertexProgramDeps.GetSize(); i++)
		//	glAttachShader(hProgram, VertexProgramDeps[i]);
		//for (int i = 0; i < FragmentProgramDeps.GetSize(); i++)
		//	glAttachShader(hProgram, FragmentProgramDeps[i]);

		// Delete unused objects
		glDeleteShader(hVertexProgram);
		glDeleteShader(hFragmentProgram);

		// Bind attrib indices
		glBindAttribLocation(hProgram, RD_VERTEXATTRIB_POSITION,	"VPosition");
		glBindAttribLocation(hProgram, RD_VERTEXATTRIB_NORMAL,		"VNormal");
		glBindAttribLocation(hProgram, RD_VERTEXATTRIB_TANGENT,		"VTangent");
		glBindAttribLocation(hProgram, RD_VERTEXATTRIB_TEXCOORD0,	"VTexCoord0");
		glBindAttribLocation(hProgram, RD_VERTEXATTRIB_TEXCOORD1,	"VTexCoord1");
		glBindAttribLocation(hProgram, RD_VERTEXATTRIB_COLOR,		"VColor");

		// Link
		glLinkProgram(hProgram);

		// Query link status
		glGetProgramiv(hProgram, GL_LINK_STATUS, &Status);
		glGetProgramiv(hProgram, GL_INFO_LOG_LENGTH, &LogLength);

		if (!Status && LogLength > 0)
		{
			char *pLog = FNew char [LogLength + 1];

			glGetProgramInfoLog(hProgram, LogLength, 0x0, pLog);
			glDeleteProgram(hProgram);

			FTraceMsg("Shader link error: %s\n", pLog);

			F_SAFEARRAYDELETE(pLog);

			return false;
		}

		rShader.m_hProgram = hProgram;
	}

	// Setup
	SetupShaderProgram(rShader, ShaderContent);

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		ParseShader
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FShaderContext_GL::ParseShader(FInputStream &rStream, const FFilePath &Path, SShaderContent &rOutput, ESection InitialSection)
{
	FString Line;
	ESection Section = InitialSection;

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

			FFilePath NewPath = Path;
			NewPath.Concat(Filename);

			// Read file
			FBlockFileReader FileStream;

			if (!FileStream.Open(NewPath))
			{
				FTraceMsg("  error: include file '%s' not found.\n", Filename.GetPtr());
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
				rOutput.m_FragmentProgramSource += Line;
			}
			else if (Section == SECTION_VERTEXPROGRAM)
				rOutput.m_VertexProgramSource += Line;
			else if (Section == SECTION_FRAGMENTPROGRAM)
				rOutput.m_FragmentProgramSource += Line;
		}
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		CompileProgram
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FShaderContext_GL::CompileProgram(int hProgram)
{
	int Status = 0;
	int LogLength = 0;

	glCompileShader(hProgram);
	glGetShaderiv(hProgram, GL_COMPILE_STATUS, &Status);
	glGetShaderiv(hProgram, GL_INFO_LOG_LENGTH, &LogLength);

	RD_CHECKERRORS;

	if (!Status && LogLength > 0)
	{
		char *pLog = FNew char [LogLength + 1];

		glGetShaderInfoLog(hProgram, LogLength, 0x0, pLog);

		FTraceMsg("Shader compilation error: %s\n", pLog);
		F_SAFEARRAYDELETE(pLog);
	}

	RD_CHECKERRORS;

	return Status != 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ParseVariationFlags
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FShaderContext_GL::ParseVariationFlags(const SShaderContent &ShaderContent, FArray<FString> &rVariationFlags)
{
	char pName[256];

	for (int i = 0; i < ShaderContent.m_Setup.GetSize(); i++)
	{
		const FString &Line = ShaderContent.m_Setup[i];

		F_ASSERT(Line.GetLength() < 255);

		if (Line.BeginsWith("bind_variation"))
		{
			*pName = 0;

			FCStringParse(Line.GetPtr(), "%*s %s", pName);

			if (*pName)
				rVariationFlags.PushBack(pName);
		}
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetupShaderProgram
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FShaderContext_GL::SetupShaderProgram(SShader &rShader, const SShaderContent &ShaderContent)
{
	int hProgram = rShader.m_hProgram;
	char pName[256];

	for (int i = 0; i < ShaderContent.m_Setup.GetSize(); i++)
	{
		const FString &Line = ShaderContent.m_Setup[i];

		F_ASSERT(Line.GetLength() < 255);

		if (Line.BeginsWith("bind_sampler"))
		{
			int iSamplerUnit = 0;
			FCStringParse(Line.GetPtr(), "%*s %s %i", pName, &iSamplerUnit);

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
			FCStringParse(Line.GetPtr(), "%*s %s %i", pName, &iOutput);

			glBindFragDataLocation(hProgram, iOutput, pName);
		}
		else if (Line.BeginsWith("bind_uniform"))
		{
			int iBindingPoint = 0;
			FCStringParse(Line.GetPtr(), "%*s %s %i", pName, &iBindingPoint);

			int iBlock = glGetUniformBlockIndex(hProgram, pName);
			if (iBlock != GL_INVALID_INDEX)
				glUniformBlockBinding(hProgram, iBlock, iBindingPoint);
		}
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GenCombination
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FArray< FArrayPOD<int> > FShaderContext_GL::GenCombination(int n)
{
	// Horrible horrible code

	if (n > 1)
	{
		FArray< FArrayPOD<int> > res;
		FArray< FArrayPOD<int> > c = GenCombination(n-1);

		res.Append(c);

		FInplaceArray<FArrayPOD<int>, 1> a;
		a.Expand(1);
		a[0].PushBack(n-1);

		res.Append(a);

		for (int i = 0; i < c.GetSize(); i++)
		{
			FArrayPOD<int> t;
			FArrayPOD<int> b;
			b.PushBack(n-1);

			t.Append(c[i]);
			t.Append(b);

			FInplaceArray< FArrayPOD<int>, 1 > k;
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
