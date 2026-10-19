// ----------------------------------------------------------------
// File: mod_util.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/container/string.h>

// ----------------------------------------------------------------
// Class:		FModuleUtil
// Description:	N/A
// ----------------------------------------------------------------
class FModuleUtil
{
public:
	// Raise a Amiga period value by n half-notes
	static int RaiseAmigaPeriod(int Period, int HalfNotes);
	// Get the number of bytes ModPlug ADPCM data of n samples occupies
	static int GetAdpcmSize(int nSamples) { return 16 + (nSamples + 1) / 2; }
	// Decode ModPlug ADPCM data to 8-bit samples, samples past the end of the data are left as they are
	static void DecodeAdpcm(const uint8* pData, int nDataBytes, int8* pDest, int nSamples);
	// Get the Impulse Tracker name and version from the 12-bit version field of an IT or S3M header
	static FString GetImpulseTrackerName(uint16 Version);
	// Get the Schism Tracker name and version from the 12-bit version and reserved fields of an IT or S3M header
	static FString GetSchismTrackerName(uint16 Version, uint32 Reserved);
	// Get the OpenMPT name and version from a version with one byte per part
	static FString GetOpenMPTName(uint32 Version);

	// Shared tables
	static int16 ms_aVibratoSineTable[64];					// Position -> Value

	// MOD tables
	static int16 ms_aaMODPeriodTable[16][60];				// Note + Finetune -> Period

	// S3M tables
	static int16 ms_aS3MPeriodTable[12];					// Note -> Period
	static int16 ms_aS3MFinetuneFreqTable[16];				// Finetune -> C4 frequency
	static int32 ms_aS3MPeriodRaiseTable[16];				// Half-note -> 16.16 period multiplier

	// XM tables
	static int32 ms_aXMLinearFreqTable[768];				// Period -> Freq
	static int16 ms_aXMAmigaPeriodTable[12*10*16 + 16];		// Note + Finetune -> Amiga Period
	static int16 ms_aXMMODPeriodTable[96];					// Note -> Period of finetune 0 for MOD played as XM
	static uint32 ms_aXMPanningTable[257];					// Panning -> 16.16 gain
	static int8 ms_aXMAutoVibratoSineTable[256];			// Position -> Value

	// IT tables
	static uint32 ms_aITPitchTable[120];					// Note -> 16.16 frequency multiplier
	static uint32 ms_aITLinearSlideUpTable[257];
	static uint16 ms_aITLinearSlideDownTable[257];
	static uint32 ms_aITFineLinearSlideUpTable[16];
	static uint16 ms_aITFineLinearSlideDownTable[16];
	static int8 ms_aITFineWaveformTable[3*256];				// Waveform + Position -> Value
};

#define F_MOD_HANDLE_IO(p) do { if (!(p)) { FLog::Error("Read error at line %d", __LINE__); return false; } } while (0)
