// ----------------------------------------------------------------
// File: wav.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef _FRAMEWORK_WAVE_FILE_
#define _FRAMEWORK_WAVE_FILE_

#include <foo/func/stream.h>
#include <foo/base/string.h>

struct SWavHeader
{
	int8		aRiffID[4];
	int32		RiffLength;
	int8		aWaveID[4];
	int8		aFmtID[4];
	int32		FmtLength;
	int16   	FormatTag;
	int16		Channels;
	int32		SamplesPerSec;
	int32		AvgBytesPerSec;
	int16		BlockAlign;
	int16		FmtSpecific;
	int8		aDataID[4];
	uint32		DataLength;
};

static bool ReadWavHeader(NFoo::CInputStream &rStream, SWavHeader &rHeader)
{
	rStream.Read(rHeader.aRiffID, 4);
	rStream.ReadLE(rHeader.RiffLength);
	rStream.Read(rHeader.aWaveID, 4);
	rStream.Read(rHeader.aFmtID, 4);
	rStream.ReadLE(rHeader.FmtLength);
	rStream.ReadLE(rHeader.FormatTag);
	rStream.ReadLE(rHeader.Channels);
	rStream.ReadLE(rHeader.SamplesPerSec);
	rStream.ReadLE(rHeader.AvgBytesPerSec);
	rStream.ReadLE(rHeader.BlockAlign);
	rStream.ReadLE(rHeader.FmtSpecific);
	rStream.Read(rHeader.aDataID, 4);
	rStream.ReadLE(rHeader.DataLength);

	if (NFoo::StringCompare(rHeader.aRiffID, "RIFF", 4) ||
		NFoo::StringCompare(rHeader.aWaveID, "WAVE", 4) ||
		NFoo::StringCompare(rHeader.aDataID, "data", 4) ||
		!rHeader.aDataID || rHeader.FormatTag != 1)
		return false;
	
	return true;
}

#endif
