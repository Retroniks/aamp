// ----------------------------------------------------------------
// File: loader_xm.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <foo/base/string.h>
#include <foo/func/stream.h>
#include <framework/base/log.h>
#include <framework/math/math.h>
#include <framework/math/vector2.h>
#include <framework/audio/audiokit.h>
#include "module.h"

using namespace NFramework;

//
// XM Format
//
class CXMFormat : public CModuleFormat
{
public:
	bool	CanHandle(const NFoo::CMime &);
	bool	Load(NFoo::CInputStream &, CModule &, CModuleInfo *pModuleInfo);

private:
	static NFoo::CMime ms_Mime;
};

//
// XM Sample
//
struct XMSample
{
	uint32	m_DataLength;
	int32	m_LoopStart;
	int32	m_LoopLength;
	uint8	m_Volume;
	int8	m_FineTune;
	uint8	m_Flags;
	uint8	m_Pan;
	uint8	m_RelativeNote;
};

NFoo::CMime CXMFormat::ms_Mime("module/xm");
MACRO_ADD_MIME_FILEEXT(xm, "xm", "module/xm");
MACRO_REGISTER_CLASS(CXMFormat, "moduleformat")

// ----------------------------------------------------------------
// Name:		CanHandle
// Description: None
// ----------------------------------------------------------------
bool CXMFormat::CanHandle(const NFoo::CMime &Mime)
{
	if (Mime == ms_Mime)
		return true;

	return false;
}

// ----------------------------------------------------------------
// Name:		Load
// Description: None
// ----------------------------------------------------------------
bool CXMFormat::Load(NFoo::CInputStream &rStream, CModule &_rModule, CModuleInfo *pModuleInfo)
{
	return _rModule.LoadXM(rStream, pModuleInfo);
}

