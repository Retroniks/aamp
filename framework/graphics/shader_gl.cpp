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
		glDeleteObjectARB(m_hProgram);
	if (m_hVertexShader != 0)
		glDeleteObjectARB(m_hVertexShader);
	if (m_hFragmentShader != 0)
		glDeleteObjectARB(m_hFragmentShader);
}
