// ----------------------------------------------------------------
// File: format_s3m.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifdef MODULE_S3M

#include <framework/base/log.h>
#include <framework/base/stream.h>
#include <framework/base/fixedarray.h>
#include <framework/audio/audiodevice.h>
#include "module.h"
#include "screamtracker3.h"

using namespace NFramework;
using namespace NAudioKit;

// Constants
enum
{
	ID_SCRM					= 0x4D524353,
	ID_SCRS					= 0x53524353,

	FLAG_ST2_VIBRATO		= 1,
	FLAG_ST2_TEMPO			= 2,
	FLAG_AMIGA_SLIDES		= 4,
	FLAG_0VOL_OPTIMIZATION	= 8,
	FLAG_AMIGA_LIMITS		= 16,
	FLAG_SB_FILTER			= 32,
	FLAG_ST300_VOLUMESLIDES	= 64,

	SAMPLETYPE_SAMPLE		= 1,
	SAMPLETYPE_ADLIB_MELODY	= 2,
	SAMPLETYPE_ADLIB_DRUM	= 3,
	SAMPLETYPE_ADLIB_SNARE	= 4,
	SAMPLETYPE_ADLIB_TOM	= 5,
	SAMPLETYPE_ADLIB_CYMBAL	= 6,
	SAMPLETYPE_ADLIB_HIHAT	= 7,

	SAMPLEFLAG_LOOP			= 1,
	SAMPLEFLAG_STEREO		= 2,
	SAMPLEFLAG_16BIT		= 4,
};

struct S3MSample
{
	uint8  	aFilename[12];
	uint8  	MemSegHigh;
	uint16 	MemSegLow;
	uint32 	Length;
	uint32	LoopStart;
	uint32	LoopEnd;
	uint8  	Volume;
	uint8	Pack;
	uint8	Flags;
	uint32 	C4Freq;
	uint8	aSampleName[28];
	uint32	ID;
};

// ----------------------------------------------------------------
// Name:		LoadS3MInstrument
// Description: None
// ----------------------------------------------------------------
static bool LoadS3MInstrument(CInputStream &rStream, CModule::CInstrument &rInstrument)
{
	// Read sample type
	uint8 Type;
	rStream.ReadLE(Type);

	if (Type == SAMPLETYPE_SAMPLE)
	{
		S3MSample Sample;

		// Read sample
		rStream.Read(Sample.aFilename, 12);
		rStream.ReadLE(Sample.MemSegHigh);
		rStream.ReadLE(Sample.MemSegLow);
		rStream.ReadLE(Sample.Length);
		rStream.ReadLE(Sample.LoopStart);
		rStream.ReadLE(Sample.LoopEnd);
		rStream.ReadLE(Sample.Volume);
		rStream.Seek(CInputStream::S_CURRENT, 1);
		rStream.ReadLE(Sample.Pack);
		rStream.ReadLE(Sample.Flags);
		rStream.ReadLE(Sample.C4Freq);
		rStream.Seek(CInputStream::S_CURRENT, 12);
		rStream.Read(Sample.aSampleName, 28);
		rStream.ReadLE(Sample.ID);

		if (Sample.ID != ID_SCRS)
			return false;

		if (Sample.Pack != 0)
		{
			CLog::Write("DEBUG: sample packing not implemented");
			return false;
		}

		rInstrument.m_bValid = true;
		rInstrument.AllocateSamples(1);

		CModule::CSample &rSample = rInstrument.GetSampleRef(0);

		// Assign
		rSample.m_bValid			= true;
		rSample.m_FineTune		= Sample.C4Freq & 0xFFFF;
		rSample.m_Volume		= Sample.Volume;
		rSample.m_Pan			= 128;
		rSample.m_LoopStart		= Sample.LoopStart;
		rSample.m_LoopEnd		= Sample.LoopEnd;
		rSample.m_NumSamples	= Sample.Length;
		rSample.m_RelativeNote	= 0;

		rSample.AllocateData();

		if (rSample.m_NumSamples > 64000)
			CLog::Write("DEBUG: sample length > 64000, non-standard S3M\n");

		// Looping
		if (Sample.Flags & SAMPLEFLAG_LOOP)
			rSample.m_PlayMode = MOD_PLAYMODE_LOOP;
		else
			rSample.m_PlayMode = MOD_PLAYMODE_NORMAL;

		// Read sample data
		rStream.Seek(CInputStream::S_SET, (uint32(Sample.MemSegHigh) << 16 | Sample.MemSegLow) << 4);

		if (Sample.Flags & SAMPLEFLAG_STEREO)
		{
			CLog::Write("DEBUG: stereo samples not implemented\n");
			return false;
		}

		if (Sample.Flags & SAMPLEFLAG_16BIT)
		{
			// 16-bit sample data
			for (uint i = 0; i < rSample.m_NumSamples; i++)
				rSample.m_pData[i] = rStream.ReadLE<uint16>() - 0x8000;
		}
		else
		{
			// 8-bit sample data
			for (uint i = 0; i < rSample.m_NumSamples; i++)
				rSample.m_pData[i] = (rStream.Read<uint8>() - 0x80) << 8;
		}
	}
	else
		rInstrument.m_bValid = false;

	return true;
}

