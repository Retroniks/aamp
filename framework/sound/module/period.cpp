// ----------------------------------------------------------------
// File: period.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <foo/base/math.h>
#include "period.h"

// ----------------------------------------------------------------
// Name:		AmigaPeriodToNote
// Description: None
// ----------------------------------------------------------------
int16 AmigaPeriodToNote(int16 Period)
{
	return int16(96 - 12 * NFoo::log(fp32(Period) / 107) / NFoo::log(2) + 0.5f);
}
