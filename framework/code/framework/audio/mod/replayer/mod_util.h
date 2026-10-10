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
	// Get the number of bytes ModPlug ADPCM data of n samples occupies
	static int GetAdpcmSize(int nSamples) { return 16 + (nSamples + 1) / 2; }
	// Decode ModPlug ADPCM data to 8-bit samples, samples past the end of the data are left as they are
	static void DecodeAdpcm(const uint8* pData, int nDataBytes, int8* pDest, int nSamples);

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

	// IT Tables
	static uint32 ms_aITPitchTable[120];					// Note -> 16.16 frequency multiplier
	static int8 ms_aITFineSineData[3*256];					// Waveform + Position -> Value
	static uint32 ms_aITFineLinearSlideUpTable[16];
	static uint32 ms_aITLinearSlideUpTable[257];
	static uint16 ms_aITFineLinearSlideDownTable[16];
	static uint16 ms_aITLinearSlideDownTable[257];
};

#define F_MOD_HANDLE_IO(p) do { if (!(p)) { FLog::Error("Read error at line %d", __LINE__); return false; } } while (0)
