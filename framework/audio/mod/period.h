// ----------------------------------------------------------------
// File: period.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_MODULE_PERIOD
#define FRAMEWORK_MODULE_PERIOD

namespace NFramework
{
	namespace NAudioKit
	{
		int GetNoteFromAmigaPeriod(int Period);
		int RaiseAmigaPeriod(int Period, int HalfNotes);
	}
}

#endif
