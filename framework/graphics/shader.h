// ----------------------------------------------------------------
// File: shader.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_SHADER
#define FRAMEWORK_SHADER

#include <framework/base/map.h>
#include <framework/base/array.h>
#include <framework/base/string.h>
#include <framework/base/staticstring.h>
#include <framework/math/vec2.h>
#include <framework/math/vec3.h>

class mat3;
class mat4;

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
