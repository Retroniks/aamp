// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: shaderfactory.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_SHADERFACTORY
#define FRAMEWORK_SHADERFACTORY

#include <framework/base/array.h>
#include <framework/base/string.h>

namespace NFramework
{
	class CShader;
	class CFilePath;
	class CInputStream;

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		SShaderDesc
	// Description: Shader Descriptor
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	struct SShaderDesc
	{
		SShaderDesc() : m_bLink(true), m_pShader(0x0) { }
		SShaderDesc(const CString &Filename, bool bLink = true) : m_Filename(Filename), m_bLink(bLink), m_pShader(0x0) { }

		void						AddDefine(const CString &s, int Value);
		void						AddDefine(const CString &s, fp32 Value);
		void						AddDefine(const CString &s, const char *pValue = 0x0);
		void						AddDependency(const CString &s) { m_Dependencies.PushBack(s); }

		bool						operator == (const SShaderDesc &);

		bool						m_bLink;
		CString						m_Filename;
		TArray<CString>				m_Defines;
		TArray<CString>				m_Dependencies;

		CShader*					m_pShader;
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CShaderFactory
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CShaderFactory
	{
		enum ESection
		{
			SECTION_VOID,
			SECTION_SETUP,
			SECTION_ALLPROGRAM,
			SECTION_VERTEXPROGRAM,
			SECTION_FRAGMENTPROGRAM
		};

		struct SParserOutput
		{
			CString m_VertexProgram;
			CString m_FragmentProgram;
			TArray<CString> m_Setup;
		};

	public:
		static void 				Clear();
		static void 				RecompileAll();

		static void					AddGlobalDefine(const CString &);
		static void					AddSearchDirectory(const CString &);
		static CShader*				Create(const SShaderDesc &);

	private:
		static CShader*				CompileShaderDesc(SShaderDesc *);
		static SShaderDesc*			AddShaderDesc(const SShaderDesc *);
		static SShaderDesc*			FindMatchingShaderDesc(const SShaderDesc *);
		static SShaderDesc*			FindMatchingShaderDesc(const CString &Filename);

		static bool					CompileShader(int hShader);
		static bool					CompileShader(SShaderDesc *, const TPodArray<int> &, const TPodArray<int> &);
		static void					SetupShader(SShaderDesc *, const SParserOutput &);
		static void					ReadFile(CInputStream &, const CFilePath &, SParserOutput &, ESection = SECTION_VOID);

	private:
		static TArray<SShaderDesc*>	m_ShaderDescs;
		static TArray<CString>		m_GlobalDefines;
		static TArray<CString>		m_SearchDirectories;
	};
}

#endif
