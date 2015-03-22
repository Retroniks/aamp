// ----------------------------------------------------------------
// File: mod_format_mod.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifdef MODULE_MOD

#include <framework/base/math/math.h>
#include <framework/base/stream/stream.h>
#include <framework/base/container/string.h>
#include <framework/audio/audiodrv.h>
#include "mod_fasttracker2.h"
#include "mod_protracker.h"
#include "mod_tables.h"
#include "mod.h"

enum
{
	MOD_MODE_PROTRACKER,
	MOD_MODE_FASTTRACKER
};

const uint8 ProtrackerPanTable[4] =  { 16, 255-16, 255-16, 16 };

// ----------------------------------------------------------------
// Function:	MOD_CheckType
// Description: N/A
// ----------------------------------------------------------------
static bool MOD_CheckType(char Signature[4], int& rNumSamples, int& rNumChannels, int& rPlaybackMode)
{
	/*
	"M.K."  Protracker 4 channel
	"M!K!"  Protracker 4 channel
	"FLT4"  Startracker 4 channel
	"FLT8"  Startracker 8 channel
	"4CHN"  Fasttracker 4 channel
	"6CHN"  Fasttracker 6 channel
	"8CHN"  Fasttracker 8 channel
	"CD81"  Atari oktalyzer 8 channel
	"OKTA"  Atari oktalyzer 8 channel
	"16CN"  Taketracker 16 channel
	"32CN"  Taketracker 32 channel
	"    "  15-instrument 4 channel
	*/

	rPlaybackMode = MOD_MODE_PROTRACKER;

	if (!FStringTools::Compare(Signature, "M.K.", 4) ||
		!FStringTools::Compare(Signature, "M!K!", 4) ||
		!FStringTools::Compare(Signature, "FLT4", 4))
	{
		// 4 channels, 31 instruments
		rNumSamples = 31;
		rNumChannels = 4;
	}
	else if (!FStringTools::Compare(Signature, "2CHN", 4))
	{
		// 2 channels, 31 instruments
		rNumSamples = 31;
		rNumChannels = 2;
		rPlaybackMode = MOD_MODE_FASTTRACKER;
	}
	else if(!FStringTools::Compare(Signature, "4CHN", 4))
	{
		// 4 channels, 31 instruments
		rNumSamples = 31;
		rNumChannels = 4;
		rPlaybackMode = MOD_MODE_FASTTRACKER;
	}
	else if(!FStringTools::Compare(Signature, "6CHN", 4))
	{
		// 4 channels, 31 instruments
		rNumSamples = 31;
		rNumChannels = 6;
		rPlaybackMode = MOD_MODE_FASTTRACKER;
	}
	else if(!FStringTools::Compare(Signature, "8CHN", 4))
	{
		// 8 channels, 31 instruments
		rNumSamples = 31;
		rNumChannels = 8;
		rPlaybackMode = MOD_MODE_FASTTRACKER;
	}
	else if(!FStringTools::Compare(Signature, "CD81", 4))
	{
		// 8 channels, 31 instruments
		rNumSamples = 31;
		rNumChannels = 8;
	}
	else if(!FStringTools::Compare(Signature + 2, "CH", 2))
	{
		// 10CH - 32CH, 31 instruments
		Signature[2] = 0;
		int Channels = FString(Signature).ParseInt32();

		if (Channels < 10 || Channels > 32)
			return false;

		rNumSamples = 31;
		rNumChannels = Channels;
		rPlaybackMode = MOD_MODE_FASTTRACKER;
	}
	else
	{
		// Oldest of them all... 4 channels, 15 instruments
		rNumSamples = 15;
		rNumChannels = 4;
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	MOD_LoadSample
// Description: N/A
// ----------------------------------------------------------------
static bool MOD_LoadSample(FInputStream& rStream, FMODSong::LInstrument& rInstrument)
{
	uint16	Length;
	uint8	Volume;
	uint8	FineTune;
	uint16	LoopStart;
	uint16	LoopLength;

	// All mod-instruments has one sample
	rInstrument.AllocateSamples(1);

	FMODSong::LSample& rSample = rInstrument.GetSampleRef(0);

	// Read
	rStream.Seek(F_SEEK_CURRENT, 22); // Name
	rStream.ReadBE(Length);
	rStream.ReadBE(FineTune);
	rStream.ReadBE(Volume);
	rStream.ReadBE(LoopStart);
	rStream.ReadBE(LoopLength);

	// Assign
	rSample.m_bValid		= true;
	rSample.m_FineTune		= FineTune & 0xF;
	rSample.m_Volume		= Volume;
	rSample.m_Pan			= 128;
	rSample.m_LoopStart		= LoopStart * 2;
	rSample.m_LoopEnd		= rSample.m_LoopStart + LoopLength * 2;
	rSample.m_nSamples		= Length * 2;
	rSample.m_pData			= nullptr;
	rSample.m_RelativeNote	= 0;

	if (rSample.m_nSamples == 0)
		rSample.m_bValid = false;

	if (rSample.m_LoopEnd > rSample.m_nSamples)
		rSample.m_LoopEnd = rSample.m_nSamples;

	if (LoopLength > 2)
		rSample.m_PlayMode = MOD_PLAYMODE_LOOP;
	else
		rSample.m_PlayMode = MOD_PLAYMODE_NORMAL;

	return true;
}

// ----------------------------------------------------------------
// Function:	MOD_LoadPattern
// Description: N/A
// ----------------------------------------------------------------
static bool MOD_LoadPattern(FInputStream& rStream, FMODSong::LPattern& rPattern, int NumChannels, int PlaybackMode)
{
	rPattern.m_Length = 64;

	int NumNotes = rPattern.m_Length * NumChannels;

	FMODSong::LNote Note;
	FArray<FMODSong::LNote> Notes;

	for (int i = 0; i < NumNotes; i++)
	{
		uint8 Bytes[4];
		rStream.Read(Bytes, 4);

		int16 Period = ((Bytes[0] & 0xF) << 8) + Bytes[1];

		Note.m_iInstrument		= (Bytes[0] & 0xF0) + (Bytes[2] >> 4) - 1;
		Note.m_Effect			= Bytes[2] & 0xF;
		Note.m_EffectParam		= Bytes[3];
		Note.m_VolumeColumn		= 0; // Volume column not used in mod
		Note.m_Index			= i;

		// Convert Amiga periods to notes
		if (PlaybackMode == MOD_MODE_PROTRACKER)
		{
			// ProTracker
			if (Period > 0)
			{
				int NoteNumber = -1;

				// Reverse-search in the lookup table
				for (int k = 0; k < 60; k++)
				{
					if (Period >= g_MODTable_AmigaPeriod[0][k] - 1 && Period <= g_MODTable_AmigaPeriod[0][k] + 1)
					{
						NoteNumber = k;
						break;
					}
				}

				if (NoteNumber == -1)
				{
					// FIXME: no note found
					FLog::Warning("MOD: No matching note found for period '%d'", Period);
					return false;
				}
				else
					Note.m_Note = NoteNumber;
			}
			else
				Note.m_Note = -1;
		}
		else
		{
			// FastTracker
			if (Period > 0)
				Note.m_Note = MOD_GetNoteFromAmigaPeriod(Period) - 2*12;
			else
				Note.m_Note = -1;
		}


		// Only add non-empty nodes
		if (!Note.IsEmpty())
			Notes.PushBack(Note);
	}

	// Copy notes to pattern
	rPattern.Allocate(Notes.GetLength());

	for (int i = 0; i < Notes.GetLength(); i++)
		rPattern.m_pNotes[i] = Notes[i];

	return true;
}

// ----------------------------------------------------------------
// Function:	LoadMOD
// Description: N/A
// ----------------------------------------------------------------
bool FMODSong::LoadMOD(FInputStream& rStream, FMODInfo* pModuleInfo)
{
	CleanUp();

	if (rStream.IsReady() == false)
		return false;

	int NumSamples;
	int NumChannels;
	int PlaybackMode;

	// Signature
	char Signature[4] = { 0 };

	rStream.Seek(F_SEEK_BEGIN, 1080);
	rStream.Read(Signature, 4);

	if (!MOD_CheckType(Signature, NumSamples, NumChannels, PlaybackMode))
		return false;

	if (NumChannels > MOD_MAX_TRACKS || NumSamples > MOD_MAX_INSTRUMENTS)
		return false;

	// Song name
	char SongName[21] = { 0 };

	rStream.Seek(F_SEEK_BEGIN, 0);
	rStream.Read(SongName, 20);

	// Read samples
	AllocateInstruments(NumSamples);

	for (int i = 0; i < m_nInstruments; i++)
	{
		if (!MOD_LoadSample(rStream, m_pInstruments[i]))
			return false;

		m_pInstruments[i].m_bValid = m_pInstruments[i].GetSampleRef(0).m_bValid;
	}

	m_nOrders = rStream.ReadBE<uint8>();
	/*m_iRestartPosition =*/ rStream.ReadBE<uint8>();
	m_iRestartPosition = 0;

	if (m_nOrders > MOD_MAX_ORDERS)
		return false;

	// Read pattern orders
	rStream.Read(m_PatternOrders, 128);

	// Count patterns on disk
	int NumPatterns = 0;

	for (int i = 0; i < 128; i++)
	{
		if (NumPatterns < m_PatternOrders[i])
			NumPatterns = m_PatternOrders[i];
	}

	// Increase pattern count by one and check if the value is sane
	if (++NumPatterns > MOD_MAX_PATTERNS)
		return false;

	AllocatePatterns(NumPatterns);

	// Old mod format doesn't have signature bytes
	if (NumSamples != 15)
		rStream.ReadBE<uint32>();

	// Read pattern data
	for (int i = 0; i < NumPatterns; i++)
	{
		if (!MOD_LoadPattern(rStream, m_pPatterns[i], NumChannels, PlaybackMode))
			return false;
	}

	// Read sample data
	for (int i = 0; i < m_nInstruments; i++)
	{
		LSample& rSample = m_pInstruments[i].GetSampleRef(0);

		if (!rSample.m_bValid)
			continue;

		// Convert fine tune if in FastTracker mode
		if (PlaybackMode == MOD_MODE_FASTTRACKER)
		{
			if (rSample.m_FineTune > 7)
				rSample.m_FineTune = (rSample.m_FineTune-16) * 256/16; // Negative
			else
				rSample.m_FineTune = rSample.m_FineTune * 256/16; // Positive
		}

		rSample.AllocateData();

		// Read data
		const int nRead = (int)rStream.Read(rSample.m_pData, rSample.m_nSamples);
		FMemory::Zero(rSample.m_pData + nRead, rSample.m_nSamples - nRead);

		// Convert to int16
		for (uint j = rSample.m_nSamples; j--;)
			rSample.m_pData[j] = ((int8*)rSample.m_pData)[j] << 8;
	}

	// Set channel panning
	for (int i = 0; i < NumChannels; i++)
		m_InitialPan[i] = ProtrackerPanTable[i&3];

	// Initialize
	m_nTracks = NumChannels;
	m_InitialBPM = 125;
	m_InitialSpeed = 6;
	m_InitialGlobalVolume = 64;
	m_Emulation = PlaybackMode == MOD_MODE_PROTRACKER ? MOD_EMULATION_PT : MOD_EMULATION_FT2;
	m_FormatFlags = FMODTrack_FastTracker2::FLAG_PERIOD_SCALE_AMIGA | FMODTrack_FastTracker2::FLAG_NO_PAN_POSITION_RESET;
	m_bReady = true;

	Prepare();

	// Module info
	if (pModuleInfo)
	{
		pModuleInfo->m_Format = NumSamples == 15 ? "15 sample MOD" : "31 sample MOD";
		pModuleInfo->m_Name = SongName;
		pModuleInfo->m_TrackerName = "N/A";
		pModuleInfo->m_Comment = "N/A";

		pModuleInfo->m_Name.Trim();
	}

	return true;
}

#endif
