// ----------------------------------------------------------------
// File: shader.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_SHADER
#define FRAMEWORK_SHADER

#include <framework/func/string.h>
#include <framework/func/hashmap.h>
#include <framework/func/hashmap.h>
#include <framework/func/staticstring.h>
#include <framework/math/vector2.h>
#include <framework/math/vector3.h>

class mat3;
class mat4;

namespace NFoo { class CInputStream; }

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

		void operator =(intr);
		void operator =(fp32);
		void operator =(const vec2 &);
		void operator =(const vec3 &);
		void operator =(const mat3 &);
		void operator =(const mat4 &);
		// ...

	private:
		intr m_Location;
	};

	//
	// Shader
	//
	class CShader
	{
		enum
		{
			SECTION_COMMON,
			SECTION_VERTEXSHADER,
			SECTION_FRAGMENTSHADER
		};

	public:
		CShader();
		~CShader();

		void				Finalize();

		void				Bind();
		static void			Release();

		bool				CompileCode(const CStaticString &Code);
		bool				CompileFile(const CStaticString &Filename);
		bool				Link();

		void				SetDefine(const char *pName, const char *pValue = "");
		CShaderParameter&	RegisterParameter(const char *pName);
		CShaderParameter&	operator[](const char *pParam);

		bool				IsReady() const { return m_Ready; }

	private:
		void				ReadFile(NFoo::CInputStream &, const CString &, CString &, CString &, int InitialSection = SECTION_COMMON);

		bool				CompileShader(uintr);
		bool				LinkProgram();

		bool				m_Ready;
		uintr				m_hProgram;

		TVector<CString>	m_Defines;
		THashMap<const char*, CShaderParameter> m_Params;
	};
}

#endif
