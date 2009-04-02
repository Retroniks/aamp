// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: wav.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_AUDIO_WAV
#define FRAMEWORK_AUDIO_WAV

#include <framework/base/libc.h>
#include <framework/base/stream.h>

struct SWavHeader
{
	char		aRiffID[4];
	int32		RiffLength;
	char		aWaveID[4];
	char		aFmtID[4];
	int32		FmtLength;
	int16   	FormatTag;
	int16		Channels;
	int32		SamplesPerSec;
	int32		AvgBytesPerSec;
	int16		BlockAlign;
	int16		FmtSpecific;
	char		aDataID[4];
	uint32		DataLength;
};

static bool ReadWavHeader(NFramework::CInputStream &rStream, SWavHeader &rHeader)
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

	if (NFramework::StringCompare(rHeader.aRiffID, "RIFF", 4) ||
		NFramework::StringCompare(rHeader.aWaveID, "WAVE", 4) ||
		NFramework::StringCompare(rHeader.aDataID, "data", 4) ||
		!rHeader.aDataID || rHeader.FormatTag != 1)
		return false;
	
	return true;
}

#endif