// ----------------------------------------------------------------
// Name:		LoadS3MPattern
// Description: None
// ----------------------------------------------------------------
static bool LoadS3MPattern(CInputStream &rStream, CModule::CPattern &rPattern, int8 aChannelMap[32], int NumChannels, int &rNumUsedChannels)
{
	rPattern.m_Length = 64;

	uint8 Row = 0;
	uint8 Data;

	TArray<CModule::CNote> Notes;

	while (Row < 64)
	{
		rStream.Read(&Data, 1);

		if (Data)
		{
			int Channel = aChannelMap[Data & 31];

			// Channel enabled?
			if (Channel > -1)
			{
				// Find out how many channels actually are used
				if ((Data & (32 | 64 | 128)) && Channel+1 > rNumUsedChannels)
					rNumUsedChannels = Channel+1;

				CModule::CNote Note;
				Note.m_Index = Row * NumChannels + Channel;

				// Has note
				if (Data & 32)
				{
					int Byte = rStream.ReadLE<uint8>();

					if (Byte == 255)
						Note.m_Note = -1;
					else if (Byte == 254)
						Note.m_Note = MOD_NOTE_KEYOFF;
					else
					{
						// 4 bits for note number and 4 bits for octave
						int NoteNumber = Byte & 0xF;
						int Octave = Byte >> 4;

						// Compute note number
						Note.m_Note = NoteNumber + 12 * Octave;

						if (Note.m_Note >= 96)
							Note.m_Note = -1; // Huh?
					}

					Note.m_iInstrument = int(rStream.ReadLE<uint8>()) - 1;
				}

				// Has volume
				if (Data & 64)
				{
					Note.m_VolumeColumn = Clamp(rStream.ReadLE<uint8>(), 0, 64) + 1; // 0 = no volume change, that's why +1 is needed
				}

				// Has command
				if (Data & 128)
				{
					Note.m_Effect = rStream.ReadLE<uint8>();
					Note.m_EffectParam = rStream.ReadLE<uint8>();
				}

				// Only add non-empty nodes
				if (!Note.IsEmpty())
					Notes.PushBack(Note);
			}
			else
			{
				// Huh
				if (Data & 32)
				{
					rStream.ReadLE<uint8>();
					rStream.ReadLE<uint8>();
				}

				if (Data & 64)
					rStream.ReadLE<uint8>();

				if (Data & 128)
				{
					rStream.ReadLE<uint8>();
					rStream.ReadLE<uint8>();
				}
			}
		}
		else
			Row++;
	}

	// Copy notes to pattern
	rPattern.Allocate(Notes.GetSize());

	for (int i = 0; i < Notes.GetSize(); i++)
		rPattern.m_pNotes[i] = Notes[i];

	return true;
}

