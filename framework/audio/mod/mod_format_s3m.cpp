// ----------------------------------------------------------------
// File: mod_format_s3m.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifdef MODULE_S3M

#include <framework/base/adt/array.h>
#include <framework/base/io/stream.h>
#include <framework/audio/audiodrv.h>
#include "mod_screamtracker3.h"
#include "mod.h"

enum
{
	S3M_ID_SCRM					= 0x4D524353,
	S3M_ID_SCRS					= 0x53524353,

	S3M_FLAG_ST2_VIBRATO		= 1,
	S3M_FLAG_ST2_TEMPO			= 2,
	S3M_FLAG_AMIGA_SLIDES		= 4,
	S3M_FLAG_0VOL_OPTIMIZATION	= 8,
	S3M_FLAG_AMIGA_LIMITS		= 16,
	S3M_FLAG_SB_FILTER			= 32,
	S3M_FLAG_ST300_VOLUMESLIDES	= 64,

	S3M_SAMPLETYPE_SAMPLE		= 1,
	S3M_SAMPLETYPE_ADLIB_MELODY	= 2,
	S3M_SAMPLETYPE_ADLIB_DRUM	= 3,
	S3M_SAMPLETYPE_ADLIB_SNARE	= 4,
	S3M_SAMPLETYPE_ADLIB_TOM	= 5,
	S3M_SAMPLETYPE_ADLIB_CYMBAL	= 6,
	S3M_SAMPLETYPE_ADLIB_HIHAT	= 7,

	S3M_SAMPLEFLAG_LOOP			= 1,
	S3M_SAMPLEFLAG_STEREO		= 2,
	S3M_SAMPLEFLAG_16BIT		= 4,
};

struct S3M_Sample
{
	uint8  	m_Filename[12];
	uint8  	m_MemSegHigh;
	uint16 	m_MemSegLow;
	uint32 	m_Length;
	uint32	m_LoopStart;
	uint32	m_LoopEnd;
	uint8  	m_Volume;
	uint8	m_Pack;
	uint8	m_Flags;
	uint32 	m_C4Freq;
	uint8	m_SampleName[28];
	uint32	m_ID;
};

// ----------------------------------------------------------------
// Function:	S3M_LoadInstrument
// Description: N/A
// ----------------------------------------------------------------
static bool S3M_LoadInstrument(FInputStream& rStream, FMODSong::LInstrument& rInstrument)
{
	// Read sample type
	uint8 Type;
	rStream.ReadLE(Type);

	if (Type == S3M_SAMPLETYPE_SAMPLE)
	{
		S3M_Sample Sample;

		// Read sample
		rStream.Read(Sample.m_Filename, 12);
		rStream.ReadLE(Sample.m_MemSegHigh);
		rStream.ReadLE(Sample.m_MemSegLow);
		rStream.ReadLE(Sample.m_Length);
		rStream.ReadLE(Sample.m_LoopStart);
		rStream.ReadLE(Sample.m_LoopEnd);
		rStream.ReadLE(Sample.m_Volume);
		rStream.Seek(F_SEEK_CURRENT, 1);
		rStream.ReadLE(Sample.m_Pack);
		rStream.ReadLE(Sample.m_Flags);
		rStream.ReadLE(Sample.m_C4Freq);
		rStream.Seek(F_SEEK_CURRENT, 12);
		rStream.Read(Sample.m_SampleName, 28);
		rStream.ReadLE(Sample.m_ID);

		if (Sample.m_ID != S3M_ID_SCRS)
			return false;

		if (Sample.m_Pack != 0)
		{
			FTraceMessageDebugOnly("S3M: Sample packing not implemented");
			return false;
		}

		rInstrument.m_bValid = true;
		rInstrument.AllocateSamples(1);

		FMODSong::LSample& rSample = rInstrument.GetSampleRef(0);

		// Assign
		rSample.m_bValid		= true;
		rSample.m_FineTune		= Sample.m_C4Freq & 0xFFFF;
		rSample.m_Volume		= Sample.m_Volume;
		rSample.m_Pan			= 128;
		rSample.m_LoopStart		= Sample.m_LoopStart;
		rSample.m_LoopEnd		= Sample.m_LoopEnd;
		rSample.m_nSamples		= Sample.m_Length;
		rSample.m_RelativeNote	= 0;

		rSample.AllocateData();

		if (rSample.m_nSamples > 64000)
			FTraceMessageDebugOnly("S3M: Sample length > 64000, non-standard S3M\n");

		// Looping
		if (Sample.m_Flags & S3M_SAMPLEFLAG_LOOP)
			rSample.m_PlayMode = MOD_PLAYMODE_LOOP;
		else
			rSample.m_PlayMode = MOD_PLAYMODE_NORMAL;

		// Read sample data
		rStream.Seek(F_SEEK_BEGIN, (fint(Sample.m_MemSegHigh) << 16 | fint(Sample.m_MemSegLow)) << 4);

		if (Sample.m_Flags & S3M_SAMPLEFLAG_STEREO)
		{
			FTraceMessageDebugOnly("S3M: Stereo samples not implemented\n");
			return false;
		}

		if (Sample.m_Flags & S3M_SAMPLEFLAG_16BIT)
		{
			// 16-bit sample data
			rStream.Read(rSample.m_pData, 2 * rSample.m_nSamples);

			for (uint i = 0; i < rSample.m_nSamples; i++)
			{
				FByteSwapLEtoCPU(rSample.m_pData[i]);
				rSample.m_pData[i] -= 0x8000;
			}
		}
		else
		{
			// 8-bit unsigned sample data
			rStream.Read(rSample.m_pData, rSample.m_nSamples);

			// Convert to signed int16
			for (uint i = rSample.m_nSamples; i--;)
				rSample.m_pData[i] = (((uint8*)rSample.m_pData)[i] - 0x80) << 8;
		}
	}
	else
		rInstrument.m_bValid = false;

	return true;
}

