// ----------------------------------------------------------------
// File: wav.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/memory/memory.h>
#include <framework/base/stream/stream.h>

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

static bool ReadWavHeader(FInputStream& rStream, SWavHeader& rHeader)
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

	if (FStringTools::Compare(rHeader.RiffID, "RIFF", 4) ||
		FStringTools::Compare(rHeader.WaveID, "WAVE", 4) ||
		FStringTools::Compare(rHeader.DataID, "data", 4) ||
		!rHeader.DataID || rHeader.FormatTag != 1)
		return false;

	return true;
}
