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
	char		RiffID[4];
	int32		RiffLength;
	char		WaveID[4];
	char		FmtID[4];
	int32		FmtLength;
	int16   	FormatTag;
	int16		Channels;
	int32		SamplesPerSec;
	int32		AvgBytesPerSec;
	int16		BlockAlign;
	int16		FmtSpecific;
	char		DataID[4];
	uint32		DataLength;
};

static bool ReadWavHeader(NFramework::CInputStream &rStream, SWavHeader &rHeader)
{
	rStream.Read(rHeader.RiffID, 4);
	rStream.ReadLE(rHeader.RiffLength);
	rStream.Read(rHeader.WaveID, 4);
	rStream.Read(rHeader.FmtID, 4);
	rStream.ReadLE(rHeader.FmtLength);
	rStream.ReadLE(rHeader.FormatTag);
	rStream.ReadLE(rHeader.Channels);
	rStream.ReadLE(rHeader.SamplesPerSec);
	rStream.ReadLE(rHeader.AvgBytesPerSec);
	rStream.ReadLE(rHeader.BlockAlign);
	rStream.ReadLE(rHeader.FmtSpecific);
	rStream.Read(rHeader.DataID, 4);
	rStream.ReadLE(rHeader.DataLength);

	if (NFramework::FStringCompare(rHeader.RiffID, "RIFF", 4) ||
		NFramework::FStringCompare(rHeader.WaveID, "WAVE", 4) ||
		NFramework::FStringCompare(rHeader.DataID, "data", 4) ||
		!rHeader.DataID || rHeader.FormatTag != 1)
		return false;
	
	return true;
}

#endif
