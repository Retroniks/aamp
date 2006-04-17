// ----------------------------------------------------------------
// File: loader_mod.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <foo/base/string.h>
#include <foo/func/stream.h>
#include <framework/base/log.h>
#include <framework/func/string.h>
#include <framework/audio/audiokit.h>
#include "commands.h"
#include "module.h"
#include "tables.h"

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
// Name:		TranslateEffects
// Description: None
// ----------------------------------------------------------------
static void TranslateEffects(CModule::CNote &rNote)
{
	if (rNote.m_Effect == 0 && rNote.m_EffectParam == 0)
	{
		rNote.m_Effect = -1;
		return;
	}

	switch (rNote.m_Effect)
	{
		case 0x0:
			rNote.m_Effect = CModule::EEffect_Arpeggio;
			break;

		case 0x1:
			rNote.m_Effect = CModule::EEffect_PortaUp;
			break;

		case 0x2:
			rNote.m_Effect = CModule::EEffect_PortaDown;
			break;

		case 0x3:
			rNote.m_Effect = CModule::EEffect_PortaNote;
			break;

		case 0x4:
//			rModule.SetChannelCommand<TVibrato<>>(0x4);
			rNote.m_Effect = CModule::EEffect_Vibrato;
			break;

		case 0x5:
			rNote.m_Effect = CModule::EEffect_VolumeSlide_PortaNote;
			break;

		case 0x6:
			rNote.m_Effect = CModule::EEffect_VolumeSlide_Vibrato;
			break;

		case 0x7:
			rNote.m_Effect = CModule::EEffect_Tremolo;
			break;

		case 0x8:
			rNote.m_Effect = CModule::EEffect_SetPan;
			break;

		case 0x9:
			rNote.m_Effect = CModule::EEffect_SampleOffset;
			break;

		case 0xA:
			rNote.m_Effect = CModule::EEffect_VolumeSlide;
			break;

		case 0xB:
			rNote.m_Effect = CModule::EEffect_PatternJump;
			break;

		case 0xC:
			rNote.m_Effect = CModule::EEffect_SetVolume;
			break;

		case 0xD:
			rNote.m_Effect = CModule::EEffect_PatternBreak;
			break;

		case 0xF:
			if (rNote.m_EffectParam <= 0x1F)
			{
				if (rNote.m_EffectParam > 0)
					rNote.m_Effect = CModule::EEffect_SetSpeed;
				else
					rNote.m_Effect = -1;
			}
			else
				rNote.m_Effect = CModule::EEffect_SetTempo;
			break;

		case 0xE:
			switch (rNote.GetEffectParam0())
			{
				case 0x0:
					rNote.m_Effect = -1;
					break;

				case 0x1:
					rNote.m_Effect = CModule::EEffect_FinePortaUp;
					break;

				case 0x2:
					rNote.m_Effect = CModule::EEffect_FinePortaDown;
					break;

				case 0x5:
					rNote.m_Effect = CModule::EEffect_SetFineTune;
					break;

				case 0x6:
					rNote.m_Effect = CModule::EEffect_PatternRepeat;
					break;

				case 0x9:
					rNote.m_Effect = CModule::EEffect_Retrig;
					break;

				case 0xA:
					rNote.m_Effect = CModule::EEffect_FineVolumeSlideUp;
					break;

				case 0xB:
					rNote.m_Effect = CModule::EEffect_FineVolumeSlideDown;
					break;

				case 0xC:
					rNote.m_Effect = CModule::EEffect_NoteCut;
					break;

				case 0xD:
					rNote.m_Effect = CModule::EEffect_NoteDelay;
					break;

				case 0xE:
					rNote.m_Effect = CModule::EEffect_PatternDelay;
					break;

				default:
					CLog::Write("DEBUG: unsupported effect '0x%x:0x%x' used\n", rNote.m_Effect, rNote.GetEffectParam0());
					rNote.m_Effect = -1;
			}

			rNote.m_EffectParam &= 0xF;
			break;

		default:
			CLog::Write("DEBUG: unsupported effect '0x%x' used\n", rNote.m_Effect);
			rNote.m_Effect = -1;
	}
}

// ----------------------------------------------------------------
// Name:		CheckType
// Description: None
// ----------------------------------------------------------------
static bool CheckType(int8 Signature[4], int &NumSamples, int &NumChannels)
{
	if (!NFoo::StringCompare(Signature, "2CHN", 4))
	{
		// 2 channels, 31 instruments
		NumSamples = 31;
		NumChannels = 2;
	}
	else if(!NFoo::StringCompare(Signature, "M.K.", 4) ||
			!NFoo::StringCompare(Signature, "M!K!", 4) ||
			!NFoo::StringCompare(Signature, "FLT4", 4) ||
			!NFoo::StringCompare(Signature, "4CHN", 4))
	{
		// 4 channels, 31 instruments
		NumSamples = 31;
		NumChannels = 4;
	}
	else if(!NFoo::StringCompare(Signature, "6CHN", 4))
	{
		// 4 channels, 31 instruments
		NumSamples = 31;
		NumChannels = 6;
	}
	else if(!NFoo::StringCompare(Signature, "8CHN", 4) ||
			!NFoo::StringCompare(Signature, "CD81", 4))
	{
		// 8 channels, 31 instruments
		NumSamples = 31;
		NumChannels = 8;
	}
	else if(!NFoo::StringCompare(Signature + 2, "CH", 2))
	{
		// 10CH - 32CH, 31 instruments
		Signature[2] = 0;
		int Channels = CString(Signature).ToInt();

		if (Channels < 10 || Channels > 32)
			return false;

		NumSamples = 31;
		NumChannels = Channels;
	}
	else
	{
		// Oldest of them all... 4 channels, 15 instruments
		NumSamples = 15;
		NumChannels = 4;
	}

	return true;
}

