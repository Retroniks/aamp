// ----------------------------------------------------------------
// File: shader.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef _FRAMEWORK_SHADER_
#define _FRAMEWORK_SHADER_

#include <foo/base/base.h>
#include <foo/func/pair.h>
#include <framework/func/string.h>
#include <framework/func/hash.h>
#include <framework/math/vector2.h>
#include <framework/math/vector3.h>
#include <framework/math/matrix3.h>
#include <framework/math/matrix4.h>

namespace NFramework
{

	//
	// Shader Parameter
	//
	class CShaderParameter
	{
	public:
		CShaderParameter() { }
		CShaderParameter(intr Location) : m_Location(Location) { }

		void				operator =(intr);
		void				operator =(fp32);
		void				operator =(const vec2 &);
		void				operator =(const vec3 &);
		void				operator =(const mat3 &);
		void				operator =(const mat4 &);
		// ...

	private:
		intr				m_Location;
	};

	//
	// Shader
	//
	class CShader
	{
		enum
		{
			ESection_Common,
			ESection_VertexShader,
			ESection_FragmentShader
		};

	public:
		CShader();
		~CShader();

		void				Bind();
		static void			Release();

		bool				LoadProgram(const char *pFilename);
		void				SetDefine(const char *pName, const char *_pValue = "");
		CShaderParameter&	RegisterParameter(const char *pName);
		CShaderParameter&	operator[](const char *pParam);

		bool				IsReady() { return m_Ready; }

	private:
		void				Clear();
		bool				CompileShader(uintr);
		bool				LinkProgram();

		bool				m_Ready;

		uintr				m_hVertexShader;
		uintr				m_hFragmentShader;
		uintr				m_hProgram;

		TVector< NFoo::TPair<CString, CString> > m_Defines;
		THash<const int8 *, CShaderParameter,128> m_Params;
	};
}

#endif