// ----------------------------------------------------------------
// Function:	S3M_LoadPattern
// Description: N/A
// ----------------------------------------------------------------
static bool S3M_LoadPattern(FInputStream& rStream, FMODSong::LPattern& rPattern, int8 ChannelMap[32], int NumChannels, int& rNumUsedChannels)
{
	rPattern.m_Length = 64;

	uint8 Row = 0;
	uint8 Data;

	FArray<FMODSong::LNote> Notes;

	while (Row < 64)
	{
		rStream.Read(&Data, 1);

		if (Data)
		{
			int Channel = ChannelMap[Data & 31];

			// Channel enabled?
			if (Channel > -1)
			{
				// Find out how many channels actually are used
				if ((Data & (32 | 64 | 128)) && Channel+1 > rNumUsedChannels)
					rNumUsedChannels = Channel+1;

				FMODSong::LNote Note;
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
					Note.m_VolumeColumn = FClamp(rStream.ReadLE<uint8>(), 0, 64) + 1; // 0 = no volume change, that's why +1 is needed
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
	rPattern.Allocate(Notes.GetLength());

	for (int i = 0; i < Notes.GetLength(); i++)
		rPattern.m_pNotes[i] = Notes[i];

	return true;
}

// ----------------------------------------------------------------
// Function:	LoadS3M
// Description: N/A
// ----------------------------------------------------------------
bool FMODSong::LoadS3M(FInputStream& rStream, FMODInfo* pModuleInfo)
{
	CleanUp();

	if (rStream.IsReady() == false)
		return false;

	char SongName[29] = {0};
	rStream.Read(SongName, 28);

	if (rStream.ReadLE<uint16>() != 0x101A)
		return false;

	rStream.Seek(F_SEEK_BEGIN, 0x20);

	uint16 NumOrders, NumInstruments, NumPatterns;
	uint16 Flags, CreatedWith, FileFormatInfo;

	rStream.ReadLE(NumOrders);
	rStream.ReadLE(NumInstruments);
	rStream.ReadLE(NumPatterns);
	rStream.ReadLE(Flags);
	rStream.ReadLE(CreatedWith);
	rStream.ReadLE(FileFormatInfo);

	if (rStream.ReadLE<uint32>() != S3M_ID_SCRM)
		return false;

	if (NumOrders > MOD_MAX_ORDERS || NumPatterns > MOD_MAX_PATTERNS || NumInstruments > MOD_MAX_INSTRUMENTS)
		return false;

//	uint16 Tracker = CreatedWith >> 12;
//	uint16 Version = CreatedWith & 0xFFF;

	// Check flags
	m_FormatFlags = Flags;

	if (CreatedWith == 0x1300)
		m_FormatFlags |= S3M_FLAG_ST300_VOLUMESLIDES;

	if (Flags & S3M_FLAG_ST2_VIBRATO)
		FTraceMessageDebugOnly("S3M: \"st2vibrato\" not implemented\n");
	if (Flags & S3M_FLAG_ST2_TEMPO)
		FTraceMessageDebugOnly("S3M: \"st2tempo\" not implemented\n");
	if (Flags & S3M_FLAG_AMIGA_SLIDES)
		FTraceMessageDebugOnly("S3M: \"amigaslides\" not implemented\n");
	if (Flags & S3M_FLAG_AMIGA_LIMITS)
		FTraceMessageDebugOnly("S3M: \"amiga limits\" not implemented\n");
	if (Flags & S3M_FLAG_SB_FILTER)
		FTraceMessageDebugOnly("S3M: \"enable filter/sfx with sb\" not implemented\n");

	// Module parameters
	uint8 GlobalVolume, MasterVolume, InitialBPM, InitialSpeed;
	uint8 ChannelSettings[32];
	int8  ChannelMap[32]; // Maps S3M channel index to internal channel index

	rStream.ReadLE(GlobalVolume);
	rStream.ReadLE(InitialSpeed);
	rStream.ReadLE(InitialBPM);
	rStream.ReadLE(MasterVolume);
	rStream.Seek(F_SEEK_BEGIN, 0x40);
	rStream.Read(ChannelSettings, 32);

	int NumChannels = 0;

	for (int i = 0; i < 32; i++)
	{
		if (ChannelSettings[i] >= 16 && ChannelSettings[i] <= 31)
		{
			FTraceMessageDebugOnly("S3M: Adlib instruments not implemented\n");
			return false;
		}

		if (ChannelSettings[i] < 16)
			ChannelMap[i] = NumChannels++;
		else
			ChannelMap[i] = -1;
	}

	if (NumChannels > MOD_MAX_TRACKS)
		return false;

	// Read pattern orders
	uint8* pOrders = FNew uint8 [NumOrders];
	rStream.Read(pOrders, NumOrders);

	int NumRealOrders = 0;

	for (int i = 0; i < NumOrders; i++)
	{
		if (pOrders[i] < 254 && pOrders[i] < NumPatterns)
			NumRealOrders++;
	}

	m_nOrders = NumRealOrders;

	for (int i = 0, j = 0; i < NumOrders; i++)
	{
		if (pOrders[i] < 254 && pOrders[i] < NumPatterns)
			m_PatternOrders[j++] = pOrders[i];
	}

	F_SAFEARRAYDELETE(pOrders);

	// Read parapointers
	FFixedArray<uint16> InstrumentPointers(NumInstruments);
	FFixedArray<uint16> PatternPointers(NumPatterns);

	for (int i = 0; i < NumInstruments; i++)
		rStream.ReadLE(InstrumentPointers[i]);

	for (int i = 0; i < NumPatterns; i++)
		rStream.ReadLE(PatternPointers[i]);

	// Default pan settings
	uint8 ChannelPanSettings[32];
	rStream.Read(ChannelPanSettings, 32);

	// Read instruments
	AllocateInstruments(NumInstruments);

	for (int i = 0; i < NumInstruments; i++)
	{
		rStream.Seek(F_SEEK_BEGIN, InstrumentPointers[i] * 16);

		if (!S3M_LoadInstrument(rStream, m_pInstruments[i]))
			return false;
	}

	// Read patterns
	AllocatePatterns(NumPatterns);

	int NumUsedChannels = 0;

	for (int i = 0; i < NumPatterns; i++)
	{
		rStream.Seek(F_SEEK_BEGIN, PatternPointers[i] * 16 + 2);

		if (!S3M_LoadPattern(rStream, m_pPatterns[i], ChannelMap, NumChannels, NumUsedChannels))
			return false;
	}

//	FSystem::Trace("S3M: %i unused channels\n", NumChannels - NumUsedChannels);

	// Pan positions
	for (int i = 0; i < NumChannels; i++)
	{
		if (ChannelPanSettings[i] & 0x20)
		{
			m_InitialPan[i] = (ChannelPanSettings[i] & 0xF) * 0xFF / 0xF;
		}
		else
		{
			if (MasterVolume & 0x80) // Is Stereo?
			{
				if (ChannelSettings[i] < 8)
					m_InitialPan[i] = 0x3 * 0xFF / 0xF;
				else
					m_InitialPan[i] = 0xC * 0xFF / 0xF;
			}
			else
				m_InitialPan[i] = 0x7 * 0xFF / 0xF;
		}
	}

	// Initialize
	m_nTracks = NumChannels;
	m_InitialBPM = InitialBPM;
	m_InitialSpeed = InitialSpeed;
	m_InitialGlobalVolume = GlobalVolume;
	m_Emulation = MOD_EMULATION_ST3;
	m_iRestartPosition = 0;
	m_bReady = true;

	Prepare();

	// Module info
	if (pModuleInfo)
	{
		pModuleInfo->m_Format = "Scream Tracker 3";
		pModuleInfo->m_Name = SongName;
		pModuleInfo->m_TrackerName = "N/A";
		pModuleInfo->m_Comment = "N/A";

		pModuleInfo->m_Name.Trim();
	}

	return true;
}

#endif
