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

		void RegisterAttrib(const char *pName);

		void SetConstant(int hHandle, int Value, int nValues = 1);
		void SetConstant(int hHandle, fp32 Value, int nValues = 1);
		void SetConstant(int hHandle, const vec2 &Value, int nValues = 1);
		void SetConstant(int hHandle, const vec3 &Value, int nValues = 1);
		void SetConstant(int hHandle, const vec4 &Value, int nValues = 1);
		void SetConstant(int hHandle, const ivec2 &Value, int nValues = 1);
		void SetConstant(int hHandle, const ivec3 &Value, int nValues = 1);
		void SetConstant(int hHandle, const ivec4 &Value, int nValues = 1);
		void SetConstant(int hHandle, const mat4 &Value, int nValues = 1);
		void SetConstant(const char *pName, int Value, int nValues = 1);
		void SetConstant(const char *pName, fp32 Value, int nValues = 1);
		void SetConstant(const char *pName, const vec2 &Value, int nValues = 1);
		void SetConstant(const char *pName, const vec3 &Value, int nValues = 1);
		void SetConstant(const char *pName, const vec4 &Value, int nValues = 1);
		void SetConstant(const char *pName, const ivec2 &Value, int nValues = 1);
		void SetConstant(const char *pName, const ivec3 &Value, int nValues = 1);
		void SetConstant(const char *pName, const ivec4 &Value, int nValues = 1);
		void SetConstant(const char *pName, const mat4 &Value, int nValues = 1);

	private:
		CShader(const CShader &) { }
		void operator = (const CShader &) { }

		void GL_UseProgram();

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
