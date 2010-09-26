// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: mod_tables.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_MOD_TABLES_H
#define FRAMEWORK_MOD_TABLES_H

// Period Tables
extern int16		g_MODTable_AmigaPeriod[16][60];			// Note + Finetune -> Period
extern int16		g_MODTable_XMAmigaPeriod[12*8+9];		// Note + Finetune -> Period
extern int32		g_MODTable_XMLinearFreq[768];			// Period -> Freq
extern int32		g_MODTable_AmigaPeriodRaise[16];		// Period + Half-note -> New period
extern int16		g_MODTable_S3MFinetuneFreq[16];

// Waveform Tables
extern int16		g_MODTable_SinVibrato[64];
extern int8			g_MODTable_XMInstSinVibrato[256];

// Functions
int					MOD_GetNoteFromAmigaPeriod(int Period);
int					MOD_RaiseAmigaPeriod(int Period, int HalfNotes);

#endif
