// ----------------------------------------------------------------
// File: mod_load_s3m.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/container/array.h>
#include <framework/base/stream/stream.h>
#include "mod.h"

// S3M constants
enum
{
	S3M_ID_SCRM							= 0x4D524353,
	S3M_ID_SCRS							= 0x53524353,

	S3M_FLAG_ST2_VIBRATO				= F_BIT(0),
	S3M_FLAG_ST2_TEMPO					= F_BIT(1),
	S3M_FLAG_AMIGA_SLIDES				= F_BIT(2),
	S3M_FLAG_0VOL_OPTIMIZATION			= F_BIT(3),
	S3M_FLAG_AMIGA_LIMITS				= F_BIT(4),
	S3M_FLAG_SB_FILTER					= F_BIT(5),
	S3M_FLAG_ST300_VOLUMESLIDES			= F_BIT(6),

	S3M_PACKED_PATTERN_CHANNEL_MASK		= 31,
	S3M_PACKED_PATTERN_NOTE				= 32,
	S3M_PACKED_PATTERN_VOLUME			= 64,
	S3M_PACKED_PATTERN_COMMAND			= 128,

	S3M_SAMPLE_TYPE_SAMPLE				= 1,
	S3M_SAMPLE_TYPE_ADLIB_MELODY		= 2,
	S3M_SAMPLE_TYPE_ADLIB_DRUM			= 3,
	S3M_SAMPLE_TYPE_ADLIB_SNARE			= 4,
	S3M_SAMPLE_TYPE_ADLIB_TOM			= 5,
	S3M_SAMPLE_TYPE_ADLIB_CYMBAL		= 6,
	S3M_SAMPLE_TYPE_ADLIB_HIHAT			= 7,

	S3M_SAMPLE_FLAG_LOOP				= 1,
	S3M_SAMPLE_FLAG_STEREO				= 2,
	S3M_SAMPLE_FLAG_16BIT				= 4,
};

// ----------------------------------------------------------------
// Struct:		S3M_Header
// Description: N/A
// ----------------------------------------------------------------
struct S3M_Header
{
	uint16 m_nOrders;
	uint16 m_nInstruments;
	uint16 m_nPatterns;
	uint16 m_Flags;
	uint16 m_CreatedWith;
	uint16 m_FileFormatInfo;
	uint8 m_GlobalVolume;
	uint8 m_MasterVolume;
	uint8 m_InitialTempo;
	uint8 m_InitialSpeed;
	uint8 m_aChannelSettings[32];
	sint8 m_aChannelMap[32]; // Maps S3M channel index to internal channel index
};

// ----------------------------------------------------------------
// Struct:		S3M_Sample
// Description: N/A
// ----------------------------------------------------------------
struct S3M_Sample
{
	uint8 m_aFilename[12];
	uint8 m_MemSegHigh;
	uint16 m_MemSegLow;
	uint32 m_Length;
	uint32 m_LoopStart;
	uint32 m_LoopEnd;
	uint8 m_Volume;
	uint8 m_Pack;
	uint8 m_Flags;
	uint32 m_C4Freq;
	uint8 m_aSampleName[28];
	uint32 m_Id;
};

