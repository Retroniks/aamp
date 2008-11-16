// ----------------------------------------------------------------
// File: shaderfactory.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/hash.h>
#include <framework/base/basicfunctors.h>
#include "shaderfactory.h"
#include "shader.h"

using namespace NFramework;

CString CShaderFactory::m_RootDirectory;
TArray<CString> CShaderFactory::m_GlobalDefines;
TArray<SShaderDesc*> CShaderFactory::m_ShaderDescs;

// ----------------------------------------------------------------
// Name:		AddDefine
// Description: None
// ----------------------------------------------------------------
void NFramework::SShaderDesc::AddDefine(const CString &s, int Value)
{
	char Str[32];
	StringSetInt(Str, 32, Value);
	AddDefine(s, Str);
}

// ----------------------------------------------------------------
// Name:		AddDefine
// Description: None
// ----------------------------------------------------------------
void NFramework::SShaderDesc::AddDefine(const CString &s, fp32 Value)
{
	char Str[32];
	StringSetFloat(Str, 32, Value);
	AddDefine(s, Str);
}

// ----------------------------------------------------------------
// Name:		AddDefine
// Description: None
// ----------------------------------------------------------------
void NFramework::SShaderDesc::AddDefine(const CString &s, const char *pValue /*= 0x0*/)
{
	m_Defines.PushBack(s);

	if (pValue)
	{
		m_Defines.GetLast() += " ";	
		m_Defines.GetLast() += pValue;	
	}
}

// ----------------------------------------------------------------
// Name:		operator ==
// Description: None
// ----------------------------------------------------------------
bool NFramework::SShaderDesc::operator == (const SShaderDesc &Other)
{
	bool Equal = m_Filename == Other.m_Filename &&
		m_Defines == Other.m_Defines &&
		m_Dependencies == Other.m_Dependencies;

	if (Equal)
	{
		Assert(m_Link == Other.m_Link);
	}

	return Equal;
}

//////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Name:		Initialize
// Description: None
// ----------------------------------------------------------------
void NFramework::CShaderFactory::Initialize(const CString &RootDirectory)
{
	m_RootDirectory = RootDirectory;
}

// ----------------------------------------------------------------
// Name:		Finalize
// Description: None
// ----------------------------------------------------------------
void NFramework::CShaderFactory::Finalize()
{
	for (int i = 0; i < m_ShaderDescs.GetSize(); i++)
	{
		delete m_ShaderDescs[i]->m_pShader;
		delete m_ShaderDescs[i];
	}

	m_ShaderDescs.ClearAndDeallocate();
}

// ----------------------------------------------------------------
// Name:		Create
// Description: None
// ----------------------------------------------------------------
CShader* NFramework::CShaderFactory::Create(const SShaderDesc &Desc)
{
	SShaderDesc *pMatchingDesc = FindMatchingShaderDesc(&Desc);

	if (pMatchingDesc == 0x0)
		pMatchingDesc = AddShaderDesc(&Desc);

	if (pMatchingDesc->m_pShader)
		return pMatchingDesc->m_pShader;

	CompileShaderDesc(pMatchingDesc);
	return pMatchingDesc->m_pShader;
}

// ----------------------------------------------------------------
// Name:		CompileShaderDesc
// Description: None
// ----------------------------------------------------------------
CShader* NFramework::CShaderFactory::CompileShaderDesc(SShaderDesc *pDesc)
{
	if (pDesc->m_pShader)
	{
		pDesc->m_pShader->~CShader();
		*pDesc->m_pShader = CShader();
	}
	else
		pDesc->m_pShader = new CShader;

	CShader *pShader = pDesc->m_pShader;

	// Make sure dependencies are compiled
	for (int i = 0; i < pDesc->m_Dependencies.GetSize(); i++)
	{
		const CString &Dependency = pDesc->m_Dependencies[i];

		SShaderDesc *pDependencyDesc = FindMatchingShaderDesc(Dependency);
		Assert(pDependencyDesc && "Dependency descriptor not found");

		if (pDependencyDesc->m_pShader == 0x0)
			CompileShaderDesc(pDependencyDesc);

		pShader->AddDependency(*pDependencyDesc->m_pShader);
	}

	// Complie
	for (int i = 0; i < pDesc->m_Defines.GetSize(); i++)
		pShader->SetDefine(pDesc->m_Defines[i].GetPointer());

	bool CompileOK = pShader->Compile((m_RootDirectory + pDesc->m_Filename).GetPointer());
	Assert(CompileOK);

	if (pDesc->m_Link)
		pShader->Link();

	return pShader;
}

// ----------------------------------------------------------------
// Name:		AddShaderDesc
// Description: None
// ----------------------------------------------------------------
SShaderDesc* NFramework::CShaderFactory::AddShaderDesc(const SShaderDesc *pDesc)
{
	m_ShaderDescs.PushBack(new SShaderDesc(*pDesc));
	return m_ShaderDescs.GetLast();
}

// ----------------------------------------------------------------
// Name:		FindMatchingShaderDesc
// Description: None
// ----------------------------------------------------------------
SShaderDesc* NFramework::CShaderFactory::FindMatchingShaderDesc(const SShaderDesc *pDesc)
{
	for (int i = 0; i < m_ShaderDescs.GetSize(); i++)
	{
		if (*m_ShaderDescs[i] == *pDesc)
			return m_ShaderDescs[i];
	}

	return 0x0;
}

// ----------------------------------------------------------------
// Name:		FindMatchingShaderDesc
// Description: None
// ----------------------------------------------------------------
SShaderDesc* NFramework::CShaderFactory::FindMatchingShaderDesc(const CString &Filename)
{
	for (int i = 0; i < m_ShaderDescs.GetSize(); i++)
	{
		if (m_ShaderDescs[i]->m_Filename == Filename)
			return m_ShaderDescs[i];
	}

	return 0x0;
}

// ----------------------------------------------------------------
// Name:		RecompileAll
// Description: None
// ----------------------------------------------------------------
void NFramework::CShaderFactory::RecompileAll()
{
	NGraphics::SetShader(0);

	for (int i = 0; i < m_ShaderDescs.GetSize(); i++)
		CompileShaderDesc(m_ShaderDescs[i]);
}

// ----------------------------------------------------------------
// Name:		AddGlobalDefine
// Description: None
// ----------------------------------------------------------------
void NFramework::CShaderFactory::AddGlobalDefine(const CString &Define)
{
	m_GlobalDefines.PushBack(Define);
}
