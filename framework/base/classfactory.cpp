// ----------------------------------------------------------------
// File: classfactory.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/hash.h>
#include <framework/base/string.h>
#include "classfactory.h"

using namespace NFramework;

int CClassFactory::m_NumCreators = 0;
CClassFactory::SCreator CClassFactory::m_Creators[MAX_CREATORS];

// ----------------------------------------------------------------
// Name:		CClassFactory
// Description: None
// ----------------------------------------------------------------
NFramework::CClassFactory::CClassFactory()
{
}

// ----------------------------------------------------------------
// Name:		CClassFactory
// Description: None
// ----------------------------------------------------------------
NFramework::CClassFactory::~CClassFactory()
{
}

// ----------------------------------------------------------------
// Name:		Create
// Description: None
// ----------------------------------------------------------------
void* NFramework::CClassFactory::Create(int32 Tag)
{
	for (int i = 0; i < m_NumCreators; i++)
	{
		if (m_Creators[i].m_Tag == Tag)
			return m_Creators[i].m_pfnFunc();
	}

	return 0x0;
}

// ----------------------------------------------------------------
// Name:		Create
// Description: None
// ----------------------------------------------------------------
void* NFramework::CClassFactory::Create(const char *pClassName)
{
	return Create(GetClassTag(pClassName));
}

// ----------------------------------------------------------------
// Name:		Create
// Description: None
// ----------------------------------------------------------------
void* NFramework::CClassFactory::Create(const CString &ClassName)
{
	return Create(GetClassTag(ClassName.GetPointer()));
}

// ----------------------------------------------------------------
// Name:		Register
// Description: None
// ----------------------------------------------------------------
void NFramework::CClassFactory::Register(int32 Tag, CreateClassFunc pfnCreateFunc)
{
	FW_ASSERT(m_NumCreators < MAX_CREATORS);
	for (int i = 0; i < m_NumCreators; i++)
		FW_ASSERT(m_Creators[i].m_Tag != Tag);

	SCreator Creator;
	Creator.m_Tag = Tag;
	Creator.m_pfnFunc = pfnCreateFunc;

	m_Creators[m_NumCreators++] = Creator;
}

// ----------------------------------------------------------------
// Name:		Register
// Description: None
// ----------------------------------------------------------------
void NFramework::CClassFactory::Register(const char *pClassName, CreateClassFunc pfnCreateFunc)
{
	Register(GetClassTag(pClassName), pfnCreateFunc);
}

// ----------------------------------------------------------------
// Name:		GetClassTag
// Description: None
// ----------------------------------------------------------------
int32 NFramework::CClassFactory::GetClassTag(const char *pClassName)
{
	return GetHash(pClassName);
}
