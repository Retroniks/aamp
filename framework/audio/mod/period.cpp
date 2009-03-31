// ----------------------------------------------------------------
// File: period.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/libc.h>
#include "modtables.h"
#include "period.h"

using namespace NFramework;

// ----------------------------------------------------------------
// Function:	GetNoteFromAmigaPeriod
// Description: None
// ----------------------------------------------------------------
int NFramework::NAudioKit::GetNoteFromAmigaPeriod(int Period)
{
	return int(96 - 12*Log2(fp32(Period) / 107.0f) + 0.5f);
}

// ----------------------------------------------------------------
// Function:	RaiseAmigaPeriod
// Description: None
// ----------------------------------------------------------------
int NFramework::NAudioKit::RaiseAmigaPeriod(int Period, int HalfNotes)
{
	return Period * AmigaPeriodRaiseTable[HalfNotes] >> 16;
}
