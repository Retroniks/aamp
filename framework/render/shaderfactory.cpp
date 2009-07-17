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
SShaderDesc& NFramework::SShaderDesc::AddDefine(const CString &s, int Value)
{
	char Str[32];
	StringSetInt(Str, 32, Value);
	AddDefine(s, Str);

	return *this;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AddDefine
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
SShaderDesc& NFramework::SShaderDesc::AddDefine(const CString &s, fp32 Value)
{
	char Str[32];
	StringSetFloat(Str, 32, Value);
	AddDefine(s, Str);

	return *this;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AddDefine
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
SShaderDesc& NFramework::SShaderDesc::AddDefine(const CString &s, const char *pValue /*= 0x0*/)
{
	m_Defines.PushBack(s);

	if (pValue)
	{
		m_Defines.GetLast() += " ";	
		m_Defines.GetLast() += pValue;	
	}

	return *this;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	operator ==
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool NFramework::SShaderDesc::operator == (const SShaderDesc &Other)
{
	bool Equal = m_Filename == Other.m_Filename &&
		m_Defines == Other.m_Defines &&
		m_Dependencies == Other.m_Dependencies;

	if (Equal)
	{
		F_ASSERT(m_bLink == Other.m_bLink);
	}

	return Equal;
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
	TPodArray<int> VertexShaderDeps;
	TPodArray<int> FragmentShaderDeps;

	for (int i = 0; i < pDesc->m_Dependencies.GetSize(); i++)
	{
		const CString &Dependency = pDesc->m_Dependencies[i];

		SShaderDesc *pDepDesc = FindMatchingShaderDesc(Dependency);
		F_ASSERT2(pDepDesc != 0x0, "Dependency descriptor not found");

		if (pDepDesc->m_pShader == 0x0)
			CompileShaderDesc(pDepDesc);

		F_ASSERT2(pDepDesc->m_pShader->m_hProgram == 0, "You can not have a dependency on another program");

		if (pDepDesc->m_pShader->m_hVertexShader != 0)
			VertexShaderDeps.PushBack(pDepDesc->m_pShader->m_hVertexShader);
		if (pDepDesc->m_pShader->m_hFragmentShader != 0)
			FragmentShaderDeps.PushBack(pDepDesc->m_pShader->m_hFragmentShader);
	}

	// Complie
	bool bCompileOK = CompileShader(pDesc, VertexShaderDeps, FragmentShaderDeps);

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
bool NFramework::CShaderFactory::CompileShader(SShaderDesc *pDesc, const TPodArray<int> &VertexShaderDeps, const TPodArray<int> &FragmentShaderDeps)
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

	CString VertexShaderData;
	CString FragmentShaderData;
	CFilePath Path = CompleteFilename;
	Path.StripFilename();

	ReadFile(File, Path, VertexShaderData, FragmentShaderData);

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
	Defines.Concat(pDesc->m_Defines);

	for (int i = Defines.GetSize(); i--;)
	{
		CString Define = "#define " + Defines[i] + "\n";

		if (!VertexShaderData.IsEmpty())
			VertexShaderData = Define + VertexShaderData;

		if (!FragmentShaderData.IsEmpty())
			FragmentShaderData = Define + FragmentShaderData;
	}

	if (!VertexShaderData.IsEmpty())
	{
		VertexShaderData = "#define VERTEX_SHADER\n" + VertexShaderData;
		VertexShaderData = "#version 130\n" + VertexShaderData;
	}
	if (!FragmentShaderData.IsEmpty())
	{
		FragmentShaderData = "#define FRAGMENT_SHADER\n" + FragmentShaderData;
		FragmentShaderData = "#version 130\n" + FragmentShaderData;
	}

	// Compile Vertex Shader
	int hVertexShader = 0;

	if (VertexShaderData.GetLength() > 0)
	{
		const char *pSource = VertexShaderData.GetPtr();
		const int Length = VertexShaderData.GetLength();

		hVertexShader = glCreateShader(GL_VERTEX_SHADER);
		glShaderSource(hVertexShader, 1, &pSource, &Length);

		if (!CompileShader(hVertexShader))
		{
			glDeleteShader(hVertexShader);
			return false;
		}

		if (pDesc->m_bLink == false)
			pDesc->m_pShader->m_hVertexShader = hVertexShader;
	}

	// Compile Fragment Shader
	int hFragmentShader = 0;

	if (FragmentShaderData.GetLength() > 0)
	{
		const char *pSource = FragmentShaderData.GetPtr();
		const int Length = FragmentShaderData.GetLength();

		hFragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
		glShaderSource(hFragmentShader, 1, &pSource, &Length);

		if (!CompileShader(hFragmentShader))
		{
			glDeleteShader(hFragmentShader);
			return false;
		}

		if (pDesc->m_bLink == false)
			pDesc->m_pShader->m_hFragmentShader = hFragmentShader;
	}

	// Link
	if (pDesc->m_bLink)
	{
		int Status;
		int LogLength;
		int hProgram = glCreateProgram();

		// Attach shaders
		if (hVertexShader != 0)
			glAttachShader(hProgram, hVertexShader);
		if (hFragmentShader != 0)
			glAttachShader(hProgram, hFragmentShader);
		for (int i = 0; i < VertexShaderDeps.GetSize(); i++)
			glAttachShader(hProgram, VertexShaderDeps[i]);
		for (int i = 0; i < FragmentShaderDeps.GetSize(); i++)
			glAttachShader(hProgram, FragmentShaderDeps[i]);

		// Delete unused objects
		glDeleteShader(hVertexShader);
		glDeleteShader(hFragmentShader);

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
			char *pLog = new char [LogLength + 1];

			glGetProgramInfoLog(hProgram, LogLength, 0x0, pLog);
			glDeleteProgram(hProgram);

			F_TRACE("Shader link error: %s\n", pLog);

			F_SAFEARRAYDELETE(pLog);

			return false;
		}

		F_ASSERT(pDesc->m_pShader->m_hVertexShader == 0);
		F_ASSERT(pDesc->m_pShader->m_hFragmentShader == 0);

		pDesc->m_pShader->m_hProgram = hProgram;
	}

	RD_CHECKERRORS();

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		AddSearchDirectory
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
void CShaderFactory::ReadFile(CInputStream &Stream, const CFilePath &Path, CString &rVertexShader, CString &rFragmentShader, ESection InitialSection)
{
	CString Line;

	ESection CurrentSection = InitialSection;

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

			ReadFile(FileStream, Path, rVertexShader, rFragmentShader, CurrentSection);
		}
		// Vertex Shader
		else if (Line == "#vertexshader")
		{
			CurrentSection = SECTION_VERTEXSHADER;
		}
		// Fragment Shader
		else if (Line == "#fragmentshader")
		{
			CurrentSection = SECTION_FRAGMENTSHADER;
		}
		else
		{
			Line += '\n';

			if (CurrentSection == SECTION_SHARED)
			{
				rVertexShader += Line;
				rFragmentShader += Line;
			}
			else if (CurrentSection == SECTION_VERTEXSHADER)
				rVertexShader += Line;
			else if (CurrentSection == SECTION_FRAGMENTSHADER)
				rFragmentShader += Line;
		}
	}
}
