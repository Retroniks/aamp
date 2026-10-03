// ----------------------------------------------------------------
// File: mod_load_s3m.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/container/array.h>
#include <framework/base/io/stream.h>
#include <framework/audio/mod/replayer/mod.h>
#include <framework/audio/mod/replayer/mod_util.h>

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
	S3M_PACKED_PATTERN_NOTE				= F_BIT(5),
	S3M_PACKED_PATTERN_VOLUME			= F_BIT(6),
	S3M_PACKED_PATTERN_COMMAND			= F_BIT(7),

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

	S3M_MASTERVOLUME_STEREO				= F_BIT(7),
};

// ----------------------------------------------------------------
// Struct:		S3M_Header
// Description:	N/A
// ----------------------------------------------------------------
struct S3M_Header
{
	char m_aSongName[28];
	uint8 m_1A;
	uint8 m_Type;
	uint8 m_aUnused[2];
	uint16 m_nOrders;
	uint16 m_nInstruments;
	uint16 m_nPatterns;
	uint16 m_Flags;
	uint16 m_CreatedWith;
	uint16 m_FileFormatInfo;
	uint32 m_Identifier;
	uint8 m_GlobalVolume;
	uint8 m_InitialSpeed;
	uint8 m_InitialTempo;
	uint8 m_MasterVolume;
	uint8 m_UltraClickRemoval;
	uint8 m_DefaultPanSetting;
};

// ----------------------------------------------------------------
// Struct:		S3M_Sample
// Description:	N/A
// ----------------------------------------------------------------
struct S3M_Sample
{
	char m_aFilename[12];
	uint8 m_MemSegHigh;
	uint16 m_MemSegLow;
	uint32 m_Length;
	uint32 m_LoopStart;
	uint32 m_LoopEnd;
	uint8 m_Volume;
	uint8 m_Unused;
	uint8 m_Pack;
	uint8 m_Flags;
	uint32 m_C4Freq;
	uint8 m_aUnused[12];
	char m_aName[28];
	uint32 m_Identifier;
};

