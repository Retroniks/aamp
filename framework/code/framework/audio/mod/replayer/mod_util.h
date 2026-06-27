// ----------------------------------------------------------------
// File: mod_util.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

// ----------------------------------------------------------------
// Class:		FModuleUtil
// Description:	N/A
// ----------------------------------------------------------------
class FModuleUtil
{
public:
	// Convert a Amiga period value to note number
	static int GetNoteFromAmigaPeriod(int Period);
	// Raise a Amiga period value by n half-notes
	static int RaiseAmigaPeriod(int Period, int HalfNotes);

	// Period Tables
	static int16 ms_aS3MPeriodTable[16];					// Note -> Period
	static int16 ms_aS3MFinetuneFreqTable[16];
	static int16 ms_aaMODPeriodTable[16][60];				// Note + Finetune -> Period
	static int16 ms_aXMAmigaPeriodTable[12*10*16 + 16];		// Note + Finetune -> Amiga Period
	static int32 ms_aXMLinearFreqTable[768];				// Period -> Freq
	static int32 ms_aAmigaPeriodRaiseTable[16];				// Period + Half-note -> New period

	// Waveform Tables
	static int16 ms_aSinVibratoTable[64];
	static int8 ms_aXMInstSinVibratoTable[256];

	// XM Panning Table
	static uint32 ms_aXMPanningTable[257];
};
