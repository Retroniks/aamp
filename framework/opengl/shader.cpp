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
void CShaderParameter::operator =(intr _Value)
{
	g_pGLDevice->GLSL_SetUniform(m_hParam,_Value);
}

// ----------------------------------------------------------------
// Name:		operator =
// Description: None
// ----------------------------------------------------------------
void CShaderParameter::operator =(fp32 _Value)
{
	g_pGLDevice->GLSL_SetUniform(m_hParam,_Value);
}

// ----------------------------------------------------------------
// Name:		operator =
// Description: None
// ----------------------------------------------------------------
void CShaderParameter::operator =(const vec2 &_V)
{
	g_pGLDevice->GLSL_SetUniform(m_hParam,_V);
}

// ----------------------------------------------------------------
// Name:		operator =
// Description: None
// ----------------------------------------------------------------
void CShaderParameter::operator =(const vec3 &_V)
{
	g_pGLDevice->GLSL_SetUniform(m_hParam,_V);
}

// ----------------------------------------------------------------
// Name:		operator =
// Description: None
// ----------------------------------------------------------------
void CShaderParameter::operator =(const mat3 &_M)
{
	g_pGLDevice->GLSL_SetUniform(m_hParam,_M,false);
}

// ----------------------------------------------------------------
// Name:		operator =
// Description: None
// ----------------------------------------------------------------
void CShaderParameter::operator =(const mat4 &_M)
{
	g_pGLDevice->GLSL_SetUniform(m_hParam,_M,false);
}



// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CShader::CShader()
{
	m_Loaded = false;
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

	m_Loaded = false;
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
bool CShader::CompileShader(uintr _hShader)
{
	bool Status = g_pGLDevice->GLSL_CompilerShader(_hShader) != 0;
	intr LogLength;

	g_pGLDevice->GLSL_GetObjectParameter(_hShader, EObjectInfoLogLength, LogLength);

	if (!Status && LogLength)
	{
		NFoo::Beep(440,100);

		int8 *pLog = new int8 [LogLength + 1];

		g_pGLDevice->GLSL_GetInfoLog(_hShader,LogLength,pLog);

		CLog::Write(VerboseLevel, "Error: %s\n",pLog);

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
	{
		NFoo::Beep(440,100);

		int8 *pLog = new int8 [LogLength + 1];

		g_pGLDevice->GLSL_GetInfoLog(m_hProgram,LogLength,pLog);

		CLog::Write(VerboseLevel, "\nFailed : %s\n",pLog);

		delete [] pLog;
	}

	return Status != 0;
}

// ----------------------------------------------------------------
// Name:		LoadProgram
// Description: None
// ----------------------------------------------------------------
bool CShader::LoadProgram(const char *_pFilename)
{
	CString VertexShader, FragmentShader, Line;
	NFoo::CFileReader File(_pFilename);

	if (!File.IsReady())
		return false;

	// Free any existing shader
	Clear();

	// Create program object
	m_hProgram = g_pGLDevice->GLSL_CreateProgramObject();

	int32 CurrentSection = ESection_Common;

	// Defines
	for (int i = 0; i < m_Defines.Length(); i++)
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

			if (!FileStream.Open(Filename.CStr()))
			{
				NFoo::Beep(220,50);
				CLog::Write(VerboseLevel, "  warning: include file '%s' not found.\n", Filename.CStr());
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

	CLog::Write(VerboseLevel, "Compiling '%s'\n",_pFilename);

	// Compile Vertex Shader
	if (VertexShader.Length() > 0)
	{
		m_hVertexShader = g_pGLDevice->GLSL_CreateShaderObject(EVertexShader);

		g_pGLDevice->GLSL_AttachObject(m_hProgram, m_hVertexShader);
		g_pGLDevice->GLSL_ShaderSource(m_hVertexShader, VertexShader.Length(), VertexShader.CStr());

		CLog::Write(VerboseLevel, "  Vertex Shader - ");

		if (!CompileShader(m_hVertexShader))
			return false;
		else
			CLog::Write(VerboseLevel, "Success\n");
	}

	// Compile Fragment Shader
	if (FragmentShader.Length() > 0)
	{
		m_hFragmentShader = g_pGLDevice->GLSL_CreateShaderObject(EFragmentShader);

		g_pGLDevice->GLSL_AttachObject(m_hProgram, m_hFragmentShader);
		g_pGLDevice->GLSL_ShaderSource(m_hFragmentShader, FragmentShader.Length(), FragmentShader.CStr());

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
void CShader::SetDefine(const char *_pName, const char *_pValue)
{
	m_Defines.InsertLast(NFoo::TPair<CString, CString>(_pName, _pValue));
}

// ----------------------------------------------------------------
// Name:		RegisterParameter
// Description: None
// ----------------------------------------------------------------
CShaderParameter& CShader::RegisterParameter(const char *_pName)
{
	int32 hParam = g_pGLDevice->GLSL_GetUniformLocation(m_hProgram,_pName);

	if (hParam == -1)
		CLog::Write(VerboseLevel, "Get Uniform Location ('%s') failed\n",_pName);

	m_Params.Insert(_pName,CShaderParameter(hParam));

	return m_Params[_pName];
}

// ----------------------------------------------------------------
// Name:		RegisterParameter
// Description: None
// ----------------------------------------------------------------
CShaderParameter& CShader::operator[](const char *_pParam)
{
	return m_Params[_pParam];
}
