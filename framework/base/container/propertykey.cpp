// ----------------------------------------------------------------
// File: propertykey.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/hash/hash.h>
#include "propertykey.h"

/*
// ----------------------------------------------------------------
// Function:	FHashKey
// Description: N/A
// ----------------------------------------------------------------
FHashKey::FHashKey(const char* pKey)
{
	m_Hash = FHash32(FString(pKey).GetUpperCase());
}

// ----------------------------------------------------------------
// Function:	FHashKey
// Description: N/A
// ----------------------------------------------------------------
FHashKey::FHashKey(const FString& Key)
{
	m_Hash = FHash32(Key.GetUpperCase());
}
*/

// ----------------------------------------------------------------
// Function:	GenerateSequential
// Description: N/A
// ----------------------------------------------------------------
FStringKeyUpper FStringKeyUpper::GenerateSequential(int Index)
{
	return FStringFormat("%.8i", Index);
}

// ----------------------------------------------------------------
// Function:	GenerateSequential
// Description: N/A
// ----------------------------------------------------------------
FStringKey FStringKey::GenerateSequential(int Index)
{
	return FStringFormat("%.8i", Index);
}
