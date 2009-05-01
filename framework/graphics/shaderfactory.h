// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: shaderfactory.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_SHADERFACTORY
#define FRAMEWORK_SHADERFACTORY

#include <framework/base/array.h>
#include <framework/base/podarray.h>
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
			SECTION_SHARED,
			SECTION_VERTEXSHADER,
			SECTION_FRAGMENTSHADER
		};

	public:
		static void 				Initialize(const CString &RootDirectory);
		static void 				Finalize();
		static void 				RecompileAll();

		static void					AddGlobalDefine(const CString &);
		static CShader*				Create(const SShaderDesc &);

	private:
		static CShader*				CompileShaderDesc(SShaderDesc *);
		static SShaderDesc*			AddShaderDesc(const SShaderDesc *);
		static SShaderDesc*			FindMatchingShaderDesc(const SShaderDesc *);
		static SShaderDesc*			FindMatchingShaderDesc(const CString &Filename);

		static bool					CompileShader(int hShader);
		static bool					CompileShader(SShaderDesc *, const TPodArray<int> &, const TPodArray<int> &);
		static void					ReadFile(CInputStream &, const CFilePath &, CString &, CString &, ESection = SECTION_SHARED);

	private:
		static CString				m_RootDirectory;
		static TArray<CString>		m_GlobalDefines;
		static TArray<SShaderDesc*>	m_ShaderDescs;
	};
}

#endif
