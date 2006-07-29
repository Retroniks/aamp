// ----------------------------------------------------------------
// File: format_s3m.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <foo/base/memory.h>
#include <foo/func/stream.h>
#include <framework/base/log.h>
#include <framework/audio/audiokit.h>
#include "module.h"
#include "screamtracker.h"

using namespace NFramework;

//
// S3M Format
//
class CS3MFormat : public CModuleFormat
{
public:
	bool	CanHandle(const NFoo::CMime &);
	bool	Load(NFoo::CInputStream &, CModule &, CModuleInfo *);

private:
	static NFoo::CMime ms_Mime;
};

NFoo::CMime CS3MFormat::ms_Mime("module/s3m");
MACRO_ADD_MIME_FILEEXT(s3m, "s3m", "module/s3m");
MACRO_REGISTER_CLASS(CS3MFormat, "moduleformat")

// ----------------------------------------------------------------
// Name:		CanHandle
// Description: None
// ----------------------------------------------------------------
bool CS3MFormat::CanHandle(const NFoo::CMime &Mime)
{
	if (Mime == ms_Mime)
		return true;

	return false;
}

// ----------------------------------------------------------------
// Name:		Load
// Description: None
// ----------------------------------------------------------------
bool CS3MFormat::Load(NFoo::CInputStream &rStream, CModule &rModule, CModuleInfo *pModuleInfo)
{
	return rModule.LoadS3M(rStream, pModuleInfo);
}

// ----------------------------------------------------------------
// Name:		LoadInstrument
// Description: None
// ----------------------------------------------------------------
static bool LoadInstrument(NFoo::CInputStream &rStream, CModule::CInstrument &rInstrument)
{
	uint8  MemSegHigh;
	uint16 MemSegLow;
	uint32 Length, LoopStart, LoopEnd;
	uint8  Volume, Pack, Flags;
	uint32 C4Freq, Identification;

	rInstrument.m_Valid = true;

	// Read
	rStream.ReadLE(MemSegHigh);
	rStream.ReadLE(MemSegLow);
	rStream.ReadLE(Length);
	rStream.ReadLE(LoopStart);
	rStream.ReadLE(LoopEnd);
	rStream.ReadLE(Volume);
	rStream.Seek(1, NFoo::CInputStream::ESeekCurrent);
	rStream.ReadLE(Pack);
	rStream.ReadLE(Flags);
	rStream.ReadLE(C4Freq);
	rStream.Seek(12 + 28, NFoo::CInputStream::ESeekCurrent);
	rStream.ReadLE(Identification);

	if (Identification != 0x53524353)
		return false;

	Assert(Pack == 0);

	rInstrument.m_Samples.SetLength(1, new CModule::CSample);
	CModule::CSample &rSample = *rInstrument.m_Samples[0];

	// Assign
	rSample.m_Valid			= true;
	rSample.m_FineTune		= C4Freq & 0xFFFF;
	rSample.m_Volume		= Volume;
	rSample.m_Pan			= 128;
	rSample.m_LoopStart		= LoopStart;
	rSample.m_LoopEnd		= LoopEnd;
	rSample.m_DataLength	= Length;
	rSample.m_pData			= new int16 [rSample.m_DataLength + 1];
	rSample.m_RelativeNote	= 0;

//	rSample.m_DataLength = Min(rSample.m_DataLength, 64000);
	if (rSample.m_DataLength > 64000)
		CLog::Write("DEBUG: sample length > 64000, non-standard S3M\n");

	// Looping
	if (Flags & 1)
		rSample.m_PlayMode = CMixerVoice::EPlayMode_Loop;
	else
		rSample.m_PlayMode = CMixerVoice::EPlayMode_Normal;

	// Sample Data
	rStream.Seek((uint32(MemSegHigh) << 16 | MemSegLow) << 4);

	// Stereo Sample
	if (Flags & 2)
		NFoo::DebugBreak();

	if (Flags & 4)
	{
		// 16-bit
		uint16 Data;

		for (int i = 0; i < rSample.m_DataLength; i++)
		{
			rStream.ReadLE(Data);
			rSample.m_pData[i] = Data - 0x8000;
		}
	}
	else
	{
		// 8-bit
		uint8 Data;

		for (int i = 0; i < rSample.m_DataLength; i++)
		{
			rStream.Read(&Data, 1);
			rSample.m_pData[i] = (Data - 0x80) << 8;
		}
	}

	return true;
}

