// ----------------------------------------------------------------
// File: shader.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/log.h>
#include <framework/base/file.h>
#include <framework/base/string.h>
#include <framework/base/filepath.h>
#include <framework/base/ramstream.h>
#include <framework/base/streamutil.h>
#include <framework/math/mat3.h>
#include <framework/math/mat4.h>
#include "shader.h"

using namespace NFramework;

// ----------------------------------------------------------------
// Name:		operator =
// Description: None
// ----------------------------------------------------------------
void CShaderParameter::operator = (int v)
{
	glUniform1iARB(m_Location, v);
}

// ----------------------------------------------------------------
// Name:		operator =
// Description: None
// ----------------------------------------------------------------
void CShaderParameter::operator = (fp32 v)
{
	glUniform1fARB(m_Location, v);
}

// ----------------------------------------------------------------
// Name:		operator =
// Description: None
// ----------------------------------------------------------------
void CShaderParameter::operator = (const vec2 &v)
{
	glUniform2fvARB(m_Location, 1, &v.x);
}

// ----------------------------------------------------------------
// Name:		operator =
// Description: None
// ----------------------------------------------------------------
void CShaderParameter::operator = (const vec3 &v)
{
	glUniform3fvARB(m_Location, 1, &v.x);
}

// ----------------------------------------------------------------
// Name:		operator =
// Description: None
// ----------------------------------------------------------------
void CShaderParameter::operator = (const mat3 &m)
{
	static fp32 k[3][3];
	k[0][0] = m[0][0];
	k[1][0] = m[1][0];
	k[2][0] = m[2][0];
	k[0][1] = m[0][1];
	k[1][1] = m[1][1];
	k[2][1] = m[2][1];
	k[0][2] = m[0][2];
	k[1][2] = m[1][2];
	k[2][2] = m[2][2];

	glUniformMatrix3fvARB(m_Location, 1, false, &k[0][0]);
}