// ----------------------------------------------------------------
// Name:		TranslateEffects
// Description: None
// ----------------------------------------------------------------
static void TranslateEffects(CModule::CNote &rNote)
{
	if (rNote.m_Effect == 0 && rNote.m_EffectParam == 0)
		rNote.m_Effect = -1;

	// Volume column
	uint8 VolumeColumn = rNote.m_ExtEffect;

	if (VolumeColumn >= 0x10 && VolumeColumn <= 0x50)
	{
		rNote.m_ExtEffect = CModule::EExtEffect_SetVolume;
		rNote.m_ExtEffectParam = VolumeColumn - 0x10;
	}
	else
	{
		switch (VolumeColumn >> 4)
		{
			case 0x0:
				rNote.m_ExtEffect = -1;
				rNote.m_ExtEffectParam = 0;
				break;

			case 0x6:
				rNote.m_ExtEffect = CModule::EExtEffect_VolumeSlideDown;
				rNote.m_ExtEffectParam = VolumeColumn & 0xF;
				break;

			case 0x7:
				rNote.m_ExtEffect = CModule::EExtEffect_VolumeSlideUp;
				rNote.m_ExtEffectParam = VolumeColumn & 0xF;
				break;

			case 0x8:
				rNote.m_ExtEffect = CModule::EExtEffect_FineVolumeSlideDown;
				rNote.m_ExtEffectParam = VolumeColumn & 0xF;
				break;

			case 0x9:
				rNote.m_ExtEffect = CModule::EExtEffect_FineVolumeSlideUp;
				rNote.m_ExtEffectParam = VolumeColumn & 0xF;
				break;

			case 0xA:
				rNote.m_ExtEffect = CModule::EExtEffect_SetVibratoSpeed;
				rNote.m_ExtEffectParam = (VolumeColumn & 0xF);
				break;

			case 0xB:
				rNote.m_ExtEffect = CModule::EExtEffect_Vibrato;
				rNote.m_ExtEffectParam = (VolumeColumn & 0xF);
				break;

			case 0xC:
				rNote.m_ExtEffect = CModule::EExtEffect_SetPan;
				rNote.m_ExtEffectParam = (VolumeColumn & 0xF) * 255 / 0xF;
				break;

			case 0xD:
				rNote.m_ExtEffect = CModule::EExtEffect_PanSlideLeft;
				rNote.m_ExtEffectParam = VolumeColumn & 0xF;
				break;

			case 0xE:
				rNote.m_ExtEffect = CModule::EExtEffect_PanSlideRight;
				rNote.m_ExtEffectParam = VolumeColumn & 0xF;
				break;

			case 0xF:
				rNote.m_ExtEffect = CModule::EExtEffect_PortaNote;
				rNote.m_ExtEffectParam = (VolumeColumn & 0xF) << 4;
				break;

			default:
				CLog::Write("DEBUG: unknown volume column value '0x%x'\n", VolumeColumn);
		}
	}

	// Effect column
	switch (rNote.m_Effect)
	{
		case -1:
			break;

		case 0x0:
			rNote.m_Effect = CModule::EEffect_Arpeggio;
			break;

		case 0x1:
			if (rNote.m_ExtEffect == CModule::EExtEffect_PortaNote)
				CLog::Write("DEBUG: illegal effect combination\n");

			rNote.m_Effect = CModule::EEffect_PortaUp;
			break;

		case 0x2:
			if (rNote.m_ExtEffect == CModule::EExtEffect_PortaNote)
				CLog::Write("DEBUG: illegal effect combination\n");

			rNote.m_Effect = CModule::EEffect_PortaDown;
			break;

		case 0x3:
			if (rNote.m_ExtEffect == CModule::EExtEffect_PortaNote)
				CLog::Write("DEBUG: illegal effect combination\n");

			rNote.m_Effect = CModule::EEffect_PortaNote;
			break;

        case 0x4:
			rNote.m_Effect = CModule::EEffect_Vibrato;
			break;

		case 0x5:
			if (rNote.m_ExtEffect == CModule::EExtEffect_VolumeSlideDown ||
				rNote.m_ExtEffect == CModule::EExtEffect_VolumeSlideUp)
				CLog::Write("DEBUG: illegal effect combination\n");

			rNote.m_Effect = CModule::EEffect_VolumeSlide_PortaNote;
			break;

		case 0x6:
			if (rNote.m_ExtEffect == CModule::EExtEffect_VolumeSlideDown ||
				rNote.m_ExtEffect == CModule::EExtEffect_VolumeSlideUp)
				CLog::Write("DEBUG: illegal effect combination\n");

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
			if (rNote.m_ExtEffect == CModule::EExtEffect_VolumeSlideDown ||
				rNote.m_ExtEffect == CModule::EExtEffect_VolumeSlideUp)
				CLog::Write("DEBUG: illegal effect combination\n");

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
					if ((rNote.m_EffectParam & 0xF) > 0)
						rNote.m_Effect = CModule::EEffect_NoteDelay;
					else
						rNote.m_Effect = -1;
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

		case 0x10:
			rNote.m_Effect = CModule::EEffect_SetGlobalVolume;
			break;

		case 0x11:
			rNote.m_Effect = CModule::EEffect_GlobalVolumeSlide;
			break;

		case 0x14:
			rNote.m_Effect = CModule::EEffect_KeyOff;
			break;

		case 0x15:
			rNote.m_Effect = CModule::EEffect_SetEnvelopePosition;
			break;

		case 0x19:
			if (rNote.m_ExtEffect == CModule::EExtEffect_SetPan ||
				rNote.m_ExtEffect == CModule::EExtEffect_PanSlideLeft ||
				rNote.m_ExtEffect == CModule::EExtEffect_PanSlideRight)
				CLog::Write("DEBUG: illegal effect combination\n");

			rNote.m_Effect = CModule::EEffect_PanSlide;
			break;

		case 0x1B:
			rNote.m_Effect = CModule::EEffect_MultiRetrig;
			break;

		case 0x21:
			switch (rNote.GetEffectParam0())
			{
				case 0x1:
					rNote.m_Effect = CModule::EEffect_ExtraFinePortaUp;
					break;

				case 0x2:
					rNote.m_Effect = CModule::EEffect_ExtraFinePortaDown;
					break;
			}

			rNote.m_EffectParam &= 0xF;
			break;

		default:
			CLog::Write("DEBUG: unsupported effect '0x%x' used\n", rNote.m_Effect);
			rNote.m_Effect = -1;
	}
}

