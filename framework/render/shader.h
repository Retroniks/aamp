// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: shader.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_SHADER
#define FRAMEWORK_SHADER

#include <framework/base/base.h>
#include <framework/base/propertycontainer.h>
#include <framework/math/vec2.h>
#include <framework/math/vec3.h>
#include <framework/math/vec4.h>
#include <framework/math/mat4.h>
#include "renderdevice.h"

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
		F_DECLARE_COPYPROTECT(CShader);

		friend class CRenderDevice;
		friend class CShaderFactory;

	public:
		CShader();
		~CShader();

	private:
		int32 m_glProgram;
		int32 m_glVertexProgram;
		int32 m_glFragmentProgram;
		int16 m_glUniforms[RD_MAX_SHADERATTRIB];
		int8  m_nUniforms;
	};
}

#endif
