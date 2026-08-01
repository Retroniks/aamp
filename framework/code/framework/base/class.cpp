// ----------------------------------------------------------------
// File: class.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/hash/hash.h>
#include <framework/base/container/string.h>
#include "class.h"

FClassFactory::LClassInfo FClassFactory::ms_aClasses[MAX_CLASSES];
int FClassFactory::ms_nClasses = 0;

// ----------------------------------------------------------------
// Function:	CreateRaw
// Description:	N/A
// ----------------------------------------------------------------
FClass* FClassFactory::CreateRaw(const FStringHash& StringHash)
{
	const auto Hash = StringHash.GetHash();
	const int iHashIndex = Hash % MAX_CLASSES;

	// Linear search
	for (int i = 0; i < MAX_CLASSES; ++i)
	{
		const int iClass = (iHashIndex + i) % MAX_CLASSES;

		if (ms_aClasses[iClass].m_pfnCreate == nullptr)
			break; // Not found

		if (ms_aClasses[iClass].m_Hash == Hash)
			return ms_aClasses[iClass].m_pfnCreate();
	}

#ifdef F_ENABLE_STRINGHASH_DEBUG
	FLog::Error("Failed to create class '%s'", StringHash.GetDebugString());
#endif

	return nullptr;
}

// ----------------------------------------------------------------
// Function:	Create
// Description:	N/A
// ----------------------------------------------------------------
FClassSP FClassFactory::Create(const FStringHash& StringHash)
{
	FClass* pClass = CreateRaw(StringHash);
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
// Description:	N/A
// ----------------------------------------------------------------
void FClassFactory::Register(const FStringHash& StringHash, LCreateClassFunc pfnCreateFunc)
{
	F_ASSERT(ms_nClasses < MAX_CLASSES);

	const auto Hash = StringHash.GetHash();
	const int iHashIndex = Hash % MAX_CLASSES;

	// Find empty slot using linear search
	for (int i = 0; i < MAX_CLASSES; ++i)
	{
		const int iClass = (iHashIndex + i) % MAX_CLASSES;

		if (ms_aClasses[iClass].m_pfnCreate == nullptr)
		{
			ms_aClasses[iClass].m_Hash = Hash;
			ms_aClasses[iClass].m_pfnCreate = pfnCreateFunc;
			ms_nClasses++;
			return;
		}

		F_ASSERT(ms_aClasses[iClass].m_Hash != Hash); // Duplicate registration or hash collision
	}

	F_BREAKPOINT; // Hash table full
}
