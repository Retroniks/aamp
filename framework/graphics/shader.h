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
#include <framework/math/vector2.h>
#include <framework/math/vector3.h>

class mat3;
class mat4;

namespace NFramework
{
	class CInputStream;

	//
	// Shader Parameter
	//
	class CShaderParameter
	{
	public:
		CShaderParameter() { }
		CShaderParameter(int Location) : m_Location(Location) { }

		void operator = (int);
		void operator = (fp32);
		void operator = (const vec2 &);
		void operator = (const vec3 &);
		void operator = (const mat3 &);
		void operator = (const mat4 &);
		// ...

	private:
		int m_Location;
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
		//CShaderParameter&	operator[](const char *pParam);

		int					GetVertexAttributeHandle(const char *pName);

		bool				IsReady() const { return m_Ready; }

	private:
		void				ReadFile(CInputStream &, const CString &, CString &, CString &, int InitialSection = SECTION_COMMON);

		bool				CompileShader(int);
		bool				LinkProgram();

		bool				m_Ready;
		int					m_hProgram;

		TArray<CString>	m_Defines;
		TMap<const char*, CShaderParameter> m_Params;
	};
}

#endif
