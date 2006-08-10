// ----------------------------------------------------------------
// File: tables.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_AUDIO_MODULE_TABLES
#define FRAMEWORK_AUDIO_MODULE_TABLES

namespace NFramework
{
	// Rates used by amiga mod player
	const int32 PAL_RATE	= 3546894;
	const int32 NTSC_RATE	= 3579545;

	// Period Tables
	extern int16		AmigaPeriodTable[16][60];		// Note + Finetune -> Period
	extern int16		XMAmigaPeriodTable[12*8+9];		// Note + Finetune -> Period
	extern int32		XMLinearFreqTable[768];			// Period -> Freq
	extern int32		AmigaPeriodRaiseTable[16];		// Period + Half-note -> New period
	extern int16		S3MFinetuneFreqTable[16];

	// Waveform Tables
	extern int16		SinVibratoTable[64];
	extern int8			XMInstSinVibratoTable[256];

	// Others
	extern uint8		ProtrackerPanTable[4];
}

#endif
