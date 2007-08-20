// ----------------------------------------------------------------
// File: format_mod.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifdef MODULE_MOD

#include <foo/base/string.h>
#include <foo/func/stream.h>
#include <framework/base/log.h>
#include <framework/func/string.h>
#include <framework/audio/audiokit.h>
#include "module.h"
#include "tables.h"
#include "period.h"
#include "protracker.h"
#include "fasttracker2.h"

using namespace NFramework;

// MOD Format
class CMODFormat : public CModuleFormat
{
public:
	bool	CanHandle(const NFoo::CMime &);
	bool	Load(NFoo::CInputStream &, CModule &, CModuleInfo *);

private:
	static NFoo::CMime ms_Mime;
};

NFoo::CMime CMODFormat::ms_Mime("module/mod");
MACRO_ADD_MIME_FILEEXT(mod, "mod", "module/mod");
MACRO_REGISTER_CLASS(CMODFormat, "moduleformat")

// Constants
enum
{
	MODE_PROTRACKER,
	MODE_FASTTRACKER
};

const uint8 ProtrackerPanTable[4] =  { 16, 255-16, 255-16, 16 };

// ----------------------------------------------------------------
// Name:		CanHandle
// Description: None
// ----------------------------------------------------------------
bool CMODFormat::CanHandle(const NFoo::CMime &Mime)
{
	if (Mime == ms_Mime)
		return true;

	return false;
}

// ----------------------------------------------------------------
// Name:		Load
// Description: None
// ----------------------------------------------------------------
bool CMODFormat::Load(NFoo::CInputStream &rStream, CModule &rModule, CModuleInfo *pModuleInfo)
{
	return rModule.LoadMOD(rStream, pModuleInfo);
}

// ----------------------------------------------------------------
// Name:		CheckType
// Description: None
// ----------------------------------------------------------------
static bool CheckType(int8 Signature[4], int &rNumSamples, int &rNumChannels, int &rPlaybackMode)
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

	if(!NFoo::StringCompare(Signature, "M.K.", 4) ||
			!NFoo::StringCompare(Signature, "M!K!", 4) ||
			!NFoo::StringCompare(Signature, "FLT4", 4))
	{
		// 4 channels, 31 instruments
		rNumSamples = 31;
		rNumChannels = 4;
	}
	else if (!NFoo::StringCompare(Signature, "2CHN", 4))
	{
		// 2 channels, 31 instruments
		rNumSamples = 31;
		rNumChannels = 2;
		rPlaybackMode = MODE_FASTTRACKER;
	}
	else if(!NFoo::StringCompare(Signature, "4CHN", 4))
	{
		// 4 channels, 31 instruments
		rNumSamples = 31;
		rNumChannels = 4;
		rPlaybackMode = MODE_FASTTRACKER;
	}
	else if(!NFoo::StringCompare(Signature, "6CHN", 4))
	{
		// 4 channels, 31 instruments
		rNumSamples = 31;
		rNumChannels = 6;
		rPlaybackMode = MODE_FASTTRACKER;
	}
	else if(!NFoo::StringCompare(Signature, "8CHN", 4))
	{
		// 8 channels, 31 instruments
		rNumSamples = 31;
		rNumChannels = 8;
		rPlaybackMode = MODE_FASTTRACKER;
	}
	else if(!NFoo::StringCompare(Signature, "CD81", 4))
	{
		// 8 channels, 31 instruments
		rNumSamples = 31;
		rNumChannels = 8;
	}
	else if(!NFoo::StringCompare(Signature + 2, "CH", 2))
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
// Name:		LoadSample
// Description: None
// ----------------------------------------------------------------
static bool LoadSample(NFoo::CInputStream &rStream, CModule::CInstrument &rInstrument)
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
	rStream.Seek(22, NFoo::CInputStream::ESeekCurrent); // Name
	rStream.ReadBE(Length);
	rStream.ReadBE(FineTune);
	rStream.ReadBE(Volume);
	rStream.ReadBE(LoopStart);
	rStream.ReadBE(LoopLength);

    // Assign
	rSample.m_Valid			= true;
	rSample.m_FineTune		= FineTune & 0xF;
	rSample.m_Volume		= Volume;
	rSample.m_Pan			= 128;
	rSample.m_LoopStart		= LoopStart * 2;
	rSample.m_LoopEnd		= rSample.m_LoopStart + LoopLength * 2;
	rSample.m_DataLength	= Length * 2;
	rSample.m_pData			= 0x0;
	rSample.m_RelativeNote	= 0;

	if (rSample.m_DataLength == 0)
		rSample.m_Valid = false;

	if (rSample.m_LoopEnd > rSample.m_DataLength)
		rSample.m_LoopEnd = rSample.m_DataLength;

	if (LoopLength > 2)
		rSample.m_PlayMode = CMixerVoice::PLAYMODE_LOOP;
	else
		rSample.m_PlayMode = CMixerVoice::PLAYMODE_NORMAL;

	return true;
}

