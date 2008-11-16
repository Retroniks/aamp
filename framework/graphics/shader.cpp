// ----------------------------------------------------------------
// File: shader.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <glew/glew.h>

#include <framework/base/log.h>
#include <framework/base/file.h>
#include <framework/base/string.h>
#include <framework/base/filepath.h>
#include <framework/base/ramstream.h>
#include <framework/base/streamutil.h>
#include <framework/math/mat4.h>
#include <framework/graphics/graphicsdevice.h>
#include "shader.h"

using namespace NFramework;

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CShader::CShader()
{
	m_Ready = false;
	m_hProgram = 0;
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CShader::~CShader()
{
	Destroy();
}

// ----------------------------------------------------------------
// Name:		Destroy
// Description: None
// ----------------------------------------------------------------
void CShader::Destroy()
{
	glDeleteObjectARB(m_hProgram);
	m_hProgram = 0;
}

// ----------------------------------------------------------------
// Name:		CompileShader
// Description: None
// ----------------------------------------------------------------
bool CShader::CompileShader(int hShader)
{
	int Status, LogLength;

	glCompileShaderARB(hShader);
	glGetObjectParameterivARB(hShader, GL_OBJECT_COMPILE_STATUS_ARB, &Status);
	glGetObjectParameterivARB(hShader, GL_OBJECT_INFO_LOG_LENGTH_ARB, &LogLength);

	NGraphics::CheckError();

	if (!Status && LogLength)
	{
		char *pLog = new char [LogLength + 1];

		glGetInfoLogARB(hShader, LogLength, 0x0, pLog);

		CLog::Write("Shader compilation error: %s\n", pLog);
		SafeArrayDelete(pLog);

		DebugBreak();
	}

	NGraphics::CheckError();

	return Status;
}

// ----------------------------------------------------------------
// Name:		LinkProgram
// Description: None
// ----------------------------------------------------------------
bool CShader::LinkProgram()
{
	int Status, LogLength;

	m_hProgram = glCreateProgramObjectARB();

	// Attach shaders
	for (int i = 0; i < m_VertexShaders.GetSize(); i++)
	{
		glAttachObjectARB(m_hProgram, m_VertexShaders[i]);
		glDeleteObjectARB(m_VertexShaders[i]);
	}

	for (int i = 0; i < m_FragmentShaders.GetSize(); i++)
	{
		glAttachObjectARB(m_hProgram, m_FragmentShaders[i]);
		glDeleteObjectARB(m_FragmentShaders[i]);
	}

	m_VertexShaders.ClearAndDeallocate();
	m_FragmentShaders.ClearAndDeallocate();

	glLinkProgramARB(m_hProgram);
	glGetObjectParameterivARB(m_hProgram, GL_OBJECT_LINK_STATUS_ARB, &Status);
	glGetObjectParameterivARB(m_hProgram, GL_OBJECT_INFO_LOG_LENGTH_ARB, &LogLength);

	if (!Status && LogLength)
	{
		char *pLog = new char [LogLength + 1];

		glGetInfoLogARB(m_hProgram, LogLength, 0x0, pLog);

		CLog::Write("Shader link error: %s\n", pLog);
		SafeArrayDelete(pLog);

		DebugBreak();
	}

	NGraphics::CheckError();

	return Status != 0;
}

// ----------------------------------------------------------------
// Name:		Compile
// Description: None
// ----------------------------------------------------------------
bool CShader::Compile(const CStaticString &Filename)
{
	CFileReader File(Filename.GetPointer());

	if (!File.IsReady())
		return false;

	CString VertexShader;
	CString FragmentShader;
	CFilePath Path = Filename;

	Path.StripFilename();

	ReadFile(File, Path, VertexShader, FragmentShader);

	// Defines
	for (int i = 0; i < m_Defines.GetSize(); i++)
	{
		CString Define = "#define " + m_Defines[i] + "\n";

		if (!VertexShader.IsEmpty())
			VertexShader = Define + VertexShader;

		if (!FragmentShader.IsEmpty())
			FragmentShader = Define + FragmentShader;
	}

	if (!VertexShader.IsEmpty())
	{
		VertexShader = "#define VERTEX_SHADER\n" + VertexShader;
		VertexShader = "#version 120\n" + VertexShader;
	}
	if (!FragmentShader.IsEmpty())
	{
		FragmentShader = "#define FRAGMENT_SHADER\n" + FragmentShader;
		FragmentShader = "#version 120\n" + FragmentShader;
	}

	CLog::Write("Compiling '%s'\n", Filename.GetPointer());

	// Compile Vertex Shader
	if (VertexShader.GetLength() > 0)
	{
		const char *pSource = VertexShader.GetPointer();
		const int Length = VertexShader.GetLength();

		int hVertexShader = glCreateShaderObjectARB(GL_VERTEX_SHADER_ARB);
		glShaderSourceARB(hVertexShader, 1, &pSource, &Length);

		if (!CompileShader(hVertexShader))
		{
			glDeleteObjectARB(hVertexShader);
			return false;
		}

		m_VertexShaders.PushBack(hVertexShader);
	}

	// Compile Fragment Shader
	if (FragmentShader.GetLength() > 0)
	{
		const char *pSource = FragmentShader.GetPointer();
		const int Length = FragmentShader.GetLength();

		int hFragmentShader = glCreateShaderObjectARB(GL_FRAGMENT_SHADER_ARB);
		glShaderSourceARB(hFragmentShader, 1, &pSource, &Length);

		if (!CompileShader(hFragmentShader))
		{
			glDeleteObjectARB(hFragmentShader);
			return false;
		}

		m_FragmentShaders.PushBack(hFragmentShader);
	}

	NGraphics::CheckError();

	m_Ready = true;

	return true;
}

// ----------------------------------------------------------------
// Name:		Link
// Description: None
// ----------------------------------------------------------------
bool CShader::Link()
{
	return m_Ready = LinkProgram();
}

// ----------------------------------------------------------------
// Name:		AddDependency
// Description: None
// ----------------------------------------------------------------
bool NFramework::CShader::AddDependency(const CShader &s)
{
	m_VertexShaders.Concat(s.m_VertexShaders);
	m_FragmentShaders.Concat(s.m_FragmentShaders);

	return true;
}

// ----------------------------------------------------------------
// Name:		ReadFile
// Description: None
// ----------------------------------------------------------------
void CShader::ReadFile(CInputStream &Stream, const CFilePath &Path, CString &rVertexShader, CString &rFragmentShader, int InitialSection)
{
	CString Line;

	int CurrentSection = InitialSection;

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
				CLog::Write("  error: include file '%s' not found.\n", Filename.GetPointer());
				Assert(false);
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

// ----------------------------------------------------------------
// Name:		SetDefine
// Description: None
// ----------------------------------------------------------------
void NFramework::CShader::SetDefine(const char *pName, int Value)
{
	CString Str;
	Str.Format("%i", Value);

	SetDefine(pName, Str.GetPointer());
}

// ----------------------------------------------------------------
// Name:		SetDefine
// Description: None
// ----------------------------------------------------------------
void CShader::SetDefine(const char *pName, const char *pValue)
{
	m_Defines.PushBack(CString(pName) + " " + CString(pValue));
}