// ----------------------------------------------------------------
// Name:		ConvertDeltaToPCM
// Description: None
// ----------------------------------------------------------------
static void ConvertDeltaToPCM(CModule::CSample *pSample)
{
	int16 PCM = 0;

	for (int i = 0; i < pSample->m_DataLength; i++)
	{
		PCM += pSample->m_pData[i];
		pSample->m_pData[i] = PCM;
	}
}

// ----------------------------------------------------------------
// Name:		ComputeEnvelopeTable
// Description: None
// ----------------------------------------------------------------
static TStaticVector<uint8> ComputeEnvelopeTable(int NumPoints, NMath::TVector2<uint16> aPoints[12])
{
	TStaticVector<uint8> Table;

	int Length = -1;

	// Find x max
	for (int i = 0; i < NumPoints; i++)
	{
		if (aPoints[i].x > Length)
			Length = aPoints[i].x;
	}

	Table.SetLength(++Length);

	// Linear interpolate y
	int Point0 = -1, Point1, DeltaX;

	for (int i = 0; i < Length; i++)
	{
		Point1 = Min(Point0 + 1, NumPoints - 1);

		if (i >= aPoints[Point1].x)
		{
			if (++Point0 == NumPoints - 1)
			{
				Table[i] = aPoints[Point0].y;
				break;
			}

			Point1 = Point0 + 1;
			DeltaX = aPoints[Point1].x - aPoints[Point0].x;

			if (DeltaX == 0)
				continue;
		}

		int y0 = aPoints[Point0].y;
		int y1 = aPoints[Point1].y;

		Table[i] = y0 + (y1-y0) * (i-aPoints[Point0].x) / DeltaX;
	}

	return Table;
}

// ----------------------------------------------------------------
// Name:		LoadPattern
// Description: None
// ----------------------------------------------------------------
static bool LoadPattern(NFoo::CInputStream &rStream, CModule::CPattern &rPattern, int NumChannels)
{
	uint32 PatternHeaderSize;
	uint16 PatternLength;
	uint16 PatternDataSize;

	rStream.ReadLE(PatternHeaderSize);
	rStream.Seek(1, NFoo::CInputStream::ESeekCurrent);
	rStream.ReadLE(PatternLength);
	rStream.ReadLE(PatternDataSize);

	if (PatternLength > 256)
		return false;

	rPattern.m_Length = PatternLength;
	rPattern.m_Notes.SetLength(PatternLength * NumChannels);

	if (PatternDataSize > 0)
	{
		for (int j = 0; j < rPattern.m_Notes.GetLength(); j++)
		{
			uint8 Data;
			CModule::CNote &rNote = rPattern.m_Notes[j];

			int Note		= -1;
			int Instrument	= -1;
			int Volume		= 0;
			int Effect		= 0;
			int EffectParam = 0;

			rStream.ReadLE(Data);

			if (Data & 0x80)
			{
				if (Data & 1)
					Note = rStream.ReadLE<uint8>() - 1;
				if (Data & 2)
					Instrument = rStream.ReadLE<uint8>() - 1;
				if (Data & 4)
					Volume = rStream.ReadLE<uint8>();
				if (Data & 8)
					Effect = rStream.ReadLE<uint8>();
				if (Data & 16)
					EffectParam = rStream.ReadLE<uint8>();
			}
			else
			{
				Note = Data - 1;
				Instrument = rStream.ReadLE<uint8>() - 1;
				Volume = rStream.ReadLE<uint8>();
				Effect = rStream.ReadLE<uint8>();
				EffectParam = rStream.ReadLE<uint8>();
			}

			// Key Off
			if (Note == 96)
				Note = CModule::ENote_KeyOff;

			if (Instrument > 0x80)
				Instrument = -1;

			rNote.m_Note = Note;
			rNote.m_iInstrument = Instrument;
			rNote.m_Effect = Effect;
			rNote.m_EffectParam = EffectParam;
			rNote.m_ExtEffect = Volume;

			// Translate effects
			TranslateEffects(rNote);
		}
	}
	else
	{
		for (int i = 0; i < rPattern.m_Notes.GetLength(); i++)
		{
			rPattern.m_Notes[i].m_Note = -1;
			rPattern.m_Notes[i].m_iInstrument = -1;
			rPattern.m_Notes[i].m_Effect = -1;
		}
	}

	return true;
}

