// ----------------------------------------------------------------
// File: shader.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <foo/base/base.h>
#include <foo/func/filestream.h>
#include <framework/base/log.h>
#include <framework/func/string.h>
#include <framework/func/stringio.h>
#include <framework/opengl/device.h>
#include "shader.h"

using namespace NFramework;

const int VerboseLevel = 1;

// ----------------------------------------------------------------
// Name:		operator =
// Description: None
// ----------------------------------------------------------------
void CShaderParameter::operator =(intr v)
{
	g_pGLDevice->GLSL_SetUniform(m_hParam, v);
}

// ----------------------------------------------------------------
// Name:		operator =
// Description: None
// ----------------------------------------------------------------
void CShaderParameter::operator =(fp32 v)
{
	g_pGLDevice->GLSL_SetUniform(m_hParam, v);
}

// ----------------------------------------------------------------
// Name:		operator =
// Description: None
// ----------------------------------------------------------------
void CShaderParameter::operator =(const vec2 &v)
{
	g_pGLDevice->GLSL_SetUniform(m_hParam, v);
}

// ----------------------------------------------------------------
// Name:		operator =
// Description: None
// ----------------------------------------------------------------
void CShaderParameter::operator =(const vec3 &v)
{
	g_pGLDevice->GLSL_SetUniform(m_hParam, v);
}

// ----------------------------------------------------------------
// Name:		operator =
// Description: None
// ----------------------------------------------------------------
void CShaderParameter::operator =(const mat3 &m)
{
	g_pGLDevice->GLSL_SetUniform(m_hParam, m, false);
}

