// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: classfactory.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/hash.h>
#include <framework/base/string.h>
#include "rtc.h"

using namespace NFramework;

int CRuntimeClassFactory::m_nCreators = 0;
CRuntimeClassFactory::SClassProxy CRuntimeClassFactory::m_pClasses[MAX_CLASSES];

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CRuntimeClassFactory
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
NFramework::CRuntimeClassFactory::CRuntimeClassFactory()
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CRuntimeClassFactory
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
NFramework::CRuntimeClassFactory::~CRuntimeClassFactory()
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CreateRaw
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CRuntimeClass* NFramework::CRuntimeClassFactory::CreateRaw(int32 Hash)
{
	for (int i = m_nCreators; i--;)
	{
		if (m_pClasses[i].m_Hash == Hash)
			return m_pClasses[i].m_pfnCreate();
	}

	return 0x0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CreateRaw
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CRuntimeClass* NFramework::CRuntimeClassFactory::CreateRaw(const char *pClassName)
{
	return CreateRaw(GetClassHash(pClassName));
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CreateRaw
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CRuntimeClass* NFramework::CRuntimeClassFactory::CreateRaw(const CString &ClassName)
{
	return CreateRaw(GetClassHash(ClassName.GetPointer()));
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Create
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CRuntimeClassSPtr NFramework::CRuntimeClassFactory::Create(int32 Hash)
{
	CRuntimeClass *pRTC = CreateRaw(Hash);
	CRuntimeClassSPtr RTC;

	if (pRTC)
	{
		RTC.Reset(pRTC);
		RTC->m_WeakThis = RTC;
	}

	return RTC;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Create
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CRuntimeClassSPtr NFramework::CRuntimeClassFactory::Create(const char *pClassName)
{
	return Create(GetClassHash(pClassName));
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Create
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CRuntimeClassSPtr NFramework::CRuntimeClassFactory::Create(const CString &ClassName)
{
	return Create(GetClassHash(ClassName.GetPointer()));
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Register
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CRuntimeClassFactory::Register(int32 Hash, CreateClassFunc pfnCreateFunc)
{
	F_ASSERT(m_nCreators < MAX_CLASSES);
	for (int i = 0; i < m_nCreators; i++)
		F_ASSERT(m_pClasses[i].m_Hash != Hash);

	SClassProxy Creator;
	Creator.m_Hash = Hash;
	Creator.m_pfnCreate = pfnCreateFunc;

	m_pClasses[m_nCreators++] = Creator;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Register
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CRuntimeClassFactory::Register(const char *pClassName, CreateClassFunc pfnCreateFunc)
{
	Register(GetClassHash(pClassName), pfnCreateFunc);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetClassHash
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int32 NFramework::CRuntimeClassFactory::GetClassHash(const char *pClassName)
{
	return GetHash(pClassName);
}
