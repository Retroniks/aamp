// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: mod_tables.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_MOD_TABLES
#define FRAMEWORK_MOD_TABLES

namespace NFramework
{
	namespace NAudioKit
	{
		// Period Tables
		extern int16		g_ModTable_AmigaPeriod[16][60];			// Note + Finetune -> Period
		extern int16		g_ModTable_XMAmigaPeriod[12*8+9];		// Note + Finetune -> Period
		extern int32		g_ModTable_XMLinearFreq[768];			// Period -> Freq
		extern int32		g_ModTable_AmigaPeriodRaise[16];		// Period + Half-note -> New period
		extern int16		g_ModTable_S3MFinetuneFreq[16];

		// Waveform Tables
		extern int16		g_ModTable_SinVibrato[64];
		extern int8			g_ModTable_XMInstSinVibrato[256];

		// Functions
		int					Mod_GetNoteFromAmigaPeriod(int Period);
		int					Mod_RaiseAmigaPeriod(int Period, int HalfNotes);
	}
}

#endif