// ----------------------------------------------------------------
// Name:		operator =
// Description: None
// ----------------------------------------------------------------
void CShaderParameter::operator =(const mat4 &m)
{
	g_pGLDevice->GLSL_SetUniform(m_hParam, m, false);
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CShader::CShader()
{
	m_Ready = false;
	m_hFragmentShader = 0;
	m_hVertexShader = 0;
	m_hProgram = 0;
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CShader::~CShader()
{
	Clear();
}

// ----------------------------------------------------------------
// Name:		Clear
// Description: None
// ----------------------------------------------------------------
void CShader::Clear()
{
	if (g_pGLDevice)
	{
		g_pGLDevice->GLSL_DeleteObject(m_hFragmentShader);
		g_pGLDevice->GLSL_DeleteObject(m_hVertexShader);
		g_pGLDevice->GLSL_DeleteObject(m_hProgram);
	}

	m_Params.Clear();

	m_Ready = false;
}

// ----------------------------------------------------------------
// Name:		Bind
// Description: None
// ----------------------------------------------------------------
void CShader::Bind()
{
	g_pGLDevice->GLSL_UseProgramObject(m_hProgram);
}

// ----------------------------------------------------------------
// Name:		Release
// Description: None
// ----------------------------------------------------------------
void CShader::Release()
{
	g_pGLDevice->GLSL_UseProgramObject(0);
}

// ----------------------------------------------------------------
// Name:		CompileShader
// Description: None
// ----------------------------------------------------------------
bool CShader::CompileShader(uintr hShader)
{
	bool Status = g_pGLDevice->GLSL_CompilerShader(hShader) != 0;
	intr LogLength;

	g_pGLDevice->GLSL_GetObjectParameter(hShader, EObjectInfoLogLength, LogLength);

	if (!Status && LogLength)
	{
		NFoo::Beep(440,100);

		int8 *pLog = new int8 [LogLength + 1];

		g_pGLDevice->GLSL_GetInfoLog(hShader, LogLength, pLog);

		NFoo::MessageBox(pLog, "Shader Compilation Error");

		delete [] pLog;
	}

	return Status;
}

// ----------------------------------------------------------------
// Name:		LinkProgram
// Description: None
// ----------------------------------------------------------------
bool CShader::LinkProgram()
{
	bool Status = g_pGLDevice->GLSL_LinkProgram(m_hProgram) != 0;
	intr LogLength;

	g_pGLDevice->GLSL_GetObjectParameter(m_hProgram,EObjectInfoLogLength,LogLength);

	if (!Status && LogLength)
//	if (LogLength)
	{
		NFoo::Beep(440,100);

		int8 *pLog = new int8 [LogLength + 1];

		g_pGLDevice->GLSL_GetInfoLog(m_hProgram, LogLength, pLog);

		NFoo::MessageBox(pLog, "Shader Compilation Error");

		delete [] pLog;
	}

	return Status != 0;
}

// ----------------------------------------------------------------
// Name:		LoadProgram
// Description: None
// ----------------------------------------------------------------
bool CShader::LoadProgram(const char *pFilename)
{
	CString VertexShader, FragmentShader, Line;
	NFoo::CFileReader File(pFilename);

	if (!File.IsReady())
		return false;

	// Free any existing shader
	Clear();

	// Create program object
	m_hProgram = g_pGLDevice->GLSL_CreateProgramObject();

	int32 CurrentSection = ESection_Common;

	// Defines
	for (int i = 0; i < m_Defines.GetLength(); i++)
	{
		CString Define = "#define " + m_Defines[i].m_First + " " + m_Defines[i].m_Second + "\n";
		VertexShader += Define;
		FragmentShader += Define;
	}

	// Read file
	while (!File.EndOfStream())
	{
		ReadLine(File,Line);

		// #include
		if (Line.BeginsWith("#include "))
		{
			CString Filename = Line;
			Assert(Filename.Replace("#include ", ""));
			Filename.RemoveAll('"');

			// Read file
			NFoo::CFileReader FileStream;

			if (!FileStream.Open(Filename.GetPointer()))
			{
				NFoo::Beep(220,50);
				CLog::Write(VerboseLevel, "  warning: include file '%s' not found.\n", Filename.GetPointer());
				continue;
			}

			CString Text;
			ReadTextFile(FileStream, Text);

			if (CurrentSection == ESection_Common)
			{
				VertexShader += Text;
				FragmentShader += Text;
			}
			else if (CurrentSection == ESection_VertexShader)
				VertexShader += Text;
			else if (CurrentSection == ESection_FragmentShader)
				FragmentShader += Text;
		}
		// Common
		else if (Line == "#Common")
			CurrentSection = ESection_Common;
		// Vertex Shader
		else if (Line == "#VertexShader")
			CurrentSection = ESection_VertexShader;
		// Fragment Shader
		else if (Line == "#FragmentShader")
			CurrentSection = ESection_FragmentShader;
		else
		{
			Line += '\n';

			if (CurrentSection == ESection_Common)
			{
				VertexShader += Line;
				FragmentShader += Line;
			}
			else if (CurrentSection == ESection_VertexShader)
				VertexShader += Line;
			else if (CurrentSection == ESection_FragmentShader)
				FragmentShader += Line;
		}
	}

	CLog::Write(VerboseLevel, "Compiling '%s'\n", pFilename);

	// Compile Vertex Shader
	if (VertexShader.GetLength() > 0)
	{
		m_hVertexShader = g_pGLDevice->GLSL_CreateShaderObject(EVertexShader);

		g_pGLDevice->GLSL_AttachObject(m_hProgram, m_hVertexShader);
		g_pGLDevice->GLSL_ShaderSource(m_hVertexShader, VertexShader.GetLength(), VertexShader.GetPointer());

		CLog::Write(VerboseLevel, "  Vertex Shader - ");

		if (!CompileShader(m_hVertexShader))
			return false;
		else
			CLog::Write(VerboseLevel, "Success\n");
	}

	// Compile Fragment Shader
	if (FragmentShader.GetLength() > 0)
	{
		m_hFragmentShader = g_pGLDevice->GLSL_CreateShaderObject(EFragmentShader);

		g_pGLDevice->GLSL_AttachObject(m_hProgram, m_hFragmentShader);
		g_pGLDevice->GLSL_ShaderSource(m_hFragmentShader, FragmentShader.GetLength(), FragmentShader.GetPointer());

		CLog::Write(VerboseLevel, "  Fragment Shader - ");

		if (!CompileShader(m_hFragmentShader))
			return false;
		else
			CLog::Write(VerboseLevel, "Success\n");
	}

	CLog::Write(VerboseLevel, "  Linking - ");

	// Link
	if (!LinkProgram())
		return false;
	else
		CLog::Write(VerboseLevel, "Success\n");

	m_Defines.Clear();
	File.Close();

	return true;
}

// ----------------------------------------------------------------
// Name:		SetDefine
// Description: None
// ----------------------------------------------------------------
void CShader::SetDefine(const char *pName, const char *pValue)
{
	m_Defines.InsertLast(NFoo::TPair<CString, CString>(pName, pValue));
}

// ----------------------------------------------------------------
// Name:		RegisterParameter
// Description: None
// ----------------------------------------------------------------
CShaderParameter& CShader::RegisterParameter(const char *pName)
{
	int32 hParam = g_pGLDevice->GLSL_GetUniformLocation(m_hProgram, pName);

	if (hParam == -1)
		CLog::Write(VerboseLevel, "Get Uniform Location ('%s') failed\n", pName);

	m_Params.Insert(pName, CShaderParameter(hParam));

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