// ----------------------------------------------------------------
// Name:		LoadPattern
// Description: None
// ----------------------------------------------------------------
static bool LoadPattern(NFoo::CInputStream &rStream, CModule::CPattern &rPattern, int8 aChannelMap[32], int NumChannels, int &rNumUsedChannels)
{
	int Row = 0;
	uint8 Data;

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

				// Has note
				if (Data & 32)
				{
					int Byte = rStream.ReadLE<uint8>();

					if (Byte == 255)
						Note.m_Note = -1;
					else if (Byte == 254)
						Note.m_Note = CModule::NOTE_KEYOFF;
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

				Note.m_Index = Row * NumChannels + Channel;
				rPattern.AddNote(Note);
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

	return true;
}

// ----------------------------------------------------------------
// Name:		LoadS3M
// Description: None
// ----------------------------------------------------------------
bool CModule::LoadS3M(NFoo::CInputStream &rStream, CModuleInfo *pModuleInfo)
{
	if (rStream.IsReady() == false)
		return false;

	// Song Name
	int8 Name[29] = {0};
	rStream.Read(Name, 28);

	if (rStream.ReadLE<uint16>() != 0x101A)
		return false;

	rStream.Seek(0x20);

	uint16 NumOrders, NumInstruments, NumPatterns;
	uint16 Flags, CreatedWith, FileFormatInfo;

	rStream.ReadLE(NumOrders);
	rStream.ReadLE(NumInstruments);
	rStream.ReadLE(NumPatterns);
	rStream.ReadLE(Flags);
	rStream.ReadLE(CreatedWith);
	rStream.ReadLE(FileFormatInfo);

	if (rStream.ReadLE<uint32>() != 0x4D524353) // 'S' 'C' 'R' 'M'
		return false;

	uint16 Tracker = CreatedWith >> 12;
	uint16 Version = CreatedWith & 0xFFF;

	// Check flags
	m_FormatFlags = Flags;

	if (Flags & 1)
		CLog::Write("DEBUG: \"st2vibrato\" not implemented\n");
	if (Flags & 2)
		CLog::Write("DEBUG: \"st2tempo\" not implemented\n");
	if (Flags & 4)
		CLog::Write("DEBUG: \"amigaslides\" not implemented\n");
	if (Flags & 16)
		CLog::Write("DEBUG: \"amiga limits\" not implemented\n");
	if (Flags & 32)
		CLog::Write("DEBUG: \"enable filter/sfx with sb\" not implemented\n");

	// Module Parameters
	uint8 GlobalVolume, MasterVolume, InitialBPM, InitialSpeed;
	uint8 aChannelSettings[32];
	int8  aChannelMap[32]; // Maps S3M channel index to internal channel index

	rStream.ReadLE(GlobalVolume);
	rStream.ReadLE(InitialSpeed);
	rStream.ReadLE(InitialBPM);
	rStream.ReadLE(MasterVolume);
	rStream.Seek(0x40);
	rStream.Read(aChannelSettings, 32);

	int NumChannels = 0;

	for (int i = 0; i < 32; i++)
		if (aChannelSettings[i] < 32)
			aChannelMap[i] = NumChannels++;
		else
			aChannelMap[i] = -1;

	AllocateChannels<CScreamTrackerChannel>(NumChannels);

	// Assign variables
	m_InitialSpeed	= InitialSpeed;
	m_InitialBPM	= InitialBPM;
	m_GlobalVolume	= GlobalVolume;
    m_PatternOrders.SetLength(NumOrders);

	// Read Pattern Orders
	uint8 *pOrders = new uint8 [NumOrders];
	rStream.Read(pOrders, NumOrders);

	int NumRealOrders = 0;

	for (int i = 0; i < NumOrders; i++)
		if (pOrders[i] < 254 && pOrders[i] < NumPatterns)
			NumRealOrders++;

	m_PatternOrders.SetLength(NumRealOrders);

	for (int i = 0, j = 0; i < NumOrders; i++)
		if (pOrders[i] < 254 && pOrders[i] < NumPatterns)
			m_PatternOrders[j++] = pOrders[i];

	SafeArrayDelete(pOrders);

	// Read Parapointers
	TStaticVector<uint16> InstrumentPointers;
	TStaticVector<uint16> PatternPointers;

	InstrumentPointers.SetLength(NumInstruments);
	PatternPointers.SetLength(NumPatterns);

	for (int i = 0; i < NumInstruments; i++)
		rStream.ReadLE(InstrumentPointers[i]);

	for (int i = 0; i < NumPatterns; i++)
		rStream.ReadLE(PatternPointers[i]);

	// Default Pan Settings
	uint8 aChannelPanSettings[32];
	rStream.Read(aChannelPanSettings, 32);

	// Read Instruments
	m_Instruments.SetLength(NumInstruments);

	for (int i = 0; i < NumInstruments; i++)
	{
		// Seek
		rStream.Seek(InstrumentPointers[i] * 16 + 13);

		LoadInstrument(rStream, m_Instruments[i]);
	}

	// Read Patterns
	m_Patterns.SetLength(NumPatterns);

	int NumUsedChannels = 0;

	for (int i = 0; i < NumPatterns; i++)
	{
		m_Patterns[i].m_Length = 64;
		rStream.Seek(PatternPointers[i] * 16 + 2);
		LoadPattern(rStream, m_Patterns[i], aChannelMap, NumChannels, NumUsedChannels);
	}

	CLog::Write("DEBUG: %i unused channels\n", NumChannels - NumUsedChannels);

	// Set channel panning
	for (int i = 0; i < m_Channels.GetLength(); i++)
	{
		if (aChannelPanSettings[i] & 0x20)
		{
			m_Channels[i]->SetPan((aChannelPanSettings[i] & 0xF) * 0xFF / 0xF);
		}
		else
		{
			if (MasterVolume & 0x80) // Is Stereo?
			{
				if (aChannelSettings[i] < 8)
					m_Channels[i]->SetPan(0x3 * 0xFF / 0xF);
				else
					m_Channels[i]->SetPan(0xC * 0xFF / 0xF);
			}
			else
				m_Channels[i]->SetPan(0x7 * 0xFF / 0xF);
		}
	}

	// Initialize
	PrepareForPlaying();

	m_Ready = true;
	m_Playing = false;

	// Module Info
	if (pModuleInfo)
	{
		pModuleInfo->m_Name = Name;
		pModuleInfo->m_pType = "Scream Tracker";
	}

	return true;
}
