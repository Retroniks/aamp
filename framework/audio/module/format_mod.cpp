// ----------------------------------------------------------------
// File: format_mod.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifdef MODULE_MOD

#include <framework/base/log.h>
#include <framework/base/libc.h>
#include <framework/base/stream.h>
#include <framework/base/string.h>
#include <framework/audio/audiodevice.h>
#include "module.h"
#include "tables.h"
#include "period.h"
#include "protracker.h"
#include "fasttracker2.h"

using namespace NFramework;
using namespace NAudioKit;

// Constants
enum
{
	MODE_PROTRACKER,
	MODE_FASTTRACKER
};

const uint8 ProtrackerPanTable[4] =  { 16, 255-16, 255-16, 16 };

// ----------------------------------------------------------------
// Name:		CheckType
// Description: None
// ----------------------------------------------------------------
static bool CheckType(char Signature[4], int &rNumSamples, int &rNumChannels, int &rPlaybackMode)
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

	rPlaybackMode = MODE_PROTRACKER;

	if(!StringCompare(Signature, "M.K.", 4) ||
			!StringCompare(Signature, "M!K!", 4) ||
			!StringCompare(Signature, "FLT4", 4))
	{
		// 4 channels, 31 instruments
		rNumSamples = 31;
		rNumChannels = 4;
	}
	else if (!StringCompare(Signature, "2CHN", 4))
	{
		// 2 channels, 31 instruments
		rNumSamples = 31;
		rNumChannels = 2;
		rPlaybackMode = MODE_FASTTRACKER;
	}
	else if(!StringCompare(Signature, "4CHN", 4))
	{
		// 4 channels, 31 instruments
		rNumSamples = 31;
		rNumChannels = 4;
		rPlaybackMode = MODE_FASTTRACKER;
	}
	else if(!StringCompare(Signature, "6CHN", 4))
	{
		// 4 channels, 31 instruments
		rNumSamples = 31;
		rNumChannels = 6;
		rPlaybackMode = MODE_FASTTRACKER;
	}
	else if(!StringCompare(Signature, "8CHN", 4))
	{
		// 8 channels, 31 instruments
		rNumSamples = 31;
		rNumChannels = 8;
		rPlaybackMode = MODE_FASTTRACKER;
	}
	else if(!StringCompare(Signature, "CD81", 4))
	{
		// 8 channels, 31 instruments
		rNumSamples = 31;
		rNumChannels = 8;
	}
	else if(!StringCompare(Signature + 2, "CH", 2))
	{
		// 10CH - 32CH, 31 instruments
		Signature[2] = 0;
		int Channels = CString(Signature).GetInt();

		if (Channels < 10 || Channels > 32)
			return false;

		rNumSamples = 31;
		rNumChannels = Channels;
		rPlaybackMode = MODE_FASTTRACKER;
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
// Name:		LoadMODSample
// Description: None
// ----------------------------------------------------------------
static bool LoadMODSample(CInputStream &rStream, CModule::CInstrument &rInstrument)
{
	uint16	Length;
	uint8	Volume;
	uint8	FineTune;
	uint16	LoopStart;
	uint16	LoopLength;

	// All mod-instruments has one sample
	rInstrument.AllocateSamples(1);

	CModule::CSample &rSample = rInstrument.GetSampleRef(0);

	// Read
	rStream.Seek(CInputStream::S_CURRENT, 22); // Name
	rStream.ReadBE(Length);
	rStream.ReadBE(FineTune);
	rStream.ReadBE(Volume);
	rStream.ReadBE(LoopStart);
	rStream.ReadBE(LoopLength);

    // Assign
	rSample.m_bValid			= true;
	rSample.m_FineTune		= FineTune & 0xF;
	rSample.m_Volume		= Volume;
	rSample.m_Pan			= 128;
	rSample.m_LoopStart		= LoopStart * 2;
	rSample.m_LoopEnd		= rSample.m_LoopStart + LoopLength * 2;
	rSample.m_NumSamples	= Length * 2;
	rSample.m_pData			= 0x0;
	rSample.m_RelativeNote	= 0;

	if (rSample.m_NumSamples == 0)
		rSample.m_bValid = false;

	if (rSample.m_LoopEnd > rSample.m_NumSamples)
		rSample.m_LoopEnd = rSample.m_NumSamples;

	if (LoopLength > 2)
		rSample.m_PlayMode = MOD_PLAYMODE_LOOP;
	else
		rSample.m_PlayMode = MOD_PLAYMODE_NORMAL;

	return true;
}

// ----------------------------------------------------------------
// Name:		LoadMODPattern
// Description: None
// ----------------------------------------------------------------
static bool LoadMODPattern(CInputStream &rStream, CModule::CPattern &rPattern, int NumChannels, int PlaybackMode)
{
	rPattern.m_Length = 64;

	int NumNotes = rPattern.m_Length * NumChannels;

	CModule::CNote Note;
	TArray<CModule::CNote> Notes;

	for (int i = 0; i < NumNotes; i++)
	{
		uint8 Bytes[4];
		rStream.Read(Bytes, 4);

		int16 Period = ((Bytes[0] & 0xF) << 8) + Bytes[1];

		Note.m_iInstrument		= (Bytes[0] & 0xF0) + (Bytes[2] >> 4) - 1;
		Note.m_Effect			= Bytes[2] & 0xF;
		Note.m_EffectParam		= Bytes[3];
		Note.m_VolumeColumn		= 0; // Volume column note used in mod
		Note.m_Index			= i;

		// Convert Amiga periods to notes
		if (PlaybackMode == MODE_PROTRACKER)
		{
			// ProTracker
			if (Period > 0)
			{
				int NoteNumber = -1;

				// Reverse-search in the lookup table
				for (int k = 0; k < 60; k++)
					if (Period >= AmigaPeriodTable[0][k] - 1 && Period <= AmigaPeriodTable[0][k] + 1)
					{
						NoteNumber = k;
						break;
					}

					if (NoteNumber == -1)
					{
						// FIXME: no note found
						CLog::Write("DEBUG: no matching note found for period '%d'\n", Note.m_Note);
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
				Note.m_Note = GetNoteFromAmigaPeriod(Period) - 2*12;
			else
				Note.m_Note = -1;
		}


		// Only add non-empty nodes
		if (!Note.IsEmpty())
			Notes.PushBack(Note);
	}

	// Copy notes to pattern
	rPattern.Allocate(Notes.GetSize());

	for (int i = 0; i < Notes.GetSize(); i++)
		rPattern.m_pNotes[i] = Notes[i];

	return true;
}

// ----------------------------------------------------------------
// Name:		LoadMOD
// Description: None
// ----------------------------------------------------------------
bool CModule::LoadMOD(CInputStream &rStream, CModuleInfo *pModuleInfo)
{
	CleanUp();

	if (rStream.IsReady() == false)
		return false;

	int NumSamples;
	int NumChannels;
	int PlaybackMode;

	// Signature
	char Signature[4] = { 0 };

	rStream.Seek(CInputStream::S_SET, 1080);
	rStream.Read(Signature, 4);

	if (!CheckType(Signature, NumSamples, NumChannels, PlaybackMode))
		return false;

	if (NumChannels > MOD_MAX_TRACKS || NumSamples > MOD_MAX_INSTRUMENTS)
		return false;

	// Song name
	char SongName[21] = { 0 };

	rStream.Seek(CInputStream::S_SET, 0);
	rStream.Read(SongName, 20);

	// Read samples
	AllocateInstruments(NumSamples);

	for (int i = 0; i < m_NumInstruments; i++)
	{
		if (!LoadMODSample(rStream, m_pInstruments[i]))
			return false;

		m_pInstruments[i].m_bValid = m_pInstruments[i].GetSampleRef(0).m_bValid;
	}

	m_NumOrders = rStream.ReadBE<uint8>();
	/*m_RestartPosition =*/ rStream.ReadBE<uint8>();
	m_RestartPosition = 0;

	if (m_NumOrders > MOD_MAX_ORDERS)
		return false;

	// Read pattern orders
	uint8 Orders[128];
	rStream.Read(Orders, 128);

	for (int i = 0; i < m_NumOrders; i++)
		m_PatternOrders[i] = Orders[i];

	// Count patterns
	int NumPatterns = 0;

	for (int i = 0; i < m_NumOrders; i++)
		if (m_PatternOrders[i] > NumPatterns)
			NumPatterns = m_PatternOrders[i];

	++NumPatterns;

	if (NumPatterns > MOD_MAX_PATTERNS)
		return false;

	AllocatePatterns(NumPatterns);

	// Old mod format doesn't have signature bytes
	if (NumSamples != 15)
		rStream.ReadBE<uint32>();

	// Read pattern data
	for (int i = 0; i < NumPatterns; i++)
	{
		if (!LoadMODPattern(rStream, m_pPatterns[i], NumChannels, PlaybackMode))
			return false;
	}

	// Read sample data
	for (int i = 0; i < m_NumInstruments; i++)
	{
		CSample &rSample = m_pInstruments[i].GetSampleRef(0);

		if (rSample.m_NumSamples == 0)
			continue;

		// Convert fine tune if in FastTracker mode
		if (PlaybackMode == MODE_FASTTRACKER)
		{
			if (rSample.m_FineTune > 7)
				rSample.m_FineTune = (rSample.m_FineTune-16) * 256/16; // Negative
			else
				rSample.m_FineTune = rSample.m_FineTune * 256/16; // Positive
		}

		rSample.AllocateData();

		// Read
		int8 Data;

		for (uint j = 0; j < rSample.m_NumSamples; j++)
		{
			rStream.Read(&Data, 1);
			rSample.m_pData[j] = Data << 8;
		}
	}

	// Set channel panning
	for (int i = 0; i < NumChannels; i++)
		m_InitialPan[i] = ProtrackerPanTable[i&3];

	// Initialize
	Prepare();

	m_NumTracks = NumChannels;
	m_InitialBPM = 125;
	m_InitialSpeed = 6;
	m_InitialGlobalVolume = 64;
	m_PlayerEmulation = PlaybackMode == MODE_PROTRACKER ? MOD_EMULATION_PT : MOD_EMULATION_FT2;
	m_FormatFlags = CFastTracker2Track::FLAG_PERIOD_SCALE_AMIGA | CFastTracker2Track::FLAG_NO_PAN_POSITION_RESET;
	m_bReady = true;

	// Module info
	if (pModuleInfo)
	{
		pModuleInfo->m_pFormat = NumSamples == 15 ? "15 sample MOD" : "31 sample MOD";
		pModuleInfo->m_Name = SongName;
		pModuleInfo->m_TrackerName = "N/A";
		pModuleInfo->m_Comment = "N/A";

		pModuleInfo->m_Name.Trim();
	}

	return true;
}

#endif
