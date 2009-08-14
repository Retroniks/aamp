// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: shaderfactory.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <sdk/glew/glew.h>
#include <framework/base/hash.h>
#include <framework/base/file.h>
#include <framework/base/filepath.h>
#include <framework/base/streamutil.h>
#include <framework/base/basicfunctors.h>
#include <framework/render/renderdevice.h>
#include "shaderfactory.h"
#include "shader.h"

using namespace NFramework;

TArray<SShaderDesc*>	CShaderFactory::m_ShaderDescs;
TArray<CString>			CShaderFactory::m_GlobalDefines;
TArray<CString>			CShaderFactory::m_SearchDirectories;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AddDefine
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::SShaderDesc::AddDefine(const CString &s, int Value)
{
	char Str[32];
	StringSetInt(Str, 32, Value);
	AddDefine(s, Str);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AddDefine
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::SShaderDesc::AddDefine(const CString &s, fp32 Value)
{
	char Str[32];
	StringSetFloat(Str, 32, Value);
	AddDefine(s, Str);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AddDefine
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::SShaderDesc::AddDefine(const CString &s, const char *pValue /*= 0x0*/)
{
	m_Defines.PushBack(s);

	if (pValue)
	{
		m_Defines.GetLast() += " ";	
		m_Defines.GetLast() += pValue;	
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	operator ==
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool NFramework::SShaderDesc::operator == (const SShaderDesc &Other)
{
	bool bEqual = m_Filename == Other.m_Filename &&
		m_Defines == Other.m_Defines &&
		m_Dependencies == Other.m_Dependencies;

	if (bEqual)
	{
		F_ASSERT(m_bLink == Other.m_bLink);
	}

	return bEqual;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Clear
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CShaderFactory::Clear()
{
	for (int i = 0; i < m_ShaderDescs.GetSize(); i++)
	{
		delete m_ShaderDescs[i]->m_pShader;
		delete m_ShaderDescs[i];
	}

	m_ShaderDescs.ClearAndDeallocate();
	m_GlobalDefines.ClearAndDeallocate();
	m_SearchDirectories.ClearAndDeallocate();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Create
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CShader* NFramework::CShaderFactory::Create(const SShaderDesc &Desc)
{
	SShaderDesc *pMatchingDesc = FindMatchingShaderDesc(&Desc);

	if (pMatchingDesc == 0x0)
		pMatchingDesc = AddShaderDesc(&Desc);

	if (pMatchingDesc->m_pShader)
		return pMatchingDesc->m_pShader;

	CompileShaderDesc(pMatchingDesc);

	return pMatchingDesc->m_pShader;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CompileShaderDesc
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CShader* NFramework::CShaderFactory::CompileShaderDesc(SShaderDesc *pDesc)
{
	// Compile dependencies
	TPodArray<int> VertexProgramDeps;
	TPodArray<int> FragmentProgramDeps;

	for (int i = 0; i < pDesc->m_Dependencies.GetSize(); i++)
	{
		const CString &Dependency = pDesc->m_Dependencies[i];

		SShaderDesc *pDepDesc = FindMatchingShaderDesc(Dependency);
		F_ASSERT2(pDepDesc != 0x0, "Dependency not found");

		if (pDepDesc->m_pShader == 0x0)
			CompileShaderDesc(pDepDesc);

		F_ASSERT2(pDepDesc->m_pShader->m_glProgram == 0, "You can not have a dependency on another program");

		if (pDepDesc->m_pShader->m_glVertexProgram != 0)
			VertexProgramDeps.PushBack(pDepDesc->m_pShader->m_glVertexProgram);
		if (pDepDesc->m_pShader->m_glFragmentProgram != 0)
			FragmentProgramDeps.PushBack(pDepDesc->m_pShader->m_glFragmentProgram);
	}

	// Compile
	bool bCompileOK = CompileShader(pDesc, VertexProgramDeps, FragmentProgramDeps);

	if (!bCompileOK)
	{
		F_TRACE("'%s' failed with the above errors.\n", pDesc->m_Filename.GetPtr());
		F_BREAKPOINT();
	}

	return pDesc->m_pShader;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AddShaderDesc
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
SShaderDesc* NFramework::CShaderFactory::AddShaderDesc(const SShaderDesc *pDesc)
{
	m_ShaderDescs.PushBack(new SShaderDesc(*pDesc));
	return m_ShaderDescs.GetLast();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FindMatchingShaderDesc
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
SShaderDesc* NFramework::CShaderFactory::FindMatchingShaderDesc(const SShaderDesc *pDesc)
{
	for (int i = 0; i < m_ShaderDescs.GetSize(); i++)
	{
		if (*m_ShaderDescs[i] == *pDesc)
			return m_ShaderDescs[i];
	}

	return 0x0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FindMatchingShaderDesc
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
SShaderDesc* NFramework::CShaderFactory::FindMatchingShaderDesc(const CString &Filename)
{
	for (int i = 0; i < m_ShaderDescs.GetSize(); i++)
	{
		if (m_ShaderDescs[i]->m_Filename == Filename)
			return m_ShaderDescs[i];
	}

	return 0x0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	RecompileAll
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CShaderFactory::RecompileAll()
{
	for (int i = 0; i < m_ShaderDescs.GetSize(); i++)
		CompileShaderDesc(m_ShaderDescs[i]);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AddGlobalDefine
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CShaderFactory::AddGlobalDefine(const CString &Define)
{
	m_GlobalDefines.PushBack(Define);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CompileShader
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool NFramework::CShaderFactory::CompileShader(SShaderDesc *pDesc, const TPodArray<int> &VertexProgramDeps, const TPodArray<int> &FragmentProgramDeps)
{
	CFileReader File;
	CString CompleteFilename;

	for (int i = m_SearchDirectories.GetSize(); i--;)
	{
		CompleteFilename = m_SearchDirectories[i] + pDesc->m_Filename;

		if (File.Open(CompleteFilename.GetPtr()))
			break;
	}

	if (!File.IsReady())
	{
		F_TRACE("CShaderFactory: '%s' not found\n", pDesc->m_Filename.GetPtr());
		return false;
	}

	SParserOutput ParserOutput;
	CFilePath Path = CompleteFilename;
	Path.StripFilename();

	ReadFile(File, Path, ParserOutput);

	// Create shader
	if (pDesc->m_pShader)
	{
		pDesc->m_pShader->~CShader();
		*pDesc->m_pShader = CShader();
	}
	else
		pDesc->m_pShader = new CShader;

	// Defines
	TArray<CString> Defines = m_GlobalDefines;
	Defines.Append(pDesc->m_Defines);

	for (int i = Defines.GetSize(); i--;)
	{
		CString Define = "#define " + Defines[i] + "\n";

		if (!ParserOutput.m_VertexProgram.IsEmpty())
			ParserOutput.m_VertexProgram = Define + ParserOutput.m_VertexProgram;
		if (!ParserOutput.m_FragmentProgram.IsEmpty())
			ParserOutput.m_FragmentProgram = Define + ParserOutput.m_FragmentProgram;
	}

	if (!ParserOutput.m_VertexProgram.IsEmpty())
	{
		ParserOutput.m_VertexProgram = "precision mediump float;\n" + ParserOutput.m_VertexProgram;
		ParserOutput.m_VertexProgram = "#define VERTEXPROGRAM\n" + ParserOutput.m_VertexProgram;
		ParserOutput.m_VertexProgram = "#version 130\n" + ParserOutput.m_VertexProgram;
	}
	if (!ParserOutput.m_FragmentProgram.IsEmpty())
	{
		ParserOutput.m_FragmentProgram = "precision mediump float;\n" + ParserOutput.m_FragmentProgram;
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

		if (!CompileShader(hVertexProgram))
		{
			glDeleteShader(hVertexProgram);
			return false;
		}

		if (pDesc->m_bLink == false)
			pDesc->m_pShader->m_glVertexProgram = hVertexProgram;
	}

	// Compile fragment program
	int hFragmentProgram = 0;

	if (ParserOutput.m_FragmentProgram.GetLength() > 0)
	{
		const char *pSource = ParserOutput.m_FragmentProgram.GetPtr();
		const int Length = ParserOutput.m_FragmentProgram.GetLength();

		hFragmentProgram = glCreateShader(GL_FRAGMENT_SHADER);
		glShaderSource(hFragmentProgram, 1, &pSource, &Length);

		if (!CompileShader(hFragmentProgram))
		{
			glDeleteShader(hFragmentProgram);
			return false;
		}

		if (pDesc->m_bLink == false)
			pDesc->m_pShader->m_glFragmentProgram = hFragmentProgram;
	}

	// Link
	if (pDesc->m_bLink)
	{
		int Status;
		int LogLength;
		int hProgram = glCreateProgram();

		// Attach programs
		if (hVertexProgram != 0)
			glAttachShader(hProgram, hVertexProgram);
		if (hFragmentProgram != 0)
			glAttachShader(hProgram, hFragmentProgram);
		for (int i = 0; i < VertexProgramDeps.GetSize(); i++)
			glAttachShader(hProgram, VertexProgramDeps[i]);
		for (int i = 0; i < FragmentProgramDeps.GetSize(); i++)
			glAttachShader(hProgram, FragmentProgramDeps[i]);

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
//		glBindFragDataLocation(hProgram, 0, "gl_FragColor");
//		glBindFragDataLocation(hProgram, 1, "OutColor1");
//		glBindFragDataLocation(hProgram, 2, "OutColor2");
//		glBindFragDataLocation(hProgram, 3, "OutColor3");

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

		F_ASSERT(pDesc->m_pShader->m_glVertexProgram == 0);
		F_ASSERT(pDesc->m_pShader->m_glFragmentProgram == 0);

		pDesc->m_pShader->m_glProgram = hProgram;
	}

	// Setup
	SetupShader(pDesc, ParserOutput);

	RD_CHECKERRORS();

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetupShader
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CShaderFactory::SetupShader(SShaderDesc *pDesc, const SParserOutput &ParserOutput)
{
	CShader *pShader = pDesc->m_pShader;

	int hProgram = pShader->m_glProgram;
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
			pShader->m_glUniforms[pShader->m_nUniforms++] = hUniform;
		}
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AddSearchDirectory
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CShaderFactory::AddSearchDirectory(const CString &Path)
{
	m_SearchDirectories.PushBack(Path);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CompileShader
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CShaderFactory::CompileShader(int hShader)
{
	int Status;
	int LogLength;

	glCompileShader(hShader);
	glGetShaderiv(hShader, GL_COMPILE_STATUS, &Status);
	glGetShaderiv(hShader, GL_INFO_LOG_LENGTH, &LogLength);

	RD_CHECKERRORS();

	if (!Status && LogLength > 0)
	{
		char *pLog = new char [LogLength + 1];

		glGetShaderInfoLog(hShader, LogLength, 0x0, pLog);

		F_TRACE("Shader compilation error: %s\n", pLog);
		F_SAFEARRAYDELETE(pLog);
	}

	RD_CHECKERRORS();

	return Status != 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ReadFile
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CShaderFactory::ReadFile(CInputStream &Stream, const CFilePath &Path, SParserOutput &rData, ESection InitialSection)
{
	CString Line;
	ESection Section = InitialSection;

	// Read file
	while (!Stream.IsEOF())
	{
		NStreamUtil::ReadLine(Stream, Line);

		// #include
		if (Line.BeginsWith("#include "))
		{
			CString Filename = Line;
			Filename.Replace("#include ", "");
			Filename.RemoveAll('"');

			CFilePath NewPath = Path;
			NewPath.Concat(Filename);

			// Read file
			CFileReader FileStream;

			if (!FileStream.Open(NewPath))
			{
				F_TRACE("  error: include file '%s' not found.\n", Filename.GetPtr());
				F_ASSERT(false);
				continue;
			}

			ReadFile(FileStream, Path, rData, Section);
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
			rData.m_Setup.PushBack(Line);
		}
		else
		{
			Line += '\n';

			if (Section == SECTION_ALLPROGRAM)
			{
				rData.m_VertexProgram += Line;
				rData.m_FragmentProgram += Line;
			}
			else if (Section == SECTION_VERTEXPROGRAM)
				rData.m_VertexProgram += Line;
			else if (Section == SECTION_FRAGMENTPROGRAM)
				rData.m_FragmentProgram += Line;
		}
	}
}
