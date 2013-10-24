// ----------------------------------------------------------------
// File: class.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/hash.h>
#include <framework/base/adt/string.h>
#include "class.h"

int FClassFactory::ms_nClasses = 0;
FClassFactory::LClassCreate FClassFactory::ms_pClasses[MAX_CLASSES];

// ----------------------------------------------------------------
// Function:	FClassFactory
// Description: N/A
// ----------------------------------------------------------------
FClassFactory::FClassFactory()
{
}

// ----------------------------------------------------------------
// Function:	FClassFactory
// Description: N/A
// ----------------------------------------------------------------
FClassFactory::~FClassFactory()
{
}

// ----------------------------------------------------------------
// Function:	CreateRaw
// Description: N/A
// ----------------------------------------------------------------
FClass* FClassFactory::CreateRaw(const FStringHash& Hash)
{
	// FIXME: Linear search is a bad idea
	for (int i = ms_nClasses; i--;)
	{
		if (ms_pClasses[i].m_Hash == Hash)
			return ms_pClasses[i].m_pfnCreate();
	}

#ifdef F_CONFIG_DEBUG
	FTraceMessage("[ClassFactory] Failed to create class '%s'\n", Hash.GetString().GetPtr());
#endif

	return nullptr;
}

// ----------------------------------------------------------------
// Function:	Create
// Description: N/A
// ----------------------------------------------------------------
FClassSP FClassFactory::Create(const FStringHash& Hash)
{
	FClass* pClass = CreateRaw(Hash);
	FClassSP Class;

	if (pClass)
	{
		Class.Reset(pClass);
		Class->ClassConstruct(Class);
	}

	return Class;
}

// ----------------------------------------------------------------
// Function:	Register
// Description: N/A
// ----------------------------------------------------------------
void FClassFactory::Register(uint32 Hash, CreateClassFunc pfnCreateFunc)
{
	F_ASSERT(ms_nClasses < MAX_CLASSES);
	for (int i = 0; i < ms_nClasses; i++)
		F_ASSERT(ms_pClasses[i].m_Hash != Hash);

	LClassCreate Creator;
	Creator.m_Hash = Hash;
	Creator.m_pfnCreate = pfnCreateFunc;

	ms_pClasses[ms_nClasses++] = Creator;
}

// ----------------------------------------------------------------
// Function:	Register
// Description: N/A
// ----------------------------------------------------------------
void FClassFactory::Register(const char* pClassName, CreateClassFunc pfnCreateFunc)
{
	Register(FHash32(pClassName), pfnCreateFunc);
}