// ----------------------------------------------------------------
// Name:		LoadPattern
// Description: None
// ----------------------------------------------------------------
static bool LoadPattern(NFoo::CInputStream &rStream, CModule::CPattern &rPattern, int NumChannels, int PlaybackMode)
{
	rPattern.m_Length = 64;

	int NumNotes = rPattern.m_Length * NumChannels;

	CModule::CNote Note;
	TVector<CModule::CNote> Notes;

	for (int i = 0; i < NumNotes; i++)
	{
		uint8 Bytes[4];
		rStream.Read(Bytes, 4);

		int16 Period = ((Bytes[0] & 0xF) << 8) + Bytes[1];

		Note.m_iInstrument		= (Bytes[0] & 0xF0) + (Bytes[2] >> 4) - 1;
		Note.m_Effect			= Bytes[2] & 0xF;
		Note.m_EffectParam		= Bytes[3];
		Note.m_VolumeColumn	= 0; // Volume column note used in mod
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
			Notes.InsertLast(Note);
	}

	// Copy notes to pattern
	rPattern.Allocate(Notes.GetLength());

	for (int i = 0; i < Notes.GetLength(); i++)
		rPattern.m_pNotes[i] = Notes[i];

	return true;
}

// ----------------------------------------------------------------
// Name:		LoadMOD
// Description: None
// ----------------------------------------------------------------
bool CModule::LoadMOD(NFoo::CInputStream &rStream, CModuleInfo *pModuleInfo)
{
	CleanUp();

	if (rStream.IsReady() == false)
		return false;

	int NumSamples;
	int NumChannels;
	int PlaybackMode;

	// Signature
	int8 Signature[4] = { 0 };

	rStream.Seek(1080);
	rStream.Read(Signature, 4);

	if (!CheckType(Signature, NumSamples, NumChannels, PlaybackMode))
		return false;

	if (NumChannels > MAX_TRACKS || NumSamples > MAX_INSTRUMENTS)
		return false;

	// Song name
	int8 SongName[21] = { 0 };

	rStream.Seek(0);
	rStream.Read(SongName, 20);

	// Read samples
	AllocateInstruments(NumSamples);

	for (int i = 0; i < m_NumInstruments; i++)
	{
		if (!LoadSample(rStream, m_pInstruments[i]))
			return false;

		m_pInstruments[i].m_Valid = m_pInstruments[i].GetSampleRef(0).m_Valid;
	}

	m_NumOrders = rStream.ReadBE<uint8>();
	/*m_RestartPosition =*/ rStream.ReadBE<uint8>();
	m_RestartPosition = 0;

	if (m_NumOrders > MAX_ORDERS)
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

	if (NumPatterns > MAX_PATTERNS)
		return false;

	AllocatePatterns(NumPatterns);

	// Old mod format doesn't have signature bytes
	if (NumSamples != 15)
		rStream.ReadBE<uint32>();

	// Read pattern data
	for (int i = 0; i < NumPatterns; i++)
	{
		if (!LoadPattern(rStream, m_pPatterns[i], NumChannels, PlaybackMode))
			return false;
	}

	// Read sample data
	for (int i = 0; i < m_NumInstruments; i++)
	{
		CSample &rSample = m_pInstruments[i].GetSampleRef(0);

		if (rSample.m_DataLength == 0)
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

		for (int j = 0; j < rSample.m_DataLength; j++)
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
	m_PlayerEmulation = PlaybackMode == MODE_PROTRACKER ? EMULATION_PT : EMULATION_FT2;
	m_FormatFlags = CFastTracker2Track::FLAG_PERIOD_SCALE_AMIGA;
	m_Ready = true;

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
