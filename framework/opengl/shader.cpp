// ----------------------------------------------------------------
// File: shader.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <foo/base/base.h>
#include <foo/base/string.h>
#include <foo/func/filestream.h>
#include <foo/func/memorystream.h>
#include <framework/base/log.h>
#include <framework/func/string.h>
#include <framework/func/stringio.h>
#include <framework/math/mat3.h>
#include <framework/math/mat4.h>
#include "shader.h"

using namespace NFramework;

const int VerboseLevel = 1;

// ----------------------------------------------------------------
// Name:		operator =
// Description: None
// ----------------------------------------------------------------
void CShaderParameter::operator =(intr v)
{
	glUniform1iARB(m_Location, v);
}

// ----------------------------------------------------------------
// Name:		operator =
// Description: None
// ----------------------------------------------------------------
void CShaderParameter::operator =(fp32 v)
{
	glUniform1fARB(m_Location, v);
}

// ----------------------------------------------------------------
// Name:		operator =
// Description: None
// ----------------------------------------------------------------
void CShaderParameter::operator =(const vec2 &v)
{
	glUniform2fvARB(m_Location, 1, &v.x);
}

// ----------------------------------------------------------------
// Name:		operator =
// Description: None
// ----------------------------------------------------------------
void CShaderParameter::operator =(const vec3 &v)
{
	glUniform3fvARB(m_Location, 1, &v.x);
}

// ----------------------------------------------------------------
// Name:		operator =
// Description: None
// ----------------------------------------------------------------
void CShaderParameter::operator =(const mat3 &m)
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
void CShaderParameter::operator =(const mat4 &m)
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
}

// ----------------------------------------------------------------
// Name:		Finalize
// Description: None
// ----------------------------------------------------------------
void CShader::Finalize()
{
	glDeleteObjectARB(m_hProgram);

	NOpenGL::CheckError();

	m_Params.Clear();
}

// ----------------------------------------------------------------
// Name:		Bind
// Description: None
// ----------------------------------------------------------------
void CShader::Bind()
{
	glUseProgramObjectARB(m_hProgram);
	NOpenGL::CheckError();
}

// ----------------------------------------------------------------
// Name:		Release
// Description: None
// ----------------------------------------------------------------
void CShader::Release()
{
	glUseProgramObjectARB(0);
	NOpenGL::CheckError();
}

// ----------------------------------------------------------------
// Name:		CompileShader
// Description: None
// ----------------------------------------------------------------
bool CShader::CompileShader(uintr hShader)
{
	int Status, LogLength;

	glCompileShaderARB(hShader);
	glGetObjectParameterivARB(hShader, GL_OBJECT_COMPILE_STATUS_ARB, &Status);
	glGetObjectParameterivARB(hShader, GL_OBJECT_INFO_LOG_LENGTH_ARB, &LogLength);

	NOpenGL::CheckError();

	if (!Status && LogLength)
	{
		NFoo::Beep(440, 100);
		int8 *pLog = new int8 [LogLength + 1];

		glGetInfoLogARB(hShader, LogLength, 0x0, pLog);

		NFoo::MessageBox(pLog, "Shader Compile Error");
		SafeArrayDelete(pLog);
	}

	NOpenGL::CheckError();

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

	NOpenGL::CheckError();

	if (!Status && LogLength)
	{
		NFoo::Beep(440, 100);
		int8 *pLog = new int8 [LogLength + 1];

		glGetInfoLogARB(m_hProgram, LogLength, 0x0, pLog);

		NFoo::MessageBox(pLog, "Shader Link Error");
		SafeArrayDelete(pLog);
	}

	NOpenGL::CheckError();

	return Status != 0;
}

// ----------------------------------------------------------------
// Name:		CompileCode
// Description: None
// ----------------------------------------------------------------
bool CShader::CompileCode(const char *pCode)
{
	CString VertexShader;
	CString FragmentShader;

	// Create program object if not created
	if (m_hProgram == 0)
		m_hProgram = glCreateProgramObjectARB();

	NOpenGL::CheckError();

	// Defines
	for (int i = 0; i < m_Defines.GetLength(); i++)
	{
		CString Define = "#define " + m_Defines[i] + "\n";
		VertexShader += Define;
		FragmentShader += Define;
	}

	ReadFile(NFoo::CMemoryReader(pCode, NFoo::StringLength(pCode)), "", VertexShader, FragmentShader);

	// Compile Vertex Shader
	if (VertexShader.GetLength() > 0)
	{
		uintr hVertexShader = glCreateShaderObjectARB(GL_VERTEX_SHADER_ARB);

		const char *pSource = VertexShader.GetPointer();
		int Length = VertexShader.GetLength();

		glShaderSourceARB(hVertexShader, 1, &pSource, &Length);

		NOpenGL::CheckError();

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
		uintr hFragmentShader = glCreateShaderObjectARB(GL_FRAGMENT_SHADER_ARB);

		const char *pSource = FragmentShader.GetPointer();
		int Length = FragmentShader.GetLength();

		NOpenGL::CheckError();
		glShaderSourceARB(hFragmentShader, 1, &pSource, &Length);

		NOpenGL::CheckError();

		if (!CompileShader(hFragmentShader))
		{
			glDeleteObjectARB(hFragmentShader);
			return false;
		}

		glAttachObjectARB(m_hProgram, hFragmentShader); NOpenGL::CheckError();
		glDeleteObjectARB(hFragmentShader); NOpenGL::CheckError();
	}

	NOpenGL::CheckError();

	return true;
}

