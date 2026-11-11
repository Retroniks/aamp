// ----------------------------------------------------------------
// File: propertykey.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/hash/hash.h>
#include "propertykey.h"

/*
// ----------------------------------------------------------------
// Function:	FHashKey
// Description:	N/A
// ----------------------------------------------------------------
FHashKey::FHashKey(const char* pKey)
{
	m_Hash = FHash32(FString(pKey).GetUpperCase());
}

// ----------------------------------------------------------------
// Function:	FHashKey
// Description:	N/A
// ----------------------------------------------------------------
FHashKey::FHashKey(const FString& Key)
{
	m_Hash = FHash32(Key.GetUpperCase());
}
*/

// ----------------------------------------------------------------
// Function:	GenerateSequential
// Description:	N/A
// ----------------------------------------------------------------
FStringKey FStringKey::GenerateSequential(int Index)
{
	return FStringFormat("%.8i", Index);
}

// ----------------------------------------------------------------
// Function:	CompareKeys
// Description:	Folds to uppercase to keep the order of the old uppercase keys
// ----------------------------------------------------------------
int FStringKey::CompareKeys(const FStringView& Key0, const FStringView& Key1)
{
	const int Length = FMin(Key0.GetLength(), Key1.GetLength());
	for (int i = 0; i < Length; i++)
	{
		const int Difference = int(uint8(FStringTools::ToUpper(Key0[i]))) - int(uint8(FStringTools::ToUpper(Key1[i])));
		if (Difference != 0)
			return Difference;
	}

	return Key0.GetLength() - Key1.GetLength();
}
