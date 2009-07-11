// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: shader_gl.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <sdk/glew/glew.h>
#include "shader.h"

using namespace NFramework;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CShader
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CShader::CShader()
{
	m_hProgram = 0;
	m_hVertexShader = 0;
	m_hFragmentShader = 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	~CShader
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CShader::~CShader()
{
	if (m_hProgram != 0)
		glDeleteProgram(m_hProgram);
	if (m_hVertexShader != 0)
		glDeleteShader(m_hVertexShader);
	if (m_hFragmentShader != 0)
		glDeleteShader(m_hFragmentShader);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetConstant
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CShader::SetConstant(const char *pName, int Value, int nValues)
{
	glUseProgram(m_hProgram);
	int Location = glGetUniformLocation(m_hProgram, pName);
	//Assert(Location != -1);
	glUniform1iv(Location, nValues, &Value);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetConstant
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CShader::SetConstant(const char *pName, fp32 Value, int nValues)
{
	glUseProgram(m_hProgram);
	int Location = glGetUniformLocation(m_hProgram, pName);
	//Assert(Location != -1);
	glUniform1fv(Location, nValues, &Value);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetConstant
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CShader::SetConstant(const char *pName, const vec2 &Value, int nValues)
{
	glUseProgram(m_hProgram);
	int Location = glGetUniformLocation(m_hProgram, pName);
	//Assert(Location != -1);
	glUniform2fv(Location, nValues, &Value.x);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetConstant
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CShader::SetConstant(const char *pName, const vec3 &Value, int nValues)
{
	glUseProgram(m_hProgram);
	int Location = glGetUniformLocation(m_hProgram, pName);
	//Assert(Location != -1);
	glUniform3fv(Location, nValues, &Value.x);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetConstant
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CShader::SetConstant(const char *pName, const vec4 &Value, int nValues)
{
	glUseProgram(m_hProgram);
	int Location = glGetUniformLocation(m_hProgram, pName);
	//Assert(Location != -1);
	glUniform4fv(Location, nValues, &Value.x);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetConstant
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CShader::SetConstant(const char *pName, const ivec2 &Value, int nValues)
{
	glUseProgram(m_hProgram);
	int Location = glGetUniformLocation(m_hProgram, pName);
	//Assert(Location != -1);
	glUniform2iv(Location, nValues, &Value.x);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetConstant
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CShader::SetConstant(const char *pName, const ivec3 &Value, int nValues)
{
	int Location = glGetUniformLocation(m_hProgram, pName);
	//Assert(Location != -1);
	glUniform3iv(Location, nValues, &Value.x);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetConstant
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CShader::SetConstant(const char *pName, const ivec4 &Value, int nValues)
{
	glUseProgram(m_hProgram);
	int Location = glGetUniformLocation(m_hProgram, pName);
	//Assert(Location != -1);
	glUniform4iv(Location, nValues, &Value.x);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetConstant
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CShader::SetConstant(const char *pName, const mat4 &Value, int nValues)
{
	glUseProgram(m_hProgram);
	int Location = glGetUniformLocation(m_hProgram, pName);
	//Assert(Location != -1);
	glUniformMatrix4fv(Location, nValues, false, Value.GetPtr());
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		GetAttribHandle
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int CShader::GetAttribHandle(const char *pName)
{
	return glGetAttribLocation(m_hProgram, pName);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetConstantHandle
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int CShader::GetConstantHandle(const char *pName)
{
	return glGetUniformLocation(m_hProgram, pName);
}