// ----------------------------------------------------------------
// Name:		CompileFile
// Description: None
// ----------------------------------------------------------------
bool CShader::CompileFile(const char *pFilename)
{
	NFoo::CFileReader File(pFilename);

	if (!File.IsReady())
		return false;

	CString VertexShader;
	CString FragmentShader;
	CString Path = CString(pFilename).GetFilePath();;

	// Create program object if not created
	if (m_hProgram == 0)
		m_hProgram = glCreateProgramObjectARB();

	NOpenGL::CheckError();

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

	CLog::Write(VerboseLevel, "Compiling '%s'\n", pFilename);

	// Compile Vertex Shader
	if (VertexShader.GetLength() > 0)
	{
		uintr hVertexShader = glCreateShaderObjectARB(GL_VERTEX_SHADER_ARB);

		const char *pSource = VertexShader.GetPointer();
		int Length = VertexShader.GetLength();

		glShaderSourceARB(hVertexShader, 1, &pSource, &Length);

		NOpenGL::CheckError();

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
		uintr hFragmentShader = glCreateShaderObjectARB(GL_FRAGMENT_SHADER_ARB);

		const char *pSource = FragmentShader.GetPointer();
		int Length = FragmentShader.GetLength();

		NOpenGL::CheckError();
		glShaderSourceARB(hFragmentShader, 1, &pSource, &Length);

		NOpenGL::CheckError();

		if (!CompileShader(hFragmentShader))
		{
			glDeleteObjectARB(hFragmentShader);
			return false;
		}

		glAttachObjectARB(m_hProgram, hFragmentShader); NOpenGL::CheckError();
		glDeleteObjectARB(hFragmentShader); NOpenGL::CheckError();
	}

	NOpenGL::CheckError();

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
void CShader::ReadFile(NFoo::CInputStream &Stream, const CString &Path, CString &rVertexShader, CString &rFragmentShader)
{
	CString Line;

	int32 CurrentSection = ESection_Common;

	// Read file
	while (!Stream.EndOfStream())
	{
		ReadLine(Stream, Line);

		CString LoweredLine = Line.GetLowerCase();

		// #include
		if (Line.BeginsWith("#include "))
		{
			CString Filename = Line;
			Filename.Replace("#include ", "");
			Filename.RemoveAll('"');
			Filename = Path + Filename;

			// Read file
			NFoo::CFileReader FileStream;

			if (!FileStream.Open(Filename.GetPointer()))
			{
				NFoo::Beep(220, 50);
				CLog::Write(VerboseLevel, "  warning: include file '%s' not found.\n", Filename.GetPointer());
				continue;
			}

			ReadFile(FileStream, Path, rVertexShader, rFragmentShader);
		}
		// Common
		else if (LoweredLine == "#common")
			CurrentSection = ESection_Common;
		// Vertex Shader
		else if (LoweredLine == "#vertexshader")
			CurrentSection = ESection_VertexShader;
		// Fragment Shader
		else if (LoweredLine == "#fragmentshader")
			CurrentSection = ESection_FragmentShader;
		else
		{
			Line += '\n';

			if (CurrentSection == ESection_Common)
			{
				rVertexShader += Line;
				rFragmentShader += Line;
			}
			else if (CurrentSection == ESection_VertexShader)
				rVertexShader += Line;
			else if (CurrentSection == ESection_FragmentShader)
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

	NOpenGL::CheckError();

	if (hParam == -1)
		CLog::Write(VerboseLevel, "Get Uniform Location ('%s') failed\n", pName);

	m_Params[pName] = CShaderParameter(hParam);
	return m_Params[pName];
}

// ----------------------------------------------------------------
// Name:		[]
// Description: None
// ----------------------------------------------------------------
CShaderParameter& CShader::operator[](const char *pParam)
{
	return m_Params[pParam];
}
