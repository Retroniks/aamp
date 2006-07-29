// ----------------------------------------------------------------
// File: period.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <foo/base/math.h>
#include "period.h"
#include "tables.h"

using namespace NFramework;

inline fp32 log2(fp32 x) { return NFoo::log(x) * 1.442695041; }

// ----------------------------------------------------------------
// Name:		GetNoteFromAmigaPeriod
// Description: None
// ----------------------------------------------------------------
int GetNoteFromAmigaPeriod(int Period)
{
	return int(96 - 12*log2(fp32(Period) / 107.0f) + 0.5f);
}

// ----------------------------------------------------------------
// Name:		RaiseAmigaPeriod
// Description: None
// ----------------------------------------------------------------
int RaiseAmigaPeriod(int Period, int HalfNotes)
{
	return Period * AmigaPeriodRaiseTable[HalfNotes] >> 16;
}
