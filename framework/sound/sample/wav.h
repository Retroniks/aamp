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

static bool ReadWavHeader(NFoo::CInputStream &_rStream, SWavHeader &_rHeader)
{
	_rStream.Read(_rHeader.aRiffID, 4);
	_rStream.ReadLE(_rHeader.RiffLength);
	_rStream.Read(_rHeader.aWaveID, 4);
	_rStream.Read(_rHeader.aFmtID, 4);
	_rStream.ReadLE(_rHeader.FmtLength);
	_rStream.ReadLE(_rHeader.FormatTag);
	_rStream.ReadLE(_rHeader.Channels);
	_rStream.ReadLE(_rHeader.SamplesPerSec);
	_rStream.ReadLE(_rHeader.AvgBytesPerSec);
	_rStream.ReadLE(_rHeader.BlockAlign);
	_rStream.ReadLE(_rHeader.FmtSpecific);
	_rStream.Read(_rHeader.aDataID, 4);
	_rStream.ReadLE(_rHeader.DataLength);

	if (NFoo::StringCompare(_rHeader.aRiffID, "RIFF", 4) ||
		NFoo::StringCompare(_rHeader.aWaveID, "WAVE", 4) ||
		NFoo::StringCompare(_rHeader.aDataID, "data", 4) ||
		!_rHeader.aDataID || _rHeader.FormatTag != 1)
		return false;
	
	return true;
}

#endif
