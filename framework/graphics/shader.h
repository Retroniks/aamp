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
	class CFilePath;
	class CInputStream;

	//
	// Shader
	//
	class CShader
	{
		enum
		{
			SECTION_SHARED,
			SECTION_VERTEXSHADER,
			SECTION_FRAGMENTSHADER
		};

	public:
		CShader();
		~CShader();

		void				Destroy();

		bool				Compile(const CStaticString &Filename);
		bool				AddDependency(const CShader &);
		bool				Link();

		void				SetDefine(const char *pName, int Value);
		void				SetDefine(const char *pName, const char *pValue = "");
		bool				IsReady() const { return m_Ready; }

		operator const int () { return m_hProgram; }

	private:
		void				ReadFile(CInputStream &, const CFilePath &, CString &, CString &, int InitialSection = SECTION_SHARED);

		bool				CompileShader(int);
		bool				LinkProgram();

	private:
		bool				m_Ready;
		int					m_hProgram;
		TArray<int>			m_VertexShaders;
		TArray<int>			m_FragmentShaders;

		TArray<CString>		m_Defines;
	};
}

#endif