// ----------------------------------------------------------------
// Name:		LoadSample
// Description: None
// ----------------------------------------------------------------
static bool LoadSample(NFoo::CInputStream &rStream, CModule::CInstrument &rInstrument)
{
	// All mod-instruments has one sample
	rInstrument.m_Samples.SetLength(1, new CModule::CSample);
	CModule::CSample &rSample = *rInstrument.m_Samples[0];

	//
	uint16	Length;
	uint8	Volume;
	uint8	FineTune;
	uint16	LoopStart;
	uint16	LoopLength;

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

	// Signature
	int8 Signature[4] = { 0 };

	rStream.Seek(1080);
	rStream.Read(Signature, 4);

	if (!CheckType(Signature, NumSamples, NumChannels))
		return false;

	// Allocate Channels
	AllocateChannels(NumChannels);

	// Song Name
	if (pModuleInfo)
	{
		int8 Name[21] = { 0 };

		rStream.Seek(0);
		rStream.Read(Name, 20);

		pModuleInfo->m_pType = "Sound/Pro/Fast Tracker";
		pModuleInfo->m_Name = Name;
		pModuleInfo->m_NumChannels = NumChannels;
		pModuleInfo->m_NumInstruments = NumSamples;
	}
	else
		rStream.Seek(20);

	// Read Samples
	m_Instruments.SetLength(NumSamples);

	for (int i = 0; i < m_Instruments.GetLength(); i++)
	{
		if (!LoadSample(rStream, m_Instruments[i]))
			return false;

		m_Instruments[i].m_Valid = m_Instruments[i].m_Samples[0]->m_Valid;
	}

	int SongLength = Min((int)rStream.ReadBE<uint8>(), 128);
	rStream.Seek(1, NFoo::CInputStream::ESeekCurrent);

	// Read Pattern Orders
	uint8 Orders[128];
	rStream.Read(Orders, 128);

	m_PatternOrders.SetLength(SongLength);

	for (int i = 0; i < SongLength; i++)
		m_PatternOrders[i] = Orders[i];

	// Compute Pattern Count
	int PatternCount = 0;

	for (int i = 0; i < SongLength; i++)
		if (m_PatternOrders[i] > PatternCount)
			PatternCount = m_PatternOrders[i];

	m_Patterns.SetLength(PatternCount + 1);

	// Old mod format doesn't have signature bytes
	if (NumSamples != 15)
		rStream.ReadBE<uint32>();

	// Read Pattern Data
	int NotesPerPattern = m_Channels.GetLength() * 64;

	for (int i = 0; i < m_Patterns.GetLength(); i++)
	{
		m_Patterns[i].m_Length = 64;
		m_Patterns[i].m_Notes.SetLength(NotesPerPattern);

		for (int j = 0; j < NotesPerPattern; j++)
		{
			CNote &rNote = m_Patterns[i].m_Notes[j];

			uint8 Bytes[4];
			rStream.Read(Bytes, 4);

			rNote.m_iInstrument = (Bytes[0] & 0xF0) + (Bytes[2] >> 4) - 1;
			rNote.m_Note = ((Bytes[0] & 0xF) << 8) + Bytes[1];
			rNote.m_Effect = Bytes[2] & 0xF;
			rNote.m_EffectParam = Bytes[3];
			rNote.m_ExtEffect = -1; // Volume column note used in mod

			// Trabslate effects
			TranslateEffects(rNote);

			// Convert amiga periods to notes
			if (rNote.m_Note > 0)
			{
				int Note = -1;

				// Reverse-search in the lookup table
				for (int k = 0; k < 60; k++)
					if (rNote.m_Note >= AmigaPeriodTable[0][k] - 1 && rNote.m_Note <= AmigaPeriodTable[0][k] + 1)
					{
						Note = k;
						break;
					}

				if (Note == -1)
				{
					// FIXME: no note found (FastTracker MOD)
					CLog::Write("DEBUG: no matching note found for period '%d'\n", rNote.m_Note);
					return false;
				}
				else
					rNote.m_Note = Note;
			}
			else
				rNote.m_Note = -1;
		}
	}

	// Read Sample Data
	for (int i = 0; i < m_Instruments.GetLength(); i++)
	{
		CSample *pSample = m_Instruments[i].m_Samples[0];

		if (pSample->m_DataLength == 0)
			continue;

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
	for (int i = 0; i < m_Channels.GetLength(); i += 4)
	{
		m_Channels[i].SetPan(0);

		if (i+1 < m_Channels.GetLength())
			m_Channels[i+1].SetPan(255);

		if (i+2 < m_Channels.GetLength())
			m_Channels[i+2].SetPan(255);

		if (i+3 < m_Channels.GetLength())
			m_Channels[i+3].SetPan(0);
	}

	// Prepare
	m_InitialSpeed = 6;
	m_InitialBPM = 125;
	m_Mode = EMode_ProTracker;
	m_PeriodScale = EPeriodScale_Amiga;

	Prepare();

	m_Ready = true;
	m_Playing = false;

	return true;
}
