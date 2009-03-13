// ----------------------------------------------------------------
// File: classfactory.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/hash.h>
#include <framework/base/string.h>
#include "rtc.h"

using namespace NFramework;

int CRuntimeClassFactory::m_nCreators = 0;
CRuntimeClassFactory::SCreator CRuntimeClassFactory::m_pCreators[MAX_CREATORS];

// ----------------------------------------------------------------
// Name:		CRuntimeClassFactory
// Description: None
// ----------------------------------------------------------------
NFramework::CRuntimeClassFactory::CRuntimeClassFactory()
{
}

// ----------------------------------------------------------------
// Name:		CRuntimeClassFactory
// Description: None
// ----------------------------------------------------------------
NFramework::CRuntimeClassFactory::~CRuntimeClassFactory()
{
}

// ----------------------------------------------------------------
// Name:		Create
// Description: None
// ----------------------------------------------------------------
CRuntimeClass* NFramework::CRuntimeClassFactory::Create(int32 Tag)
{
	for (int i = 0; i < m_nCreators; i++)
	{
		if (m_pCreators[i].m_Tag == Tag)
			return m_pCreators[i].m_pfnFunc();
	}

	return 0x0;
}

// ----------------------------------------------------------------
// Name:		Create
// Description: None
// ----------------------------------------------------------------
CRuntimeClass* NFramework::CRuntimeClassFactory::Create(const char *pClassName)
{
	return Create(GetClassTag(pClassName));
}

// ----------------------------------------------------------------
// Name:		Create
// Description: None
// ----------------------------------------------------------------
CRuntimeClass* NFramework::CRuntimeClassFactory::Create(const CString &ClassName)
{
	return Create(GetClassTag(ClassName.GetPointer()));
}

// ----------------------------------------------------------------
// Name:		Register
// Description: None
// ----------------------------------------------------------------
void NFramework::CRuntimeClassFactory::Register(int32 Tag, CreateClassFunc pfnCreateFunc)
{
	FW_ASSERT(m_nCreators < MAX_CREATORS);
	for (int i = 0; i < m_nCreators; i++)
		FW_ASSERT(m_pCreators[i].m_Tag != Tag);

	SCreator Creator;
	Creator.m_Tag = Tag;
	Creator.m_pfnFunc = pfnCreateFunc;

	m_pCreators[m_nCreators++] = Creator;
}

// ----------------------------------------------------------------
// Name:		Register
// Description: None
// ----------------------------------------------------------------
void NFramework::CRuntimeClassFactory::Register(const char *pClassName, CreateClassFunc pfnCreateFunc)
{
	Register(GetClassTag(pClassName), pfnCreateFunc);
}

// ----------------------------------------------------------------
// Name:		GetClassTag
// Description: None
// ----------------------------------------------------------------
int32 NFramework::CRuntimeClassFactory::GetClassTag(const char *pClassName)
{
	return GetHash(pClassName);
}
