// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: class.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/hash.h>
#include <framework/base/string.h>
#include "class.h"

int FClassFactory::m_nClasses = 0;
FClassFactory::LClassCreate FClassFactory::m_pClasses[MAX_CLASSES];

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FClassFactory
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FClassFactory::FClassFactory()
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FClassFactory
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FClassFactory::~FClassFactory()
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CreateRaw
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FClass* FClassFactory::CreateRaw(uint32 Hash)
{
	for (int i = m_nClasses; i--;)
	{
		if (m_pClasses[i].m_Hash == Hash)
			return m_pClasses[i].m_pfnCreate();
	}

	FTraceMsg("Failed to create class 0x%x\n", Hash);

	return 0x0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CreateRaw
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FClass* FClassFactory::CreateRaw(const char* pClassName)
{
	return CreateRaw(FHash32(pClassName));
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CreateRaw
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FClass* FClassFactory::CreateRaw(const FString& ClassName)
{
	return CreateRaw(FHash32(ClassName.GetPtr()));
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Create
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FClassSP FClassFactory::Create(uint32 Hash)
{
	FClass* pClass = CreateRaw(Hash);
	FClassSP Class;

	if (pClass)
	{
		Class.Reset(pClass);
		Class->m_This = Class;
	}

	return Class;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Create
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FClassSP FClassFactory::Create(const char* pClassName)
{
	return Create(FHash32(pClassName));
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Create
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FClassSP FClassFactory::Create(const FString& ClassName)
{
	return Create(FHash32(ClassName.GetPtr()));
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Register
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FClassFactory::Register(uint32 Hash, CreateClassFunc pfnCreateFunc)
{
	F_ASSERT(m_nClasses < MAX_CLASSES);
	for (int i = 0; i < m_nClasses; i++)
		F_ASSERT(m_pClasses[i].m_Hash != Hash);

	LClassCreate Creator;
	Creator.m_Hash = Hash;
	Creator.m_pfnCreate = pfnCreateFunc;

	m_pClasses[m_nClasses++] = Creator;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Register
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FClassFactory::Register(const char* pClassName, CreateClassFunc pfnCreateFunc)
{
	Register(FHash32(pClassName), pfnCreateFunc);
}