// ----------------------------------------------------------------
// Name:		LoadInstrument
// Description: None
// ----------------------------------------------------------------
static bool LoadInstrument(NFoo::CInputStream &rStream, CModule::CInstrument &rInstrument)
{
	uint32	InstrumentSize;
	int8	InstrumentName[23] = { 0 };
	int16	NumSamples = 0;

	uint32 StreamSampleOffset = rStream.GetPosition();
	rStream.ReadLE(InstrumentSize);
	rStream.Read(InstrumentName, 22);
	rStream.Seek(1, NFoo::CInputStream::ESeekCurrent);
	rStream.ReadLE(NumSamples);

	StreamSampleOffset += InstrumentSize;

	if (NumSamples > 0)
	{
		uint32 SampleHeaderSize;
		uint8  NumVolEnvelopePoints, NumPanEnvelopePoints;
		NMath::TVector2<uint16> VolEnvelopePoints[12], PanEnvelopePoints[12];

		rStream.ReadLE(SampleHeaderSize);
		rStream.Read(rInstrument.m_SampleTable, 96);
		rStream.Read(VolEnvelopePoints, 48);
		rStream.Read(PanEnvelopePoints, 48);
		rStream.ReadLE(NumVolEnvelopePoints);
		rStream.ReadLE(NumPanEnvelopePoints);

		rInstrument.m_VolSustainPoint 	= rStream.ReadLE<uint8>();
		rInstrument.m_VolLoopStart 		= rStream.ReadLE<uint8>();
		rInstrument.m_VolLoopEnd 		= rStream.ReadLE<uint8>();
		rInstrument.m_PanSustainPoint 	= rStream.ReadLE<uint8>();
		rInstrument.m_PanLoopStart		= rStream.ReadLE<uint8>();
		rInstrument.m_PanLoopEnd		= rStream.ReadLE<uint8>();
		rInstrument.m_VolEnvelopeType	= rStream.ReadLE<uint8>();
		rInstrument.m_PanEnvelopeType	= rStream.ReadLE<uint8>();
		rInstrument.m_VibType			= rStream.ReadLE<uint8>();
		rInstrument.m_VibSweep			= rStream.ReadLE<uint8>();
		rInstrument.m_VibDepth			= rStream.ReadLE<uint8>();
		rInstrument.m_VibRate			= rStream.ReadLE<uint8>();
		rInstrument.m_FadeOut			= rStream.ReadLE<uint16>();
		rInstrument.m_Valid = true;

		// Valid instrument?
		for (int i = 0; i < 96; i++)
		{
			if (rInstrument.m_SampleTable[i] >= NumSamples)
			{
				rInstrument.m_Valid = false;
				break;
			}
		}

		if (rInstrument.m_VibType > 3)
		{
			CLog::Write("DEBUG: invalid instrument vibrato type\n");
			rInstrument.m_VibType = 0;
		}

		// Volume Envelope
		if ((rInstrument.m_VolEnvelopeType & CModule::EEnvelope_On) && NumVolEnvelopePoints >= 2)
		{
			if (NumVolEnvelopePoints > 12)
			{
				CLog::Write("Invalid .xm-file: Too many envelope points\n");
				//return false;
			}

			rInstrument.m_VolEnvelopeTable = ComputeEnvelopeTable(NumVolEnvelopePoints, VolEnvelopePoints);
			rInstrument.m_VolSustainPoint = VolEnvelopePoints[rInstrument.m_VolSustainPoint].x;
			rInstrument.m_VolLoopStart = VolEnvelopePoints[rInstrument.m_VolLoopStart].x;
			rInstrument.m_VolLoopEnd = VolEnvelopePoints[rInstrument.m_VolLoopEnd].x;
		}
		else
			rInstrument.m_VolEnvelopeType = 0;

		// Panning Envelope
		if ((rInstrument.m_PanEnvelopeType & CModule::EEnvelope_On) && NumPanEnvelopePoints >= 2)
		{
			if (NumPanEnvelopePoints > 12)
			{
				CLog::Write("Invalid .xm-file: Too many envelope points\n");
				//return false;
			}

			rInstrument.m_PanEnvelopeTable = ComputeEnvelopeTable(NumPanEnvelopePoints, PanEnvelopePoints);
			rInstrument.m_PanSustainPoint = PanEnvelopePoints[rInstrument.m_PanSustainPoint].x;
			rInstrument.m_PanLoopStart = PanEnvelopePoints[rInstrument.m_PanLoopStart].x;
			rInstrument.m_PanLoopEnd = PanEnvelopePoints[rInstrument.m_PanLoopEnd].x;
		}
		else
			rInstrument.m_PanEnvelopeType = 0;

		// Load Samples
		TStaticVector<XMSample> XMSamples(NumSamples);

		// Seek to sample data
		rStream.Seek(StreamSampleOffset);

		// Allocate samples
		rInstrument.m_Samples.SetLength(NumSamples, 0x0);

		for (int j = 0; j < NumSamples; j++)
		{
			rStream.ReadLE(XMSamples[j].m_DataLength);
			rStream.ReadLE(XMSamples[j].m_LoopStart);
			rStream.ReadLE(XMSamples[j].m_LoopLength);
			rStream.ReadLE(XMSamples[j].m_Volume);
			rStream.ReadLE(XMSamples[j].m_FineTune);
			rStream.ReadLE(XMSamples[j].m_Flags);
			rStream.ReadLE(XMSamples[j].m_Pan);
			rStream.ReadLE(XMSamples[j].m_RelativeNote);
			rStream.Seek(23, NFoo::CInputStream::ESeekCurrent);

			CModule::CSample *pSample = rInstrument.m_Samples[j] = new CModule::CSample;

			if (XMSamples[j].m_DataLength > 0)
			{
				pSample->m_Valid		= true;
				pSample->m_LoopStart	= XMSamples[j].m_LoopStart;
				pSample->m_LoopEnd		= XMSamples[j].m_LoopStart + XMSamples[j].m_LoopLength;
				pSample->m_FineTune		= XMSamples[j].m_FineTune;
				pSample->m_Volume		= XMSamples[j].m_Volume;
				pSample->m_Pan			= XMSamples[j].m_Pan;
				pSample->m_RelativeNote = XMSamples[j].m_RelativeNote;

				// Looping
				if (XMSamples[j].m_Flags & 1)
					pSample->m_PlayMode = CMixerVoice::EPlayMode_Loop;
				else if (XMSamples[j].m_Flags & 2)
					pSample->m_PlayMode = CMixerVoice::EPlayMode_PingPong;
				else
					pSample->m_PlayMode = CMixerVoice::EPlayMode_Normal;
			}
			else
				pSample->m_Valid = false;
		}

		// Sample Data
		for (int j = 0; j < NumSamples; j++)
		{
			if (XMSamples[j].m_DataLength > 0)
			{
				int Bits = XMSamples[j].m_Flags & 16 ? 16 : 8;
				int Bytes = XMSamples[j].m_DataLength;

				CModule::CSample *pSample = rInstrument.m_Samples[j];

				if (Bits == 8)
				{
					pSample->m_DataLength = Bytes;
					pSample->m_pData = new int16 [pSample->m_DataLength + 1];

					int8 *pBuff = new int8 [Bytes]; // FIXME: avoid allocation
					rStream.Read(pBuff, Bytes);

					for (int k = 0; k < Bytes; k++)
						pSample->m_pData[k] = int16(pBuff[k]) << 8;

					SafeArrayDelete(pBuff);
				}
				else
				{
					pSample->m_DataLength = Bytes >> 1;
					pSample->m_pData = new int16 [pSample->m_DataLength + 1];

					rStream.Read(pSample->m_pData, Bytes);

					// Fix loop points in 16 bit
					pSample->m_LoopStart >>= 1;
					pSample->m_LoopEnd >>= 1;
				}

				// Convert delta values
				ConvertDeltaToPCM(pSample);

				// Sanity checks
				if (pSample->m_PlayMode != CMixerVoice::EPlayMode_Normal)
				{
					if (pSample->m_LoopEnd <= pSample->m_LoopStart)
					{
						CLog::Write("DEBUG: invalid loop\n");
						pSample->m_PlayMode = CMixerVoice::EPlayMode_Normal;
					}

					if (pSample->m_LoopEnd > pSample->m_DataLength)
					{
						CLog::Write("DEBUG: 'loop end' out of range\n");
						pSample->m_LoopEnd = pSample->m_DataLength;
					}
				}
			}
		}
	}
	else
	{
		rInstrument.m_Valid = false;
		rStream.Seek(StreamSampleOffset);
	}
	
	return true;
}

