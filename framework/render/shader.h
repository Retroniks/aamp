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
		friend class CRenderDevice;
		friend class CShaderFactory;

	public:
		CShader();
		~CShader();

	private:
		CShader(const CShader &) { }
		void operator = (const CShader &) { }

	private:
		int32 m_hProgram;
		int32 m_hVertexProgram;
		int32 m_hFragmentProgram;

		int8 m_nAttribs;
		int8 m_AttribHandles[RD_MAX_SHADERATTRIB];
		CVariant m_Attribs[RD_MAX_SHADERATTRIB];
	};
}

#endif
