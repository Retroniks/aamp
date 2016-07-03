// ----------------------------------------------------------------
// File: mod_util.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

// ----------------------------------------------------------------
// Class:		FModuleUtil
// Description: N/A
// ----------------------------------------------------------------
class FModuleUtil
{
public:
	// Convert a Amiga period value to note number
	static int GetNoteFromAmigaPeriod(int Period);
	// Raise a Amiga period value by n half-notes
	static int RaiseAmigaPeriod(int Period, int HalfNotes);

	// Period Tables
	static int16 ms_AmigaPeriodTable[16][60];		// Note + Finetune -> Period
	static int16 ms_XMAmigaPeriodTable[12*8+9];		// Note + Finetune -> Period
	static int32 ms_XMLinearFreqTable[768];			// Period -> Freq
	static int32 ms_AmigaPeriodRaiseTable[16];		// Period + Half-note -> New period
	static int16 ms_S3MFinetuneFreqTable[16];

	// Waveform Tables
	static int16 ms_SinVibratoTable[64];
	static int8 ms_XMInstSinVibratoTable[256];
};