// ----------------------------------------------------------------
// Name:		LoadXM
// Description: None
// ----------------------------------------------------------------
bool CModule::LoadXM(NFoo::CInputStream &rStream, CModuleInfo *pModuleInfo)
{
	if (rStream.IsReady() == false)
		return false;

	// ID Text
	int8 ID[18] = { 0 };
	rStream.Read(ID, 17);

	if (NFoo::StringCompare(ID, "Extended Module: ", 17))
		return false;

	// Song Name
	if (pModuleInfo)
	{
		int8 Name[21] = { 0 };

		rStream.Read(Name, 20);

		pModuleInfo->m_pType = "Fast Tracker II";
		pModuleInfo->m_Name = Name;
	}
	else
		rStream.Seek(20, NFoo::CInputStream::ESeekCurrent);

	if (rStream.ReadLE<uint8>() != 0x1A)
		return false;

	// Header
	rStream.Seek(60);

	uint32 MainHeaderSize;
	uint16 SongLength, RestartPosition;
	uint16 NumChannels, NumPatterns, NumInstruments;
	uint16 Flags, Speed, BPM;

	rStream.ReadLE(MainHeaderSize);
	rStream.ReadLE(SongLength);
	rStream.ReadLE(RestartPosition);
	rStream.ReadLE(NumChannels);
	rStream.ReadLE(NumPatterns);
	rStream.ReadLE(NumInstruments);
	rStream.ReadLE(Flags);
	rStream.ReadLE(Speed);
	rStream.ReadLE(BPM);

	if (pModuleInfo)
	{
		pModuleInfo->m_NumChannels = NumChannels;
		pModuleInfo->m_NumInstruments = NumInstruments;
	}

	// Period Scale
	if (Flags & 1)
		m_PeriodScale = EPeriodScale_Linear;
	else
		m_PeriodScale = EPeriodScale_Amiga;

	m_InitialSpeed = Speed;
	m_InitialBPM = BPM;

	// Allocate Channels
	AllocateChannels(NumChannels);

	// Read Pattern Orders
	uint8 Orders[256];
	rStream.Read(Orders, 256);

	m_PatternOrders.SetLength(SongLength);

	for (int i = 0; i < SongLength; i++)
		m_PatternOrders[i] = Orders[i];

	//
	int NumRealPatterns = 0;

	for (int i = 0; i < SongLength; i++)
	{
		if (m_PatternOrders[i] + 1 > NumRealPatterns)
			NumRealPatterns = m_PatternOrders[i] + 1;
	}

	// Read Pattern Data
	rStream.Seek(60 + MainHeaderSize);
	m_Patterns.SetLength(Max(NumPatterns, NumRealPatterns));

	for (int i = 0; i < NumPatterns; i++)
	{
		if (!LoadPattern(rStream, m_Patterns[i], NumChannels))
			return false;
	}

	for (int i = NumPatterns; i < NumRealPatterns; i++)
	{
		m_Patterns[i].m_Length = 64;
		m_Patterns[i].m_Notes.SetLength(64 * NumChannels);
	}

	// Read Instruments
	m_Instruments.SetLength(NumInstruments);

	for (int i = 0; i < NumInstruments; i++)
		if (!LoadInstrument(rStream, m_Instruments[i]))
			return false;

	// Everythins seems fine...
	m_Mode = EMode_FastTracker;

	// Prepare module (remove invalid notes etc)
	Prepare();

	m_Ready = true;
	m_Playing = false;

	return true;
}
