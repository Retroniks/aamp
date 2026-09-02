// ----------------------------------------------------------------
// File: timeofday.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/container/string.h>
#include "timeofday.h"

// ----------------------------------------------------------------
// Function:	ToString
// Description:	N/A
// ----------------------------------------------------------------
FString FTimeOfDay::ToString() const
{
	return FStringFormat("%02i:%02i:%02i.%03i", GetHour(), GetMinute(), GetSecond(), GetMillisecond());
}