// ----------------------------------------------------------------
// Function:	S3M_LoadInstrument
// Description:	N/A
// ----------------------------------------------------------------
static bool S3M_LoadInstrument(FReader& rStream, FModuleInstrument& rInstrument, FArray<FUniquePtr<FModuleSample>>& rSamples, FModuleInfo* pInfo)
{
	// Read sample type
	uint8 Type;
	F_MOD_HANDLE_IO(rStream.ReadLE(Type));

	if (Type == S3M_SAMPLE_TYPE_SAMPLE)
	{
		// Read sample
		S3M_Sample S3MSample;
		F_MOD_HANDLE_IO(
			rStream.ReadNE(S3MSample.m_aFilename) &&
			rStream.ReadLE(S3MSample.m_MemSegHigh) &&
			rStream.ReadLE(S3MSample.m_MemSegLow) &&
			rStream.ReadLE(S3MSample.m_Length) &&
			rStream.ReadLE(S3MSample.m_LoopStart) &&
			rStream.ReadLE(S3MSample.m_LoopEnd) &&
			rStream.ReadLE(S3MSample.m_Volume) &&
			rStream.ReadLE(S3MSample.m_Unused) &&
			rStream.ReadLE(S3MSample.m_Pack) &&
			rStream.ReadLE(S3MSample.m_Flags) &&
			rStream.ReadLE(S3MSample.m_C4Freq) &&
			rStream.ReadNE(S3MSample.m_aUnused) &&
			rStream.ReadNE(S3MSample.m_aName) &&
			rStream.ReadLE(S3MSample.m_Identifier)
		);

		// Check id
		if (S3MSample.m_Identifier != S3M_ID_SCRS)
		{
			FLog::Error("S3M: Unknown sample identifier 0x%.4X", S3MSample.m_Identifier);
			return false;
		}

		// Check packing
		if (S3MSample.m_Pack != 0)
		{
			FLog::Error("S3M: Sample packing not implemented");
			return false;
		}

		// Add instrument info
		if (pInfo)
		{
			FString Name(S3MSample.m_aName, sizeof(S3MSample.m_aName));
			Name.TrimTrailing();
			pInfo->m_InstrumentNames.PushBack(Name);
		}

		// Allocate sample
		rInstrument.m_bValid = true;
		rInstrument.AllocateSamples(rSamples, 1);
		FModuleSample& rSample = rInstrument.GetSample(0);

		// Initialize sample
		rSample.m_bValid		= true;
		rSample.m_FineTune		= S3MSample.m_C4Freq & 0xFFFF;
		rSample.m_Volume		= S3MSample.m_Volume;
		rSample.m_Panning		= 128;
		rSample.m_LoopStart		= S3MSample.m_LoopStart;
		rSample.m_LoopEnd		= S3MSample.m_LoopEnd;
		rSample.m_nSamples		= S3MSample.m_Length;
		rSample.m_RelativeNote	= 0;

		if (S3MSample.m_Flags & S3M_SAMPLE_FLAG_LOOP)
			rSample.m_LoopMode = FModuleWaveform::LOOP_FORWARD;
		else
			rSample.m_LoopMode = FModuleWaveform::LOOP_NONE;

		// Read sample data
		F_MOD_HANDLE_IO(rStream.Seek(FSeekOrigin::BEGIN, (fint(S3MSample.m_MemSegHigh) << 16 | fint(S3MSample.m_MemSegLow)) << 4));

		if (S3MSample.m_Flags & S3M_SAMPLE_FLAG_STEREO)
		{
			FLog::Error("S3M: Stereo samples not implemented");
			return false;
		}

		if (S3MSample.m_Flags & S3M_SAMPLE_FLAG_16BIT)
		{
			FArray<int16> SampleData;
			SampleData.SetNum(rSample.m_nSamples);

			F_MOD_HANDLE_IO(rStream.ReadArrayLE(SampleData.GetPtr(), rSample.m_nSamples));

			for (auto& rData : SampleData)
				rData = (uint16)rData - 0x8000;

			// Allocate waveform
			rSample.m_Waveform.Allocate(SampleData.GetPtr(), rSample.m_nSamples);
		}
		else
		{
			FArray<int8> SampleData;
			SampleData.SetNum(rSample.m_nSamples);

			F_MOD_HANDLE_IO(rStream.ReadArrayNE(SampleData.GetPtr(), rSample.m_nSamples));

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
// Description:	N/A
// ----------------------------------------------------------------
static bool S3M_LoadPattern(FReader& rStream, FModulePattern& rPattern, int aChannelMap[32], int nChannels)
{
	uint8 PackedData;
	FArray<FModuleNote> Notes;

	for (int Row = 0; Row < 64;)
	{
		F_MOD_HANDLE_IO(rStream.ReadNE(PackedData));

		if (PackedData)
		{
			const int iChannel = aChannelMap[PackedData & S3M_PACKED_PATTERN_CHANNEL_MASK];

			// Check if channel is enabled
			if (iChannel != -1)
			{
				FModuleNote Note;
				Note.m_Index = uint16(Row * nChannels + iChannel);

				// Has note
				if (PackedData & S3M_PACKED_PATTERN_NOTE)
				{
					uint8 Byte;
					F_MOD_HANDLE_IO(rStream.ReadLE(Byte));

					if (Byte == 255)
						Note.m_NoteNumber = -1;
					else if (Byte == 254)
						Note.m_NoteNumber = F_MOD_NOTE_KEY_OFF;
					else
					{
						// Compute note number
						// 4 bits for note number and 4 bits for octave
						const int NoteNumber = (Byte & 0xF) + 12 * (Byte >> 4);
						if (NoteNumber >= 96)
							Note.m_NoteNumber = -1; // Huh?
						else
							Note.m_NoteNumber = int8(NoteNumber);
					}

					uint8 iInstrument;
					F_MOD_HANDLE_IO(rStream.ReadLE(iInstrument));
					Note.m_iInstrument = iInstrument - 1;
				}

				// Has volume
				if (PackedData & S3M_PACKED_PATTERN_VOLUME)
				{
					uint8 Volume;
					F_MOD_HANDLE_IO(rStream.ReadLE(Volume));
					Note.m_VolumeColumn = FMin(Volume, uint8(64)) + 1; // 0 = no volume change, that's why +1 is needed
				}

				// Has command
				if (PackedData & S3M_PACKED_PATTERN_COMMAND)
				{
					F_MOD_HANDLE_IO(rStream.ReadLE(Note.m_Effect));
					F_MOD_HANDLE_IO(rStream.ReadLE(Note.m_EffectParam));
				}

				// Only add non-empty nodes
				if (!Note.IsEmpty())
					Notes.PushBack(Note);
			}
			else
			{
				// Huh
				if (PackedData & S3M_PACKED_PATTERN_NOTE)
					F_MOD_HANDLE_IO(rStream.Seek(FSeekOrigin::CURRENT, 2));
				if (PackedData & S3M_PACKED_PATTERN_VOLUME)
					F_MOD_HANDLE_IO(rStream.Seek(FSeekOrigin::CURRENT, 1));
				if (PackedData & S3M_PACKED_PATTERN_COMMAND)
					F_MOD_HANDLE_IO(rStream.Seek(FSeekOrigin::CURRENT, 2));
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
// Description:	N/A
// ----------------------------------------------------------------
bool FModuleSong::LoadS3M(FReader& rStream, const FModulePreferences&, FModuleInfo* pModuleInfo)
{
	// Read header
	S3M_Header Header;
	F_MOD_HANDLE_IO(
		rStream.ReadNE(Header.m_aSongName) &&
		rStream.ReadLE(Header.m_1A) &&
		rStream.ReadLE(Header.m_Type) &&
		rStream.ReadNE(Header.m_aUnused) &&
		rStream.ReadLE(Header.m_nOrders) &&
		rStream.ReadLE(Header.m_nInstruments) &&
		rStream.ReadLE(Header.m_nPatterns) &&
		rStream.ReadLE(Header.m_Flags) &&
		rStream.ReadLE(Header.m_CreatedWith) &&
		rStream.ReadLE(Header.m_FileFormatInfo) &&
		rStream.ReadLE(Header.m_Identifier) &&
		rStream.ReadLE(Header.m_GlobalVolume) &&
		rStream.ReadLE(Header.m_InitialSpeed) &&
		rStream.ReadLE(Header.m_InitialTempo) &&
		rStream.ReadLE(Header.m_MasterVolume) &&
		rStream.ReadLE(Header.m_UltraClickRemoval) &&
		rStream.ReadLE(Header.m_DefaultPanSetting)
	);

	// Check 0x1A, but don't fail on it
	if (Header.m_1A != 0x1A)
		FLog::Warning("S3M: 0x1A is 0x%.2X", Header.m_1A);

	// Check type
	if (Header.m_Type != 0x10)
	{
		FLog::Error("S3M: Unknown type 0x%.2X", Header.m_Type);
		return false;
	}

	// Check identifier
	if (Header.m_Identifier != S3M_ID_SCRM)
	{
		FLog::Error("S3M: Unknown identifier 0x%.4X", Header.m_Identifier);
		return false;
	}

	// Check limits
	if (Header.m_nOrders > F_MOD_MAX_ORDERS)
	{
		FLog::Error("S3M: %i orders, max is %i", Header.m_nOrders, F_MOD_MAX_ORDERS);
		return false;
	}
	if (Header.m_nPatterns > F_MOD_MAX_PATTERNS)
	{
		FLog::Error("S3M: %i patterns, max is %i", Header.m_nPatterns, F_MOD_MAX_PATTERNS);
		return false;
	}

	// Check flags
	m_FormatFlags = Header.m_Flags;

	if (Header.m_CreatedWith == 0x1300)
		m_FormatFlags |= S3M_FLAG_ST300_VOLUMESLIDES;

	if (Header.m_Flags & S3M_FLAG_ST2_VIBRATO)
		FLog::Warning("S3M: \"st2vibrato\" not implemented");
	if (Header.m_Flags & S3M_FLAG_ST2_TEMPO)
		FLog::Warning("S3M: \"st2tempo\" not implemented");
	if (Header.m_Flags & S3M_FLAG_AMIGA_SLIDES)
		FLog::Warning("S3M: \"amigaslides\" not implemented");
	if (Header.m_Flags & S3M_FLAG_SB_FILTER)
		FLog::Warning("S3M: \"enable filter/sfx with sb\" not implemented");

	// Read channel settings
	uint8 aChannelSettings[32];
	F_MOD_HANDLE_IO(rStream.Seek(FSeekOrigin::BEGIN, 0x40));
	F_MOD_HANDLE_IO(rStream.ReadNE(aChannelSettings));

	// Map S3M channel index to internal channel index
	int nChannels = 0;
	int aChannelMap[32];
	bool bLogAdlibWarning = true;

	for (int i = 0; i < 32; i++)
	{
		if (bLogAdlibWarning && aChannelSettings[i] >= 16 && aChannelSettings[i] <= 31)
		{
			FLog::Warning("S3M: Adlib instruments not implemented");
			bLogAdlibWarning = false;
		}

		if (aChannelSettings[i] < 16)
			aChannelMap[i] = nChannels++;
		else
			aChannelMap[i] = -1;
	}

	if (nChannels == 0 || nChannels > F_MOD_MAX_CHANNELS)
	{
		FLog::Error("S3M: %i channels, max is %i", nChannels, F_MOD_MAX_CHANNELS);
		return false;
	}

	// Read pattern orders
	{
		uint8 aOrders[F_MOD_MAX_ORDERS];
		F_MOD_HANDLE_IO(rStream.Read(aOrders, Header.m_nOrders));

		m_nOrders = 0;

		for (int i = 0; i < Header.m_nOrders; i++)
		{
			if (aOrders[i] < 254 && aOrders[i] < Header.m_nPatterns)
				m_nOrders++;
		}

		for (int i = 0, j = 0; i < Header.m_nOrders; i++)
		{
			if (aOrders[i] < 254 && aOrders[i] < Header.m_nPatterns)
				m_aOrders[j++] = aOrders[i];
		}
	}

	// Read parapointers
	FFixedArray<uint16> InstrumentPointers(Header.m_nInstruments);
	FFixedArray<uint16> PatternPointers(Header.m_nPatterns);

	for (int i = 0; i < Header.m_nInstruments; i++)
		F_MOD_HANDLE_IO(rStream.ReadLE(InstrumentPointers[i]));

	for (int i = 0; i < Header.m_nPatterns; i++)
		F_MOD_HANDLE_IO(rStream.ReadLE(PatternPointers[i]));

	// Set initial panning
	{
		// Read default pan positions only if header pan setting is 252
		uint8 aPanSettings[32] = { };
		if (Header.m_DefaultPanSetting == 252)
		{
			F_MOD_HANDLE_IO(rStream.ReadNE(aPanSettings));
		}

		for (int i = 0; i < 32; i++)
		{
			const int iChannel = aChannelMap[i];
			if (iChannel != -1)
			{
				// Default to center
				m_aInitialPanning[iChannel] = 128;

				// Only set panning if stereo is enabled
				if (Header.m_MasterVolume & S3M_MASTERVOLUME_STEREO)
				{
					if (aPanSettings[i] & F_BIT(5))
					{
						// Use provided panning
						m_aInitialPanning[iChannel] = uint8((aPanSettings[i] & 0xF) * 256 / 16 + 8);
					}
					else
					{
						// Set default stereo panning
						const int DefaultPanning = aChannelSettings[i] < 8 ? 0x3 : 0xC;
						m_aInitialPanning[iChannel] = uint8(DefaultPanning * 256 / 16 + 8);
					}
				}
			}
		}
	}

	// Load instruments
	{
		AllocateInstruments(Header.m_nInstruments);

		for (int i = 0; i < Header.m_nInstruments; i++)
		{
			F_MOD_HANDLE_IO(rStream.Seek(FSeekOrigin::BEGIN, InstrumentPointers[i] * 16));

			if (!S3M_LoadInstrument(rStream, m_Instruments[i], m_Samples, pModuleInfo))
				return false;
		}
	}

	// Load patterns
	{
		AllocatePatterns(Header.m_nPatterns);

		for (int i = 0; i < Header.m_nPatterns; i++)
		{
			F_MOD_HANDLE_IO(rStream.Seek(FSeekOrigin::BEGIN, PatternPointers[i] * 16 + 2));

			if (!S3M_LoadPattern(rStream, m_Patterns[i], aChannelMap, nChannels))
				return false;
		}
	}

	// Initialize
	m_bLoaded = true;
	m_Tracker = FModuleSong::TRACKER_ST3;
	m_nChannels = uint8(nChannels);
	m_InitialTempo = Header.m_InitialTempo > 0x20 ? Header.m_InitialTempo : 0x7D;
	m_InitialSpeed = FMax(Header.m_InitialSpeed, uint8(1));
	m_InitialGlobalVolume = Header.m_GlobalVolume;
	m_iRestartPosition = 0;

	// Module info
	if (pModuleInfo)
	{
		pModuleInfo->m_Name = FString(Header.m_aSongName, sizeof(Header.m_aSongName));
		pModuleInfo->m_Format = "S3M (Scream Tracker 3)";
		pModuleInfo->m_Comment = "";
		pModuleInfo->m_Name.Replace('\0', ' ');
		pModuleInfo->m_Name.Trim();

		switch (Header.m_CreatedWith >> 12)
		{
		case 1: pModuleInfo->m_TrackerName = "Scream Tracker"; break;
		case 2: pModuleInfo->m_TrackerName = "Imago Orpheus"; break;
		case 3: pModuleInfo->m_TrackerName = "Impulse Tracker"; break;
		case 4: pModuleInfo->m_TrackerName = Header.m_CreatedWith == 0x4100 ? "BeRoTracker" : "Schism Tracker"; break;
		case 5: pModuleInfo->m_TrackerName = "OpenMPT"; break;
		case 6: pModuleInfo->m_TrackerName = "BeRoTracker"; break;
		case 7: pModuleInfo->m_TrackerName = "CreamTracker"; break;
		default: pModuleInfo->m_TrackerName = "Unknown"; break;
		}

		pModuleInfo->m_TrackerName += FStringFormat(" %x.%.2x", (Header.m_CreatedWith & 0xFFF) >> 8, Header.m_CreatedWith & 0xFF);
	}

	return true;
}
