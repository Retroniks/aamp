// ----------------------------------------------------------------
// File: module_s3m.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <foo/base/memory.h>
#include <foo/func/stream.h>
#include <framework/base/log.h>
#include <framework/sound/audioserver.h>
#include "module.h"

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

static uint8 *g_pPortamentoParams = 0x0; // Used to translate S3M portamento to internal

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
// Name:		TranslateEffects
// Description: None
// ----------------------------------------------------------------
static void TranslateEffects(CModule::CNote &rNote, int Channel)
{
	if (rNote.m_Effect == 0 && rNote.m_EffectParam == 0)
	{
		rNote.m_Effect = -1;
		return;
	}

	switch (rNote.m_Effect)
	{
		case -1:
			break;

		// Set Speed
		case 0x1:
			rNote.m_Effect = CModule::EEffect_SetSpeed;
			break;

		// Pattern Jump
		case 0x2:
			rNote.m_Effect = CModule::EEffect_PatternJump;
			break;

		// Pattern Break
		case 0x3:
			rNote.m_Effect = CModule::EEffect_PatternBreak;
			break;

		// Volume Slide
		case 0x4:
		{
			int LowNibble = rNote.m_EffectParam & 0xF;
			int HighNibble = rNote.m_EffectParam >> 4;

			if (LowNibble == 0xF && HighNibble != 0x0)
			{
				// Fine Volume Slide Up
				rNote.m_Effect = CModule::EEffect_FineVolumeSlideUp;
				rNote.m_EffectParam >>= 4;
			}
			else if (HighNibble == 0xF && LowNibble != 0x0)
			{
				// Fine Volume Slide Down
				rNote.m_Effect = CModule::EEffect_FineVolumeSlideDown;
				rNote.m_EffectParam &= 0xF;
			}
			else if (LowNibble == 0x0 || HighNibble == 0x0)
			{
				// Volume Slide Down/Up
				rNote.m_Effect = CModule::EEffect_VolumeSlide;
			}
			else
				rNote.m_Effect = -1;

			break;
		}

		// Portamento Down
		case 0x5:
		{
			if (rNote.m_EffectParam)
				g_pPortamentoParams[Channel] = rNote.m_EffectParam;

			int HighNibble = g_pPortamentoParams[Channel] >> 4;

			if (HighNibble == 0xF)
			{
				rNote.m_Effect = CModule::EEffect_FinePortaDown;
				rNote.m_EffectParam &= 0xF;
			}
			else if (HighNibble == 0xE)
			{
				rNote.m_Effect = CModule::EEffect_ExtraFinePortaDown;
				rNote.m_EffectParam &= 0xF;
			}
			else
				rNote.m_Effect = CModule::EEffect_PortaDown;

			break;
		}

		// Portamento Up
		case 0x6:
		{
			if (rNote.m_EffectParam)
				g_pPortamentoParams[Channel] = rNote.m_EffectParam;

			int HighNibble = g_pPortamentoParams[Channel] >> 4;

			if (HighNibble == 0xF)
			{
				rNote.m_Effect = CModule::EEffect_FinePortaUp;
				rNote.m_EffectParam &= 0xF;
			}
			else if (HighNibble == 0xE)
			{
				rNote.m_Effect = CModule::EEffect_ExtraFinePortaUp;
				rNote.m_EffectParam &= 0xF;
			}
			else
				rNote.m_Effect = CModule::EEffect_PortaUp;

			break;
		}


		// Portamento to Note
		case 0x7:
			rNote.m_Effect = CModule::EEffect_PortaNote;
			break;

		// Vibrato
		case 0x8:
			rNote.m_Effect = CModule::EEffect_Vibrato;
			break;

		// Tremor
//		case 0x9:

		// Arpeggio
		case 0xA:
			rNote.m_Effect = CModule::EEffect_Arpeggio;
			break;

		// Volume Slide + Vibrato
		case 0xB:
			rNote.m_Effect = CModule::EEffect_VolumeSlide_Vibrato;
			break;

		// Volume Slide + Portamento to Note
		case 0xC:
			rNote.m_Effect = CModule::EEffect_VolumeSlide_PortaNote;
			break;

		// Sample Offset
		case 0xF:
			rNote.m_Effect = CModule::EEffect_SampleOffset;
			break;

		// Retrig
		case 0x11:
			rNote.m_Effect = CModule::EEffect_MultiRetrig;
			break;

		// Tremolo
		case 0x12:
			rNote.m_Effect = CModule::EEffect_Tremolo;
			break;

		// Special
		case 0x13:
		{
			switch (rNote.m_EffectParam >> 4)
			{
				// Set Pan
				case 0x8:
					rNote.m_Effect = CModule::EEffect_SetPan;
					rNote.m_EffectParam &= 0xF;
					rNote.m_EffectParam *= 17;
					break;

				// Pattern Repeat
				case 0xB:
					rNote.m_Effect = CModule::EEffect_PatternRepeat;
					rNote.m_EffectParam &= 0xF;
					break;

				// Note Cut
				case 0xC:
					rNote.m_Effect = CModule::EEffect_NoteCut;
					rNote.m_EffectParam &= 0xF;
					break;

				// Note Delay
				case 0xD:
					rNote.m_Effect = CModule::EEffect_NoteDelay;
					rNote.m_EffectParam &= 0xF;
					break;

				// Pattern Delay
				case 0xE:
					rNote.m_Effect = CModule::EEffect_PatternDelay;
					rNote.m_EffectParam &= 0xF;
					break;

				default:
					CLog::Write("DEBUG: unsupported effect '0x13:0x%X' used\n", rNote.m_Effect);
					rNote.m_Effect = -1;
			}

			break;
		}

		// Set Tempo
		case 0x14:
			if (rNote.m_EffectParam >= 0x20)
				rNote.m_Effect = CModule::EEffect_SetTempo;
			else
				rNote.m_Effect = -1;
			break;

		// Fine vibrato
		case 0x15:
			rNote.m_Effect = CModule::EEffect_FineVibrato;
			break;

		// Set Global Volume
		case 0x16:
			rNote.m_Effect = CModule::EEffect_SetGlobalVolume;
			break;

		default:
			CLog::Write("DEBUG: unsupported effect '0x%X' used\n", rNote.m_Effect);
			rNote.m_Effect = -1;
	}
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

	rSample.m_DataLength = Min(rSample.m_DataLength, 64000);
	//Assert(rSample.m_DataLength <= 64000);

	// Looping
	if (Flags & 1)
	{
		rSample.m_PlayMode = CAudioServer::EPlayMode_Loop;

		if (rSample.m_LoopEnd <= rSample.m_LoopStart)
		{
			CLog::Write("DEBUG: invalid loop\n");
			rSample.m_PlayMode = CAudioServer::EPlayMode_Normal;
		}

		if (rSample.m_LoopEnd > rSample.m_DataLength)
		{
			CLog::Write("DEBUG: 'loop end' out of range\n");
			rSample.m_LoopEnd = rSample.m_DataLength;
		}
	}
	else
		rSample.m_PlayMode = CAudioServer::EPlayMode_Normal;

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
			rSample.m_pData[i] = ((int)Data - 128) << 8;
		}
	}

	return true;
}

