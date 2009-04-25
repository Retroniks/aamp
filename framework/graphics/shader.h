// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: shader.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_SHADER
#define FRAMEWORK_SHADER

#include <framework/base/base.h>

namespace NFramework
{
	class CFilePath;
	class CInputStream;

	// Shader
	class CShader
	{
		friend class CShaderFactory;

	public:
		CShader();
		~CShader();

		int GetProgramHandle() const { return m_hProgram; }

	private:
		int m_hProgram;
		int m_hVertexShader;
		int m_hFragmentShader;
	};
}

#endif
