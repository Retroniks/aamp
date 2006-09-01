// ----------------------------------------------------------------
// File: format_mod.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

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

//
// MOD Format
//
class CMODFormat : public CModuleFormat
{
public:
	bool	CanHandle(const NFoo::CMime &);
	bool	Load(NFoo::CInputStream &, CModule &, CModuleInfo *);

private:
	static NFoo::CMime ms_Mime;
};

// MIME
NFoo::CMime CMODFormat::ms_Mime("module/mod");
MACRO_ADD_MIME_FILEEXT(mod, "mod", "module/mod");
MACRO_REGISTER_CLASS(CMODFormat, "moduleformat")

// Constants
enum
{
	MODE_PROTRACKER,
	MODE_FASTTRACKER
};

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
	rInstrument.m_Samples.SetLength(1, new CModule::CSample);
	CModule::CSample &rSample = *rInstrument.m_Samples[0];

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
		rSample.m_PlayMode = CMixerVoice::EPlayMode_Loop;
	else
		rSample.m_PlayMode = CMixerVoice::EPlayMode_Normal;

	return true;
}

// ----------------------------------------------------------------
// Name:		LoadMOD
// Description: None
// ----------------------------------------------------------------
bool CModule::LoadMOD(NFoo::CInputStream &rStream, CModuleInfo *pModuleInfo)
{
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

	// Allocate channels
	if (PlaybackMode == MODE_PROTRACKER)
		AllocateChannels<CProTrackerChannel>(NumChannels);
	else
		AllocateChannels<CFastTracker2Channel>(NumChannels);

	// Song name
	int8 SongName[21] = { 0 };

	rStream.Seek(0);
	rStream.Read(SongName, 20);

	// Read samples
	m_Instruments.SetLength(NumSamples);

	for (int i = 0; i < m_Instruments.GetLength(); i++)
	{
		if (!LoadSample(rStream, m_Instruments[i]))
			return false;

		m_Instruments[i].m_Valid = m_Instruments[i].m_Samples[0]->m_Valid;
	}

	int SongLength = Min((int)rStream.ReadBE<uint8>(), 128);
	rStream.Seek(1, NFoo::CInputStream::ESeekCurrent);

	// Read pattern orders
	uint8 Orders[128];
	rStream.Read(Orders, 128);

	m_PatternOrders.SetLength(SongLength);

	for (int i = 0; i < SongLength; i++)
		m_PatternOrders[i] = Orders[i];

	// Compute pattern count
	int PatternCount = 0;

	for (int i = 0; i < SongLength; i++)
		if (m_PatternOrders[i] > PatternCount)
			PatternCount = m_PatternOrders[i];

	m_Patterns.SetLength(PatternCount + 1);

	// Old mod format doesn't have signature bytes
	if (NumSamples != 15)
		rStream.ReadBE<uint32>();

	// Read pattern data
	int NotesPerPattern = m_Channels.GetLength() * 64;

	for (int i = 0; i < m_Patterns.GetLength(); i++)
	{
		m_Patterns[i].m_Length = 64;

		for (int j = 0; j < NotesPerPattern; j++)
		{
			uint8 Bytes[4];
			rStream.Read(Bytes, 4);

			int16 Period = ((Bytes[0] & 0xF) << 8) + Bytes[1];

			CNote Note;
			Note.m_iInstrument	= (Bytes[0] & 0xF0) + (Bytes[2] >> 4) - 1;
			Note.m_Effect		= Bytes[2] & 0xF;
			Note.m_EffectParam	= Bytes[3];
			Note.m_VolumeColumn = 0; // Volume column note used in mod
			Note.m_Index		= j;

			// Convert amiga periods to notes
			if (PlaybackMode == MODE_PROTRACKER)			// ProTracker
			{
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
						// FIXME: no note found (FastTracker MOD)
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
			{												// FastTracker
				if (Period > 0)
					Note.m_Note = GetNoteFromAmigaPeriod(Period) - 2*12;
				else
					Note.m_Note = -1;
			}

			m_Patterns[i].AddNote(Note);
		}
	}

	// Read sample data
	for (int i = 0; i < m_Instruments.GetLength(); i++)
	{
		CSample *pSample = m_Instruments[i].m_Samples[0];

		if (pSample->m_DataLength == 0)
			continue;

		// Convert finetune if in FastTracker mode
		if (PlaybackMode == MODE_FASTTRACKER)
		{
			if (pSample->m_FineTune > 7)
				pSample->m_FineTune = (pSample->m_FineTune-16) * 256/16; // Negative
			else
				pSample->m_FineTune = pSample->m_FineTune * 256/16; // Positive
		}

		// Allocate
		pSample->m_pData = new int16 [pSample->m_DataLength + 1];

		// Read
		int8 Data;

		for (int j = 0; j < m_Instruments[i].m_Samples[0]->m_DataLength; j++)
		{
			rStream.Read(&Data, 1);
			m_Instruments[i].m_Samples[0]->m_pData[j] = Data << 8;
		}
	}

	// Set channel panning
	for (int i = 0; i < m_Channels.GetLength(); i++)
		m_Channels[i]->SetPan(ProtrackerPanTable[i&3]);

	// Initialize
	PrepareForPlaying();

	m_InitialSpeed		= 6;
	m_InitialBPM		= 125;
	m_RestartPosition	= 0;
	m_FormatFlags		= CFastTracker2Channel::FLAG_PERIOD_SCALE_AMIGA;
	m_Ready				= true;
	m_Playing			= false;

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
