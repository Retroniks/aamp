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

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CShader
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CShader
	{
		friend class CRenderDevice;
		friend class CShaderFactory;

	public:
		CShader();
		~CShader();

		int32 GetHandle() const { return m_hProgram; }

	private:
		CShader(const CShader &) { }
		void operator = (const CShader &) { }

		int32 m_hProgram;
		int32 m_hVertexShader;
		int32 m_hFragmentShader;
	};
}

#endif
