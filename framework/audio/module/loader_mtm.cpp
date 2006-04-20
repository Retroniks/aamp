// ----------------------------------------------------------------
// File: loader_mtm.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <foo/base/string.h>
#include <foo/base/memory.h>
#include <foo/func/stream.h>
#include <framework/base/log.h>
#include <framework/func/string.h>
#include <framework/audio/audiokit.h>
#include "module.h"
#include "tables.h"

using namespace NFramework;

//
// MTM Format
//
class CMTMFormat : public CModuleFormat
{
public:
	bool	CanHandle(const NFoo::CMime &);
	bool	Load(NFoo::CInputStream &, CModule &, CModuleInfo *);

private:
	static NFoo::CMime ms_Mime;
};

struct MTMHeader
{
	uint8	aID[3];				// MTM file marker
	uint8	Version;			// upper major, lower nibble minor version number
	int8	aSongName[21];		// ASCIIZ songname (20 bytes, 1 extra byte for termination)
	uint16	NumTracks;			// number of tracks saved
	uint8	LastPattern;		// last pattern number saved
	uint8	LastOrder;			// last order number to play (songlength-1)
	uint16	CommentSize;		// length of comment field
	uint8	NumSamples;			// number of samples saved
	uint8	Attribute;			// attribute byte (unused)
	uint8	BeatsPerTrack;
	uint8	NumChannels;		// number of channels used
	uint8	aPanPositions[32];	// voice pan positions
};

struct MTMSample
{
	int8	aSampleName[23];
	uint32	Length;
	uint32	LoopStart;
	uint32	LoopEnd;
	uint8	FineTune;
	uint8	Volume;
	uint8	Attribute;
};

struct MTMTrack
{
	uint8	aByte[64][3];
};

// MIME
NFoo::CMime CMTMFormat::ms_Mime("module/mtm");
MACRO_ADD_MIME_FILEEXT(mtm, "mtm", "module/mtm");
MACRO_REGISTER_CLASS(CMTMFormat, "moduleformat")

// ----------------------------------------------------------------
// Name:		CanHandle
// Description: None
// ----------------------------------------------------------------
bool CMTMFormat::CanHandle(const NFoo::CMime &Mime)
{
	if (Mime == ms_Mime)
		return true;

	return false;
}

