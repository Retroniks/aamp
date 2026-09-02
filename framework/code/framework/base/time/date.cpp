// ----------------------------------------------------------------
// File: date.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/container/string.h>
#include "date.h"

// ----------------------------------------------------------------
// Function:	ToString
// Description:	N/A
// ----------------------------------------------------------------
FString FDate::ToString() const
{
	return FStringFormat("%04i-%02i-%02i", GetYear(), GetMonth(), GetDay());
}
