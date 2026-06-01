// ----------------------------------------------------------------
// File: guid.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/system/system.h>
#include <framework/base/random/random.h>
#include "guid.h"

// ----------------------------------------------------------------
// Function:	FGuid64
// Description:	N/A
// ----------------------------------------------------------------
FGuid64::FGuid64(const FString& Str)
{
	F_ASSERT(Str.GetLength() == 16);

	uint32 High;
	uint32 Low;

	Str.GetSubstring(0, 8).Parse("%x", &High);
	Str.GetSubstring(8, 16).Parse("%x", &Low);

	m_Value64 = ((uint64)High << 32) | (uint64)Low;
}

// ----------------------------------------------------------------
// Function:	Generate
// Description:	N/A
// ----------------------------------------------------------------
void FGuid64::Generate()
{
	const uint32 a = (uint32)FPlatform::GetLocalTime();
	const uint32 b = FRandom::ms_Global.RandomUInt32();
	m_Value64 = ((uint64)a << (uint64)32) | (uint64)b;
}

// ----------------------------------------------------------------
// Function:	GetStringValue
// Description:	N/A
// ----------------------------------------------------------------
FString FGuid64::GetStringValue() const
{
	return FStringFormat("%.16llx", m_Value64);
}