// ----------------------------------------------------------------
// Name:		Load
// Description: None
// ----------------------------------------------------------------
bool CMTMFormat::Load(NFoo::CInputStream &rStream, CModule &rModule, CModuleInfo *pModuleInfo)
{
	return rModule.LoadMTM(rStream, pModuleInfo);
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
			if (rNote.m_EffectParam & 0xF0)
				rNote.m_EffectParam &= 0xF0;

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
			rNote.m_EffectParam = (((rNote.m_EffectParam&0xf0)>>4)*10)+(rNote.m_EffectParam&0xf); // Convert DEC to HEX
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
// Name:		LoadSample
// Description: None
// ----------------------------------------------------------------
static bool LoadSample(NFoo::CInputStream &rStream, CModule::CInstrument &rInstrument, bool &Is16Bit)
{
	MTMSample s;
	NFoo::MemorySet(&s, 0, sizeof s);

	// All mtm-instruments has one sample
	rInstrument.m_Samples.SetLength(1, new CModule::CSample);
	CModule::CSample &rSample = *rInstrument.m_Samples[0];

	// Read sample
	rStream.Read(s.aSampleName, 22);
	rStream.ReadLE(s.Length);
	rStream.ReadLE(s.LoopStart);
	rStream.ReadLE(s.LoopEnd);
	rStream.ReadLE(s.FineTune);
	rStream.ReadLE(s.Volume);
	rStream.ReadLE(s.Attribute);

	if (s.Attribute & 1)
	{
		// Convert byte to samples
		s.Length >>= 1;
		s.LoopStart >>= 1;
		s.LoopEnd >>= 1;
		Is16Bit = true;
	}
	else
		Is16Bit = false;

	// Assign
	rSample.m_Valid			= true;
	rSample.m_DataLength	= s.Length;
	rSample.m_LoopStart		= s.LoopStart;
	rSample.m_LoopEnd		= s.LoopEnd;
	rSample.m_FineTune		= s.FineTune & 0xF;
	rSample.m_Volume		= s.Volume;
	rSample.m_Pan			= 128;
	rSample.m_pData			= 0x0;
	rSample.m_RelativeNote	= 0;

	if (s.LoopEnd - s.LoopStart > 2)
		rSample.m_PlayMode	= CMixerVoice::EPlayMode_Loop;
	else
		rSample.m_PlayMode	= CMixerVoice::EPlayMode_Normal;

	return true;
}

// ----------------------------------------------------------------
// Name:		LoadMTM
// Description: None
// ----------------------------------------------------------------
bool CModule::LoadMTM(NFoo::CInputStream &rStream, CModuleInfo *pModuleInfo)
{
	if (rStream.IsReady() == false)
		return false;

	MTMHeader h;
	NFoo::MemorySet(&h, 0, sizeof h);

	// Read header
	rStream.Read(h.aID, 3);
	rStream.ReadLE(h.Version);
	rStream.Read(h.aSongName, 20);
	rStream.ReadLE(h.NumTracks);
	rStream.ReadLE(h.LastPattern);
	rStream.ReadLE(h.LastOrder);
	rStream.ReadLE(h.CommentSize);
	rStream.ReadLE(h.NumSamples);
	rStream.ReadLE(h.Attribute);
	rStream.ReadLE(h.BeatsPerTrack);
	rStream.ReadLE(h.NumChannels);
	rStream.Read(h.aPanPositions, 32);

	AllocateChannels(h.NumChannels);

	// Read Samples
	bool aSample16Bit[256] = { false };

	m_Instruments.SetLength(h.NumSamples);

	for (int i = 0; i < m_Instruments.GetLength(); i++)
	{
		if (!LoadSample(rStream, m_Instruments[i], aSample16Bit[i]))
			return false;

		m_Instruments[i].m_Valid = m_Instruments[i].m_Samples[0]->m_Valid;
	}

	// Read Pattern Orders
	uint8 Orders[128];
	rStream.Read(Orders, 128);

	m_PatternOrders.SetLength(h.LastOrder + 1);

	for (int i = 0; i < m_PatternOrders.GetLength(); i++)
		m_PatternOrders[i] = Orders[i];

	// Tracks
	TStaticVector<MTMTrack> Tracks(h.NumTracks + 1);
	NFoo::MemorySet(&Tracks[0], 0, sizeof (MTMTrack)); // Track 0 is the empty track

	for (int i = 1; i < Tracks.GetLength(); i++)
		for (int j = 0; j < 64; j++)
			rStream.Read(Tracks[i].aByte[j], 3);

	// Patterns
	m_Patterns.SetLength(h.LastPattern + 1);

	for (int i = 0; i < m_Patterns.GetLength(); i++)
	{
		uint16 aTracks[32];
		
		for (int j = 0; j < 32; j++)
			rStream.ReadLE(aTracks[j]);

		m_Patterns[i].m_Length = 64;
		m_Patterns[i].m_Notes.SetLength(64 * h.NumChannels);
		CNote *pNote = m_Patterns[i].m_Notes.GetPointer();

		for (int j = 0; j < h.NumChannels; j++)
		{
			for (int k = 0; k < 64; k++)
			{
				uint8 *b = Tracks[aTracks[j]].aByte[k];
				CNote &rNote = m_Patterns[i].m_Notes[k*h.NumChannels + j];

				rNote.m_Note = (b[0] >> 2) - 1;
				rNote.m_iInstrument = (((b[0] & 3) << 4) | (b[1] >> 4)) - 1;
				rNote.m_Effect = b[1] & 0xF;
				rNote.m_EffectParam = b[2];
				rNote.m_ExtEffect = -1;

				if (rNote.m_Note != -1)
					rNote.m_Note++; // Why is this needed anyway...

				TranslateEffects(rNote);
			}
		}
	}

	// Skip Comments
	rStream.Seek(h.CommentSize, NFoo::CInputStream::ESeekCurrent);

	// Read Sample Data
	for (int i = 0; i < m_Instruments.GetLength(); i++)
	{
		CSample *pSample = m_Instruments[i].m_Samples[0];

		if (pSample->m_DataLength == 0)
			continue;

		// Allocate
		pSample->m_pData = new int16 [pSample->m_DataLength + 1];

        // Read
		if (aSample16Bit[i])
		{
			// 16-bit
			uint16 Data;

			for (int i = 0; i < pSample->m_DataLength; i++)
			{
				rStream.ReadLE(Data);
				pSample->m_pData[i] = Data - 0x8000;
			}
		}
		else
		{
			// 8-bit
			int8 Data;

			for (int j = 0; j < pSample->m_DataLength; j++)
			{
				rStream.Read(&Data, 1);
				pSample->m_pData[j] = (Data - 0x80) << 8;
			}
		}
	}

	// Set channel panning
	for (int i = 0; i < m_Channels.GetLength(); i++)
		m_Channels[i].SetPan(255 * h.aPanPositions[i] / 0xF);

	// Prepare
	m_InitialSpeed = 6;
	m_InitialBPM = 125;
	m_Mode = EMode_ProTracker;
	m_PeriodScale = EPeriodScale_Amiga;

	Prepare();

	m_Ready = true;
	m_Playing = false;

	// Module Information
	if (pModuleInfo)
	{
		pModuleInfo->m_Name = h.aSongName;
		pModuleInfo->m_pType = "MultiTracker";
		pModuleInfo->m_NumChannels = h.NumChannels;
		pModuleInfo->m_NumInstruments = h.NumSamples;
	}

	return true;
}
