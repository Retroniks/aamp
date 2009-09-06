// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: shadercontext_gl.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/filepath.h>

using namespace NFramework;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		CShaderContext_GL
// Description: OpenGL Shader Context
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class CShaderContext_GL : public CTraverseCallback
{
	enum ESection
	{
		SECTION_VOID,
		SECTION_SETUP,
		SECTION_ALLPROGRAM,
		SECTION_VERTEXPROGRAM,
		SECTION_FRAGMENTPROGRAM
	};

	struct SShader
	{
		uint m_glShader;
		int8 m_nUniforms;
		int16 m_glUniforms[RD_MAX_SHADERUNIFORM];
	};

	struct SParserOutput
	{
		CString m_VertexProgram;
		CString m_FragmentProgram;
		TArray<CString> m_Setup;
	};

public:
	CShaderContext_GL();
	~CShaderContext_GL() { }

	void LoadShaders(const char *pPath);

	void GetShader(int32 Hash);
	void GetShader(const char *pName);

	void OnFile(const CFilePath &ParentDirectory, const char *pName);

	bool LoadShader(const CFilePath &Filename, SShader &);
	void ReadShader(CInputStream &, const CFilePath &, SParserOutput &, ESection = SECTION_VOID);
	void SetupShader(SShader &, const SParserOutput &);
	bool CompileProgram(int hProgram);

private:
	TMap<int32, SShader> m_Shaders;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		CShaderContext_GL
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CShaderContext_GL::CShaderContext_GL()
{
	m_Shaders.Reserve(512);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		LoadShaders
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CShaderContext_GL::LoadShaders(const char *pPath)
{
	OS_TraverseDirectory(pPath, false, this);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		OnFile
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CShaderContext_GL::OnFile(const CFilePath &ParentDirectory, const char *pName)
{
	SShader Shader;

	CFilePath HashName(pName);
	HashName.StripExtension();

	CFilePath CompletePath = ParentDirectory;
	CompletePath.SetFilename(pName);

	if (LoadShader(CompletePath, Shader))
	{
		int32 ShaderHash = Hash32(HashName);
		m_Shaders[ShaderHash] = Shader;
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		LoadShader
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CShaderContext_GL::LoadShader(const CFilePath &Filename, SShader &rShader)
{
	rShader.m_glShader = 0;

	// Read shader
	CBufferedFileReader File;
	CString CompleteFilename;

	if (!File.Open(Filename))
	{
		F_TRACE("CShaderContext_GL: '%s' not found\n", Filename.GetString().GetPtr());
		return false;
	}

	SParserOutput ParserOutput;
	CFilePath Path = CompleteFilename;
	Path.StripFilename();

	ReadShader(File, Path, ParserOutput);

	// Defines
	//TArray<CString> Defines = m_GlobalDefines;
	//Defines.Append(pDesc->m_Defines);

	//for (int i = Defines.GetSize(); i--;)
	//{
	//	CString Define = "#define " + Defines[i] + "\n";

	//	if (!ParserOutput.m_VertexProgram.IsEmpty())
	//		ParserOutput.m_VertexProgram = Define + ParserOutput.m_VertexProgram;
	//	if (!ParserOutput.m_FragmentProgram.IsEmpty())
	//		ParserOutput.m_FragmentProgram = Define + ParserOutput.m_FragmentProgram;
	//}

	if (!ParserOutput.m_VertexProgram.IsEmpty())
	{
		ParserOutput.m_VertexProgram = "precision highp float;\n" + ParserOutput.m_VertexProgram;
		ParserOutput.m_VertexProgram = "#define VERTEXPROGRAM\n" + ParserOutput.m_VertexProgram;
		ParserOutput.m_VertexProgram = "#version 130\n" + ParserOutput.m_VertexProgram;
	}
	if (!ParserOutput.m_FragmentProgram.IsEmpty())
	{
		ParserOutput.m_FragmentProgram = "precision highp float;\n" + ParserOutput.m_FragmentProgram;
		ParserOutput.m_FragmentProgram = "#define FRAGMENTPROGRAM\n" + ParserOutput.m_FragmentProgram;
		ParserOutput.m_FragmentProgram = "#version 130\n" + ParserOutput.m_FragmentProgram;
	}

	// Compile vertex program
	int hVertexProgram = 0;

	if (ParserOutput.m_VertexProgram.GetLength() > 0)
	{
		const char *pSource = ParserOutput.m_VertexProgram.GetPtr();
		const int Length = ParserOutput.m_VertexProgram.GetLength();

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

	if (ParserOutput.m_FragmentProgram.GetLength() > 0)
	{
		const char *pSource = ParserOutput.m_FragmentProgram.GetPtr();
		const int Length = ParserOutput.m_FragmentProgram.GetLength();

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

		// Bind color outputs
		//glBindFragDataLocation(hProgram, 0, "gl_FragColor");
		//glBindFragDataLocation(hProgram, 1, "OutColor1");
		//glBindFragDataLocation(hProgram, 2, "OutColor2");
		//glBindFragDataLocation(hProgram, 3, "OutColor3");

		// Link
		glLinkProgram(hProgram);

		// Query link status
		glGetProgramiv(hProgram, GL_LINK_STATUS, &Status);
		glGetProgramiv(hProgram, GL_INFO_LOG_LENGTH, &LogLength);

		if (!Status && LogLength > 0)
		{
			char *pLog = new char [LogLength + 1];

			glGetProgramInfoLog(hProgram, LogLength, 0x0, pLog);
			glDeleteProgram(hProgram);

			F_TRACE("Shader link error: %s\n", pLog);

			F_SAFEARRAYDELETE(pLog);

			return false;
		}

		rShader.m_glShader = hProgram;
	}

	// Setup
	SetupShader(rShader, ParserOutput);

	RD_CHECKERRORS();

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		ReadShader
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CShaderContext_GL::ReadShader(CInputStream &rStream, const CFilePath &Path, SParserOutput &rOutput, ESection InitialSection)
{
	CString Line;
	ESection Section = InitialSection;

	// Read file
	while (!rStream.IsEOF())
	{
		NStreamUtil::ReadLine(rStream, Line);

		// #include
		if (Line.BeginsWith("#include "))
		{
			CString Filename = Line;
			Filename.Replace("#include ", "");
			Filename.RemoveAll('"');

			CFilePath NewPath = Path;
			NewPath.Concat(Filename);

			// Read file
			CBufferedFileReader FileStream;

			if (!FileStream.Open(NewPath))
			{
				F_TRACE("  error: include file '%s' not found.\n", Filename.GetPtr());
				F_ASSERT(false);
				continue;
			}

			ReadShader(FileStream, Path, rOutput, Section);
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
				rOutput.m_VertexProgram += Line;
				rOutput.m_FragmentProgram += Line;
			}
			else if (Section == SECTION_VERTEXPROGRAM)
				rOutput.m_VertexProgram += Line;
			else if (Section == SECTION_FRAGMENTPROGRAM)
				rOutput.m_FragmentProgram += Line;
		}
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		CompileProgram
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CShaderContext_GL::CompileProgram(int hProgram)
{
	int Status = 0;
	int LogLength = 0;

	glCompileShader(hProgram);
	glGetShaderiv(hProgram, GL_COMPILE_STATUS, &Status);
	glGetShaderiv(hProgram, GL_INFO_LOG_LENGTH, &LogLength);

	RD_CHECKERRORS();

	if (!Status && LogLength > 0)
	{
		char *pLog = new char [LogLength + 1];

		glGetShaderInfoLog(hProgram, LogLength, 0x0, pLog);

		F_TRACE("Shader compilation error: %s\n", pLog);
		F_SAFEARRAYDELETE(pLog);
	}

	RD_CHECKERRORS();

	return Status != 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetupShader
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CShaderContext_GL::SetupShader(SShader &rShader, const SParserOutput &ParserOutput)
{
	int hProgram = rShader.m_glShader;
	int iSamplerUnit = 0;
	char pName[128];

	for (int i = 0; i < ParserOutput.m_Setup.GetSize(); i++)
	{
		const CString &Line = ParserOutput.m_Setup[i];

		if (Line.BeginsWith("bind_sampler"))
		{
			StringParse(Line.GetPtr(), "%*s %s %i", pName, &iSamplerUnit);

			int hUniform = glGetUniformLocation(hProgram, pName);
			if (hUniform != -1)
			{
				glUseProgram(hProgram);
				glUniform1i(hUniform, iSamplerUnit);
			}
		}
		else if (Line.BeginsWith("bind_uniform"))
		{
			StringParse(Line.GetPtr(), "%*s %s", pName);

			int hUniform = glGetUniformLocation(hProgram, pName);
			rShader.m_glUniforms[rShader.m_nUniforms++] = hUniform;
		}
	}
}