// ----------------------------------------------------------------
// Function:	S3M_LoadInstrument
// Description: N/A
// ----------------------------------------------------------------
static bool S3M_LoadInstrument(FInputStream& rStream, FModuleInstrument& rInstrument)
{
	// Read sample type
	uint8 Type;
	rStream.ReadLE(Type);

	if (Type == S3M_SAMPLE_TYPE_SAMPLE)
	{
		// Read sample
		S3M_Sample Sample;
		rStream.Read(Sample.m_aFilename, 12);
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
		rStream.Read(Sample.m_aSampleName, 28);
		rStream.ReadLE(Sample.m_Id);

		// Check id
		if (Sample.m_Id != S3M_ID_SCRS)
			return false;

		// Check packing. I would like to implement this if I can find a module that uses it...
		if (Sample.m_Pack != 0)
		{
			FLog::Warning("S3M: Sample packing not implemented");
			return false;
		}

		// Allocate sample
		rInstrument.m_bValid = true;
		rInstrument.AllocateSamples(1);
		FModuleSample& rSample = rInstrument.GetSample(0);

		// Initialize sample
		rSample.m_bValid		= true;
		rSample.m_FineTune		= Sample.m_C4Freq & 0xFFFF;
		rSample.m_Volume		= Sample.m_Volume;
		rSample.m_Panning		= 128;
		rSample.m_LoopStart		= Sample.m_LoopStart;
		rSample.m_LoopEnd		= Sample.m_LoopEnd;
		rSample.m_nSamples		= Sample.m_Length;
		rSample.m_RelativeNote	= 0;

		if (rSample.m_nSamples > 64000)
			FLog::Warning("S3M: Sample length > 64000, non-standard S3M");

		if (Sample.m_Flags & S3M_SAMPLE_FLAG_LOOP)
			rSample.m_PlayMode = FWaveform::PLAYMODE_LOOP_FORWARD;
		else
			rSample.m_PlayMode = FWaveform::PLAYMODE_ONE_SHOT;

		// Read sample data
		rStream.Seek(F_SEEK_BEGIN, (fint(Sample.m_MemSegHigh) << 16 | fint(Sample.m_MemSegLow)) << 4);

		if (Sample.m_Flags & S3M_SAMPLE_FLAG_STEREO)
		{
			FLog::Warning("S3M: Stereo samples not implemented");
			return false;
		}

		if (Sample.m_Flags & S3M_SAMPLE_FLAG_16BIT)
		{
			// 16-bit sample data
			FArrayPOD<int16> SampleData;
			SampleData.SetNum(rSample.m_nSamples);

			rStream.Read(SampleData.GetPtr(), rSample.m_nSamples * 2);

			for (auto& rData : SampleData)
			{
				FByteSwapLEtoCPU(rData);
				rData = (uint16)rData - 0x8000;
			}

			// Allocate waveform
			rSample.m_Waveform.Allocate(SampleData.GetPtr(), rSample.m_nSamples);
		}
		else
		{
			// 8-bit unsigned sample data
			FArrayPOD<int8> SampleData;
			SampleData.SetNum(rSample.m_nSamples);

			rStream.Read(SampleData.GetPtr(), rSample.m_nSamples);

			for (auto& rData : SampleData)
				rData = (uint8)rData - 0x80;

			// Allocate waveform
			rSample.m_Waveform.Allocate(SampleData.GetPtr(), rSample.m_nSamples);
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
static bool S3M_LoadPattern(FInputStream& rStream, FModulePattern& rPattern, int8 ChannelMap[32], int nChannels)
{
	uint8 Row = 0;
	uint8 Data;

	FArray<FModuleNote> Notes;

	while (Row < 64)
	{
		rStream.Read(&Data, 1);

		if (Data)
		{
			const int Channel = ChannelMap[Data & S3M_PACKED_PATTERN_CHANNEL_MASK];

			// Channel enabled?
			if (Channel >= 0)
			{
				FModuleNote Note;
				Note.m_Index = Row * nChannels + Channel;

				// Has note
				if (Data & S3M_PACKED_PATTERN_NOTE)
				{
					int Byte = rStream.ReadLE<uint8>();

					if (Byte == 255)
						Note.m_NoteNumber = -1;
					else if (Byte == 254)
						Note.m_NoteNumber = F_MOD_NOTE_KEY_OFF;
					else
					{
						// 4 bits for note number and 4 bits for octave
						int NoteNumber = Byte & 0xF;
						int Octave = Byte >> 4;

						// Compute note number
						Note.m_NoteNumber = NoteNumber + 12 * Octave;

						if (Note.m_NoteNumber >= 96)
							Note.m_NoteNumber = -1; // Huh?
					}

					Note.m_iInstrument = int(rStream.ReadLE<uint8>()) - 1;
				}

				// Has volume
				if (Data & S3M_PACKED_PATTERN_VOLUME)
				{
					Note.m_VolumeColumn = FClamp(rStream.ReadLE<uint8>(), 0, 64) + 1; // 0 = no volume change, that's why +1 is needed
				}

				// Has command
				if (Data & S3M_PACKED_PATTERN_COMMAND)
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
				if (Data & S3M_PACKED_PATTERN_NOTE)
					rStream.Read<uint16>();
				if (Data & S3M_PACKED_PATTERN_VOLUME)
					rStream.Read<uint8>();
				if (Data & S3M_PACKED_PATTERN_COMMAND)
					rStream.Read<uint16>();
			}
		}
		else
			Row++;
	}

	rPattern.Construct(Notes, 64);

	return true;
}

// ----------------------------------------------------------------
// Function:	LoadS3M
// Description: N/A
// ----------------------------------------------------------------
bool FModuleSong::LoadS3M(FInputStream& rStream, FModuleInfo* pModuleInfo)
{
	if (rStream.IsReady() == false)
		return false;

	char aSongName[29] = {0};
	rStream.Read(aSongName, 28);

	// Check 0x1A and module type 0x10
	if (rStream.ReadLE<uint16>() != 0x101A)
		return false;

	rStream.Seek(F_SEEK_BEGIN, 0x20);

	uint16 nOrders;
	uint16 nInstruments;
	uint16 nPatterns;
	uint16 Flags;
	uint16 CreatedWith;
	uint16 FileFormatInfo;

	rStream.ReadLE(nOrders);
	rStream.ReadLE(nInstruments);
	rStream.ReadLE(nPatterns);
	rStream.ReadLE(Flags);
	rStream.ReadLE(CreatedWith);
	rStream.ReadLE(FileFormatInfo);

	if (rStream.ReadLE<uint32>() != S3M_ID_SCRM)
		return false;

	if (nOrders > F_MOD_MAX_ORDERS)
		return false;

//	uint16 Tracker = CreatedWith >> 12;
//	uint16 Version = CreatedWith & 0xFFF;

	// Check flags
	m_FormatFlags = Flags;

	if (CreatedWith == 0x1300)
		m_FormatFlags |= S3M_FLAG_ST300_VOLUMESLIDES;

	if (Flags & S3M_FLAG_ST2_VIBRATO)
		FLog::Warning("S3M: \"st2vibrato\" not implemented");
	if (Flags & S3M_FLAG_ST2_TEMPO)
		FLog::Warning("S3M: \"st2tempo\" not implemented");
	if (Flags & S3M_FLAG_AMIGA_SLIDES)
		FLog::Warning("S3M: \"amigaslides\" not implemented");
	if (Flags & S3M_FLAG_AMIGA_LIMITS)
		FLog::Warning("S3M: \"amiga limits\" not implemented");
	if (Flags & S3M_FLAG_SB_FILTER)
		FLog::Warning("S3M: \"enable filter/sfx with sb\" not implemented");

	// Module parameters
	uint8 GlobalVolume;
	uint8 MasterVolume;
	uint8 InitialTempo;
	uint8 InitialSpeed;
	uint8 aChannelSettings[32];
	int8 aChannelMap[32]; // Maps S3M channel index to internal channel index

	rStream.ReadLE(GlobalVolume);
	rStream.ReadLE(InitialSpeed);
	rStream.ReadLE(InitialTempo);
	rStream.ReadLE(MasterVolume);
	rStream.Seek(F_SEEK_BEGIN, 0x40);
	rStream.Read(aChannelSettings, 32);

	int nChannels = 0;

	for (int i = 0; i < 32; i++)
	{
		if (aChannelSettings[i] >= 16 && aChannelSettings[i] <= 31)
		{
			FLog::Warning("S3M: Adlib instruments not implemented");
			return false;
		}

		if (aChannelSettings[i] < 16)
			aChannelMap[i] = nChannels++;
		else
			aChannelMap[i] = -1;
	}

	if (nChannels > F_MOD_MAX_CHANNELS)
		return false;

	// Read pattern orders
	{
		uint8 aOrders[F_MOD_MAX_ORDERS];
		rStream.Read(aOrders, nOrders);

		m_nOrders = 0;

		for (int i = 0; i < nOrders; i++)
		{
			if (aOrders[i] < 254 && aOrders[i] < nPatterns)
				m_nOrders++;
		}

		for (int i = 0, j = 0; i < nOrders; i++)
		{
			if (aOrders[i] < 254 && aOrders[i] < nPatterns)
				m_aOrders[j++] = aOrders[i];
		}
	}

	// Read parapointers
	FFixedArray<uint16> InstrumentPointers(nInstruments);
	FFixedArray<uint16> PatternPointers(nPatterns);

	for (int i = 0; i < nInstruments; i++)
		rStream.ReadLE(InstrumentPointers[i]);

	for (int i = 0; i < nPatterns; i++)
		rStream.ReadLE(PatternPointers[i]);

	// Read default pan positions
	{
		uint8 aPanPositions[32];
		rStream.Read(aPanPositions);

		for (int i = 0; i < nChannels; i++)
		{
			if (aPanPositions[i] & 0x20)
				m_aInitialPanning[i] = (aPanPositions[i] & 0xF) * 0xFF / 0xF;
			else
			{
				if (MasterVolume & 0x80) // Is Stereo?
				{
					if (aChannelSettings[i] < 8)
						m_aInitialPanning[i] = 0x3 * 0xFF / 0xF;
					else
						m_aInitialPanning[i] = 0xC * 0xFF / 0xF;
				}
				else
					m_aInitialPanning[i] = 0x7 * 0xFF / 0xF;
			}
		}
	}

	// Load instruments
	{
		AllocateInstruments(nInstruments);

		for (int i = 0; i < nInstruments; i++)
		{
			rStream.Seek(F_SEEK_BEGIN, InstrumentPointers[i] * 16);

			if (!S3M_LoadInstrument(rStream, m_Instruments[i]))
				return false;
		}
	}

	// Load patterns
	{
		AllocatePatterns(nPatterns);

		for (int i = 0; i < nPatterns; i++)
		{
			rStream.Seek(F_SEEK_BEGIN, PatternPointers[i] * 16 + 2);

			if (!S3M_LoadPattern(rStream, m_Patterns[i], aChannelMap, nChannels))
				return false;
		}
	}

	// Initialize
	m_bLoaded = true;
	m_Tracker = FModuleSong::TRACKER_ST3;
	m_nChannels = nChannels;
	m_InitialTempo = InitialTempo > 0x20 ? InitialTempo : 0x7D;
	m_InitialSpeed = FMax(InitialSpeed, 1);
	m_InitialGlobalVolume = GlobalVolume;
	m_iRestartPosition = 0;

	// Prepare song after everything is initialized
	Prepare();

	// Module info
	if (pModuleInfo)
	{
		pModuleInfo->m_Format = "Scream Tracker 3";
		pModuleInfo->m_Name = aSongName;
		pModuleInfo->m_TrackerName = "N/A";
		pModuleInfo->m_Comment = "N/A";

		pModuleInfo->m_Name.Trim();
	}

	return true;
}