// ----------------------------------------------------------------
// Name:		operator =
// Description: None
// ----------------------------------------------------------------
void CShaderParameter::operator = (const mat4 &m)
{
	glUniformMatrix4fvARB(m_Location, 1, false, m.GetPointer());
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CShader::CShader()
{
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

	NGraphics::CheckError();

	m_Params.Clear();
}

// ----------------------------------------------------------------
// Name:		Bind
// Description: None
// ----------------------------------------------------------------
void CShader::Bind()
{
	glUseProgramObjectARB(m_hProgram);
	NGraphics::CheckError();
}

// ----------------------------------------------------------------
// Name:		Release
// Description: None
// ----------------------------------------------------------------
void CShader::Release()
{
	glUseProgramObjectARB(0);
	NGraphics::CheckError();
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

		Breakpoint();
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

	glLinkProgramARB(m_hProgram);
	glGetObjectParameterivARB(m_hProgram, GL_OBJECT_LINK_STATUS_ARB, &Status);
	glGetObjectParameterivARB(m_hProgram, GL_OBJECT_INFO_LOG_LENGTH_ARB, &LogLength);

	NGraphics::CheckError();

	if (!Status && LogLength)
	{
		char *pLog = new char [LogLength + 1];

		glGetInfoLogARB(m_hProgram, LogLength, 0x0, pLog);

		CLog::Write("Shader link error: %s\n", pLog);
		SafeArrayDelete(pLog);

		Breakpoint();
	}

	NGraphics::CheckError();

	return Status != 0;
}

// ----------------------------------------------------------------
// Name:		CompileCode
// Description: None
// ----------------------------------------------------------------
bool CShader::CompileCode(const CStaticString &Code)
{
	CString VertexShader;
	CString FragmentShader;

	// Create program object if not created
	if (m_hProgram == 0)
		m_hProgram = glCreateProgramObjectARB();

	NGraphics::CheckError();

	// Defines
	for (int i = 0; i < m_Defines.GetLength(); i++)
	{
		CString Define = "#define " + m_Defines[i] + "\n";
		VertexShader += Define;
		FragmentShader += Define;
	}

	CFilePath Path;

	ReadFile(CRAMInputStream(Code.GetPointer(), Code.GetLength()), Path, VertexShader, FragmentShader);

	// Compile Vertex Shader
	if (VertexShader.GetLength() > 0)
	{
		int hVertexShader = glCreateShaderObjectARB(GL_VERTEX_SHADER_ARB);

		const char *pSource = VertexShader.GetPointer();
		int Length = VertexShader.GetLength();

		glShaderSourceARB(hVertexShader, 1, &pSource, &Length);

		NGraphics::CheckError();

		if (!CompileShader(hVertexShader))
		{
			glDeleteObjectARB(hVertexShader);
			return false;
		}

		glAttachObjectARB(m_hProgram, hVertexShader);
		glDeleteObjectARB(hVertexShader);
	}

	// Compile Fragment Shader
	if (FragmentShader.GetLength() > 0)
	{
		int hFragmentShader = glCreateShaderObjectARB(GL_FRAGMENT_SHADER_ARB);

		const char *pSource = FragmentShader.GetPointer();
		int Length = FragmentShader.GetLength();

		NGraphics::CheckError();
		glShaderSourceARB(hFragmentShader, 1, &pSource, &Length);

		NGraphics::CheckError();

		if (!CompileShader(hFragmentShader))
		{
			glDeleteObjectARB(hFragmentShader);
			return false;
		}

		glAttachObjectARB(m_hProgram, hFragmentShader); NGraphics::CheckError();
		glDeleteObjectARB(hFragmentShader); NGraphics::CheckError();
	}

	NGraphics::CheckError();

	return true;
}

// ----------------------------------------------------------------
// Name:		CompileFile
// Description: None
// ----------------------------------------------------------------
bool CShader::CompileFile(const CStaticString &Filename)
{
	CFileReader File(Filename.GetPointer());

	if (!File.IsReady())
		return false;

	CString VertexShader;
	CString FragmentShader;
	CFilePath Path = Filename;

	// Create program object if not created
	if (m_hProgram == 0)
		m_hProgram = glCreateProgramObjectARB();

	NGraphics::CheckError();

	ReadFile(File, Path, VertexShader, FragmentShader);

	// Defines
	for (int i = 0; i < m_Defines.GetLength(); i++)
	{
		CString Define = "#define " + m_Defines[i] + "\n";

		if (VertexShader.GetLength())
			VertexShader = Define + VertexShader;

		if (FragmentShader.GetLength())
			FragmentShader = Define + FragmentShader;
	}

	CLog::Write("Compiling '%s'\n", Filename.GetPointer());

	// Compile Vertex Shader
	if (VertexShader.GetLength() > 0)
	{
		int hVertexShader = glCreateShaderObjectARB(GL_VERTEX_SHADER_ARB);

		const char *pSource = VertexShader.GetPointer();
		int Length = VertexShader.GetLength();

		glShaderSourceARB(hVertexShader, 1, &pSource, &Length);

		NGraphics::CheckError();

		if (!CompileShader(hVertexShader))
		{
			glDeleteObjectARB(hVertexShader);
			return false;
		}

		glAttachObjectARB(m_hProgram, hVertexShader);
		glDeleteObjectARB(hVertexShader);
	}

	// Compile Fragment Shader
	if (FragmentShader.GetLength() > 0)
	{
		int hFragmentShader = glCreateShaderObjectARB(GL_FRAGMENT_SHADER_ARB);

		const char *pSource = FragmentShader.GetPointer();
		int Length = FragmentShader.GetLength();

		NGraphics::CheckError();
		glShaderSourceARB(hFragmentShader, 1, &pSource, &Length);

		NGraphics::CheckError();

		if (!CompileShader(hFragmentShader))
		{
			glDeleteObjectARB(hFragmentShader);
			return false;
		}

		glAttachObjectARB(m_hProgram, hFragmentShader); NGraphics::CheckError();
		glDeleteObjectARB(hFragmentShader); NGraphics::CheckError();
	}

	NGraphics::CheckError();

	File.Close();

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
// Name:		ReadFile
// Description: None
// ----------------------------------------------------------------
void CShader::ReadFile(CInputStream &Stream, CFilePath Path, CString &rVertexShader, CString &rFragmentShader, int InitialSection)
{
	CString Line;
	int32 CurrentSection = InitialSection;

	// Read file
	while (!Stream.IsEOF())
	{
		NStreamUtil::ReadLine(Stream, Line);

		CString LoweredLine = Line.GetLowerCase();

		// #include
		if (Line.BeginsWith("#include "))
		{
			CString Filename = Line;
			Filename.Replace("#include ", "");
			Filename.RemoveAll('"');

			Path.Concat(Filename);

			// Read file
			CFileReader FileStream;

			if (!FileStream.Open(CString(Path).GetPointer()))
			{
				CLog::Write("  warning: include file '%s' not found.\n", Filename.GetPointer());
				continue;
			}

			ReadFile(FileStream, Path, rVertexShader, rFragmentShader, CurrentSection);
		}
		// Common
		else if (LoweredLine == "#common")
			CurrentSection = SECTION_COMMON;
		// Vertex Shader
		else if (LoweredLine == "#vertexshader")
			CurrentSection = SECTION_VERTEXSHADER;
		// Fragment Shader
		else if (LoweredLine == "#fragmentshader")
			CurrentSection = SECTION_FRAGMENTSHADER;
		else
		{
			Line += '\n';

			if (CurrentSection == SECTION_COMMON)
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
void CShader::SetDefine(const char *pName, const char *pValue)
{
	m_Defines.InsertLast(CString(pName) + " " + CString(pValue));
}

// ----------------------------------------------------------------
// Name:		RegisterParameter
// Description: None
// ----------------------------------------------------------------
CShaderParameter& CShader::RegisterParameter(const char *pName)
{
	int32 hParam = glGetUniformLocationARB(m_hProgram, pName);

	NGraphics::CheckError();

	m_Params[pName] = CShaderParameter(hParam);
	return m_Params[pName];
}
/*
// ----------------------------------------------------------------
// Name:		[]
// Description: None
// ----------------------------------------------------------------
CShaderParameter& CShader::operator[](const char *pParam)
{
	return m_Params[pParam];
}
*/
// ----------------------------------------------------------------
// Name:		GetVertexAttributeHandle
// Description: None
// ----------------------------------------------------------------
int NFramework::CShader::GetVertexAttributeHandle(const char *pName)
{
	return NGraphics::GetVertexAttributeHandle(m_hProgram, pName);
}
