// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: shaderfactory.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <glew/glew.h>

#include <framework/base/hash.h>
#include <framework/base/file.h>
#include <framework/base/filepath.h>
#include <framework/base/streamutil.h>
#include <framework/base/basicfunctors.h>
#include <framework/graphics/graphicsdevice.h>
#include "shaderfactory.h"
#include "shader.h"

using namespace NFramework;

CString					CShaderFactory::m_RootDirectory;
TArray<CString>			CShaderFactory::m_GlobalDefines;
TArray<SShaderDesc*>	CShaderFactory::m_ShaderDescs;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AddDefine
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::SShaderDesc::AddDefine(const CString &s, int Value)
{
	char Str[32];
	StringSetInt(Str, 32, Value);
	AddDefine(s, Str);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AddDefine
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::SShaderDesc::AddDefine(const CString &s, fp32 Value)
{
	char Str[32];
	StringSetFloat(Str, 32, Value);
	AddDefine(s, Str);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AddDefine
// Description: None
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
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool NFramework::SShaderDesc::operator == (const SShaderDesc &Other)
{
	bool Equal = m_Filename == Other.m_Filename &&
		m_Defines == Other.m_Defines &&
		m_Dependencies == Other.m_Dependencies;

	if (Equal)
	{
		FW_ASSERT(m_bLink == Other.m_bLink);
	}

	return Equal;
}

//////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Initialize
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CShaderFactory::Initialize(const CString &RootDirectory)
{
	m_RootDirectory = RootDirectory;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Finalize
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CShaderFactory::Finalize()
{
	for (int i = 0; i < m_ShaderDescs.GetSize(); i++)
	{
		delete m_ShaderDescs[i]->m_pShader;
		delete m_ShaderDescs[i];
	}

	m_ShaderDescs.ClearAndDeallocate();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Create
// Description: None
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
// Description: None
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
		FW_ASSERT_MSG(pDepDesc != 0x0, "Dependency descriptor not found");

		if (pDepDesc->m_pShader == 0x0)
			CompileShaderDesc(pDepDesc);

		FW_ASSERT_MSG(pDepDesc->m_pShader->GetProgramHandle() == 0, "You can not have a dependency on another program");

		if (pDepDesc->m_pShader->m_hVertexShader != 0)
			VertexShaderDeps.PushBack(pDepDesc->m_pShader->m_hVertexShader);
		if (pDepDesc->m_pShader->m_hFragmentShader != 0)
			FragmentShaderDeps.PushBack(pDepDesc->m_pShader->m_hFragmentShader);
	}

	// Complie
	bool bCompileOK = CompileShader(pDesc, VertexShaderDeps, FragmentShaderDeps);
	FW_ASSERT_MSG(bCompileOK, "Shader compilation failed");

	return pDesc->m_pShader;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AddShaderDesc
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
SShaderDesc* NFramework::CShaderFactory::AddShaderDesc(const SShaderDesc *pDesc)
{
	m_ShaderDescs.PushBack(new SShaderDesc(*pDesc));
	return m_ShaderDescs.GetLast();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FindMatchingShaderDesc
// Description: None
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
// Description: None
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
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CShaderFactory::RecompileAll()
{
	NGraphicsKit::SetShader(0);

	for (int i = 0; i < m_ShaderDescs.GetSize(); i++)
		CompileShaderDesc(m_ShaderDescs[i]);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AddGlobalDefine
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CShaderFactory::AddGlobalDefine(const CString &Define)
{
	m_GlobalDefines.PushBack(Define);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CompileShader
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool NFramework::CShaderFactory::CompileShader(SShaderDesc *pDesc, const TPodArray<int> &VertexShaderDeps, const TPodArray<int> &FragmentShaderDeps)
{
	CString Filename = m_RootDirectory + pDesc->m_Filename;
	CFileReader File(Filename.GetPointer());

	if (!File.IsReady())
	{
		FW_TRACE("CShaderFactory: '%s' not found\n", Filename.GetPointer());
		return false;
	}

	CString VertexShaderData;
	CString FragmentShaderData;
	CFilePath Path = Filename;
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
	for (int i = 0; i < pDesc->m_Defines.GetSize(); i++)
	{
		CString Define = "#define " + pDesc->m_Defines[i] + "\n";

		if (!VertexShaderData.IsEmpty())
			VertexShaderData = Define + VertexShaderData;

		if (!FragmentShaderData.IsEmpty())
			FragmentShaderData = Define + FragmentShaderData;
	}

	if (!VertexShaderData.IsEmpty())
	{
		VertexShaderData = "#define VERTEX_SHADER\n" + VertexShaderData;
		VertexShaderData = "#version 120\n" + VertexShaderData;
	}
	if (!FragmentShaderData.IsEmpty())
	{
		FragmentShaderData = "#define FRAGMENT_SHADER\n" + FragmentShaderData;
		FragmentShaderData = "#version 120\n" + FragmentShaderData;
	}

	// Compile Vertex Shader
	int hVertexShader = 0;

	if (VertexShaderData.GetLength() > 0)
	{
		const char *pSource = VertexShaderData.GetPointer();
		const int Length = VertexShaderData.GetLength();

		hVertexShader = glCreateShaderObjectARB(GL_VERTEX_SHADER_ARB);
		glShaderSourceARB(hVertexShader, 1, &pSource, &Length);

		if (!CompileShader(hVertexShader))
		{
			glDeleteObjectARB(hVertexShader);
			return false;
		}

		if (pDesc->m_bLink == false)
			pDesc->m_pShader->m_hVertexShader = hVertexShader;
	}

	// Compile Fragment Shader
	int hFragmentShader = 0;

	if (FragmentShaderData.GetLength() > 0)
	{
		const char *pSource = FragmentShaderData.GetPointer();
		const int Length = FragmentShaderData.GetLength();

		hFragmentShader = glCreateShaderObjectARB(GL_FRAGMENT_SHADER_ARB);
		glShaderSourceARB(hFragmentShader, 1, &pSource, &Length);

		if (!CompileShader(hFragmentShader))
		{
			glDeleteObjectARB(hFragmentShader);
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
		int hProgram = glCreateProgramObjectARB();

		// Attach shaders
		if (hVertexShader != 0)
			glAttachObjectARB(hProgram, hVertexShader);
		if (hFragmentShader != 0)
			glAttachObjectARB(hProgram, hFragmentShader);
		for (int i = 0; i < VertexShaderDeps.GetSize(); i++)
			glAttachObjectARB(hProgram, VertexShaderDeps[i]);
		for (int i = 0; i < FragmentShaderDeps.GetSize(); i++)
			glAttachObjectARB(hProgram, FragmentShaderDeps[i]);

		// Delete unused objects
		glDeleteObjectARB(hVertexShader);
		glDeleteObjectARB(hFragmentShader);

		// Link
		glLinkProgramARB(hProgram);

		// Query link status
		glGetObjectParameterivARB(hProgram, GL_OBJECT_LINK_STATUS_ARB, &Status);
		glGetObjectParameterivARB(hProgram, GL_OBJECT_INFO_LOG_LENGTH_ARB, &LogLength);

		if (!Status && LogLength > 0)
		{
			char *pLog = new char [LogLength + 1];

			glGetInfoLogARB(hProgram, LogLength, 0x0, pLog);
			glDeleteObjectARB(hProgram);

			FW_TRACE("Shader link error: %s\n", pLog);

			FW_SAFEARRAYDELETE(pLog);

			return false;
		}

		FW_ASSERT(pDesc->m_pShader->m_hVertexShader == 0);
		FW_ASSERT(pDesc->m_pShader->m_hFragmentShader == 0);

		pDesc->m_pShader->m_hProgram = hProgram;
	}

	NGraphicsKit::CheckError();

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CompileShader
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CShaderFactory::CompileShader(int hShader)
{
	int Status;
	int LogLength;

	glCompileShaderARB(hShader);
	glGetObjectParameterivARB(hShader, GL_OBJECT_COMPILE_STATUS_ARB, &Status);
	glGetObjectParameterivARB(hShader, GL_OBJECT_INFO_LOG_LENGTH_ARB, &LogLength);

	NGraphicsKit::CheckError();

	if (!Status && LogLength > 0)
	{
		char *pLog = new char [LogLength + 1];

		glGetInfoLogARB(hShader, LogLength, 0x0, pLog);

		FW_TRACE("Shader compilation error: %s\n", pLog);
		FW_SAFEARRAYDELETE(pLog);
	}

	NGraphicsKit::CheckError();

	return Status != 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ReadFile
// Description: None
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
				FW_TRACE("  error: include file '%s' not found.\n", Filename.GetPointer());
				FW_ASSERT(false);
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
