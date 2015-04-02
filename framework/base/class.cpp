// ----------------------------------------------------------------
// File: class.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/hash/hash.h>
#include <framework/base/container/string.h>
#include "class.h"

FClassFactory::LClassCreate FClassFactory::ms_aClasses[MAX_CLASSES];
int FClassFactory::ms_nClasses = 0;

// ----------------------------------------------------------------
// Function:	CreateRaw
// Description: N/A
// ----------------------------------------------------------------
FClass* FClassFactory::CreateRaw(const FStringHash& Hash)
{
	// FIXME: Linear search is a bad idea
	for (int i = ms_nClasses; i--;)
	{
		if (ms_aClasses[i].m_Hash == Hash)
			return ms_aClasses[i].m_pfnCreate();
	}

#ifdef F_CONFIG_DEBUG
	FLog::Error("Failed to create class '%s'", Hash.GetString().GetPtr());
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
void FClassFactory::Register(const FStringHash& Hash, CreateClassFunc pfnCreateFunc)
{
	F_ASSERT(ms_nClasses < MAX_CLASSES);
	for (int i = 0; i < ms_nClasses; i++)
		F_ASSERT(ms_aClasses[i].m_Hash != Hash);

	LClassCreate Creator;
	Creator.m_Hash = Hash;
	Creator.m_pfnCreate = pfnCreateFunc;

	ms_aClasses[ms_nClasses++] = Creator;
}