// ----------------------------------------------------------------
// Name:		LoadPattern
// Description: None
// ----------------------------------------------------------------
static bool LoadPattern(NFoo::CInputStream &rStream, CModule::CPattern &rPattern, int NumChannels, int &rNumUsedChannels)
{
	int Row = 0;
	uint8 Data;

	int GreatestChannel = 0;

	while (Row < 64)
	{
		rStream.Read(&Data, 1);

		if (Data)
		{
			int Channel = Data & 31;

			if (Channel < NumChannels)
			{
				// Find out how many channels actually are used
				if ((Data & ~31) && Channel > rNumUsedChannels)
					rNumUsedChannels = Channel;

				CModule::CNote &rNote = rPattern.m_Notes[Row * NumChannels + Channel];

				// Has note
				if (Data & 32)
				{
					int Byte = rStream.ReadLE<uint8>();

					if (Byte == 255)
						rNote.m_Note = -1;
					else if (Byte == 254)
						rNote.m_Note = CModule::ENote_KeyOff;
					else
					{
						// 4 bits for note number and 4 bits for octave
						int Note = Byte & 0xF;
						int Octave = Byte >> 4;

						// Compute note number
						rNote.m_Note = Note + 12 * Octave;

						if (rNote.m_Note >= 96)
							rNote.m_Note = -1; // Huh?
					}

					rNote.m_iInstrument = int(rStream.ReadLE<uint8>()) - 1;
				}

				// Has volume
				if (Data & 64)
				{
					rNote.m_ExtEffect = CModule::EExtEffect_SetVolume;
					rNote.m_ExtEffectParam = Clamp(rStream.ReadLE<uint8>(), 0, 64);
				}

				// Has command
				if (Data & 128)
				{
					rNote.m_Effect = rStream.ReadLE<uint8>();
					rNote.m_EffectParam = rStream.ReadLE<uint8>();
				}

				// Translate ScreamTracker effects to internal
				TranslateEffects(rNote, Channel);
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
	if (pModuleInfo)
	{
		int8 Name[29] = {0};
		rStream.Read(Name, 28);

		pModuleInfo->m_Name = Name;
		pModuleInfo->m_pType = "Scream Tracker";
	}
	else
		rStream.Seek(28);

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

	// 0 Vol Optimizations
	if (Flags & 8)
		m_Flags |= EFlag_S3M_ZeroVolOpts;

	// Volumes slides on every tick
	if (Version == 0x300 || Flags & 64)
		m_Flags |= EFlag_S3M_Slides;

	uint8 GlobalVolume, MasterVolume, InitialBPM, InitialSpeed;
	uint8 ChannelSettings[32];
	uint8 ChannelPanSettings[32];

	rStream.ReadLE(GlobalVolume);
	rStream.ReadLE(InitialSpeed);
	rStream.ReadLE(InitialBPM);
	rStream.ReadLE(MasterVolume);
	rStream.Seek(0x40);
	rStream.Read(ChannelSettings, 32);

	int NumChannels = 0;

	for (int i = 0; i < 32; i++)
		if (ChannelSettings[i] < 32)
			NumChannels++;

	AllocateChannels(NumChannels);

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
	rStream.Read(ChannelPanSettings, 32);

	// Read Instruments
	m_Instruments.SetLength(NumInstruments);

	for (int i = 0; i < NumInstruments; i++)
	{
		// Seek
		rStream.Seek(InstrumentPointers[i] * 16 + 13);

		LoadInstrument(rStream, m_Instruments[i]);
	}

	// Read Patterns
	g_pPortamentoParams = new uint8 [NumChannels];
	NFoo::MemorySet(g_pPortamentoParams, 0, NumChannels);

	m_Patterns.SetLength(NumPatterns);

	int NumUsedChannels = 0;

	for (int i = 0; i < NumPatterns; i++)
	{
		rStream.Seek(PatternPointers[i] * 16 + 2);

		m_Patterns[i].m_Length = 64;
		m_Patterns[i].m_Notes.SetLength(64 * NumChannels);

		LoadPattern(rStream, m_Patterns[i], NumChannels, NumUsedChannels);
	}

	CLog::Write("DEBUG: %i unused channels\n", NumChannels - NumUsedChannels);

	SafeArrayDelete(g_pPortamentoParams);

	// Everythins seems fine...
	m_Mode = EMode_ScreamTracker;

	// Prepare module (remove invalid notes etc)
	Prepare();

	// Set channel panning
	for (int i = 0; i < m_Channels.GetLength(); i++)
	{
		// Is this correct?
		if (ChannelSettings[i] < 8)
			m_Channels[i].SetPan(0x30);
		else
			m_Channels[i].SetPan(0xC0);

		// And this?
		if (ChannelPanSettings[i] & 0x20)
			m_Channels[i].SetPan((ChannelPanSettings[i] & 0xF) * 0xFF / 0xF);
	}

	m_Ready = true;
	m_Playing = false;

	// Module Info
	if (pModuleInfo)
	{
		pModuleInfo->m_NumChannels = NumChannels;
		pModuleInfo->m_NumInstruments = NumInstruments;
	}

	return true;
}