// ----------------------------------------------------------------
// Name:		LoadS3M
// Description: None
// ----------------------------------------------------------------
bool CModule::LoadS3M(CInputStream &rStream, CModuleInfo *pModuleInfo)
{
	CleanUp();

	if (rStream.IsReady() == false)
		return false;

	char SongName[29] = {0};
	rStream.Read(SongName, 28);

	if (rStream.ReadLE<uint16>() != 0x101A)
		return false;

	rStream.Seek(CInputStream::S_SET, 0x20);

	uint16 NumOrders, NumInstruments, NumPatterns;
	uint16 Flags, CreatedWith, FileFormatInfo;

	rStream.ReadLE(NumOrders);
	rStream.ReadLE(NumInstruments);
	rStream.ReadLE(NumPatterns);
	rStream.ReadLE(Flags);
	rStream.ReadLE(CreatedWith);
	rStream.ReadLE(FileFormatInfo);

	if (rStream.ReadLE<uint32>() != ID_SCRM)
		return false;

	if (NumOrders > MOD_MAX_ORDERS || NumPatterns > MOD_MAX_PATTERNS || NumInstruments > MOD_MAX_INSTRUMENTS)
		return false;

	uint16 Tracker = CreatedWith >> 12;
	uint16 Version = CreatedWith & 0xFFF;

	// Check flags
	m_FormatFlags = Flags;

	if (CreatedWith == 0x1300)
		m_FormatFlags |= FLAG_ST300_VOLUMESLIDES;

	if (Flags & FLAG_ST2_VIBRATO)
		CLog::Write("DEBUG: \"st2vibrato\" not implemented\n");
	if (Flags & FLAG_ST2_TEMPO)
		CLog::Write("DEBUG: \"st2tempo\" not implemented\n");
	if (Flags & FLAG_AMIGA_SLIDES)
		CLog::Write("DEBUG: \"amigaslides\" not implemented\n");
	if (Flags & FLAG_AMIGA_LIMITS)
		CLog::Write("DEBUG: \"amiga limits\" not implemented\n");
	if (Flags & FLAG_SB_FILTER)
		CLog::Write("DEBUG: \"enable filter/sfx with sb\" not implemented\n");

	// Module parameters
	uint8 GlobalVolume, MasterVolume, InitialBPM, InitialSpeed;
	uint8 aChannelSettings[32];
	int8  aChannelMap[32]; // Maps S3M channel index to internal channel index

	rStream.ReadLE(GlobalVolume);
	rStream.ReadLE(InitialSpeed);
	rStream.ReadLE(InitialBPM);
	rStream.ReadLE(MasterVolume);
	rStream.Seek(CInputStream::S_SET, 0x40);
	rStream.Read(aChannelSettings, 32);

	int NumChannels = 0;

	for (int i = 0; i < 32; i++)
	{
		if (aChannelSettings[i] >= 16 && aChannelSettings[i] <= 31)
		{
			CLog::Write("DEBUG: adlib instruments not implemented\n");
			return false;
		}

		if (aChannelSettings[i] < 16)
			aChannelMap[i] = NumChannels++;
		else
			aChannelMap[i] = -1;
	}

	if (NumChannels > MOD_MAX_TRACKS)
		return false;

	// Read pattern orders
	uint8 *pOrders = new uint8 [NumOrders];
	rStream.Read(pOrders, NumOrders);

	int NumRealOrders = 0;

	for (int i = 0; i < NumOrders; i++)
	{
		if (pOrders[i] < 254 && pOrders[i] < NumPatterns)
			NumRealOrders++;
	}

	m_NumOrders = NumRealOrders;

	for (int i = 0, j = 0; i < NumOrders; i++)
	{
		if (pOrders[i] < 254 && pOrders[i] < NumPatterns)
			m_PatternOrders[j++] = pOrders[i];
	}

	FW_SAFEARRAYDELETE(pOrders);

	// Read parapointers
	TFixedArray<uint16> InstrumentPointers;
	TFixedArray<uint16> PatternPointers;

	InstrumentPointers.SetSize(NumInstruments);
	PatternPointers.SetSize(NumPatterns);

	for (int i = 0; i < NumInstruments; i++)
		rStream.ReadLE(InstrumentPointers[i]);

	for (int i = 0; i < NumPatterns; i++)
		rStream.ReadLE(PatternPointers[i]);

	// Default pan settings
	uint8 aChannelPanSettings[32];
	rStream.Read(aChannelPanSettings, 32);

	// Read instruments
	AllocateInstruments(NumInstruments);

	for (int i = 0; i < NumInstruments; i++)
	{
		rStream.Seek(CInputStream::S_SET, InstrumentPointers[i] * 16);

		if (!LoadS3MInstrument(rStream, m_pInstruments[i]))
			return false;
	}

	// Read patterns
	AllocatePatterns(NumPatterns);

	int NumUsedChannels = 0;

	for (int i = 0; i < NumPatterns; i++)
	{
		rStream.Seek(CInputStream::S_SET, PatternPointers[i] * 16 + 2);
		
		if (!LoadS3MPattern(rStream, m_pPatterns[i], aChannelMap, NumChannels, NumUsedChannels))
			return false;
	}

//	CLog::Write("DEBUG: %i unused channels\n", NumChannels - NumUsedChannels);

	// Pan positions
	for (int i = 0; i < NumChannels; i++)
	{
		if (aChannelPanSettings[i] & 0x20)
		{
			m_InitialPan[i] = (aChannelPanSettings[i] & 0xF) * 0xFF / 0xF;
		}
		else
		{
			if (MasterVolume & 0x80) // Is Stereo?
			{
				if (aChannelSettings[i] < 8)
					m_InitialPan[i] = 0x3 * 0xFF / 0xF;
				else
					m_InitialPan[i] = 0xC * 0xFF / 0xF;
			}
			else
				m_InitialPan[i] = 0x7 * 0xFF / 0xF;
		}
	}

	// Initialize
	Prepare();

	m_NumTracks = NumChannels;
	m_InitialBPM = InitialBPM;
	m_InitialSpeed = InitialSpeed;
	m_InitialGlobalVolume = GlobalVolume;
	m_PlayerEmulation = MOD_EMULATION_ST3;
	m_RestartPosition = 0;
	m_bReady = true;

	// Module info
	if (pModuleInfo)
	{
		pModuleInfo->m_pFormat = "Scream Tracker 3";
		pModuleInfo->m_Name = SongName;
		pModuleInfo->m_TrackerName = "N/A";
		pModuleInfo->m_Comment = "N/A";

		pModuleInfo->m_Name.Trim();
	}

	return true;
}

#endif
