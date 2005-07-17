// ----------------------------------------------------------------
// File: module_xm.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <foo/base/string.h>
#include <foo/func/stream.h>
#include <framework/base/log.h>
#include <framework/math/math.h>
#include <framework/math/vector2.h>
#include <framework/sound/soundserver.h>
#include "module.h"

using namespace NFramework;

namespace
{
	struct SXMSample
	{
		uint32	m_DataLength;
		uint32	m_LoopStart;
		uint32	m_LoopLength;
		uint8	m_Volume;
		int8	m_FineTune;
		uint8	m_Flags;
		uint8	m_Panning;
		uint8	m_RelativeNote;
	};
};

// ----------------------------------------------------------------
// Name:		ConvertXMEffectToInternal
// Description: None
// ----------------------------------------------------------------
static void ConvertXMEffectToInternal(CModule::CNote &_rNote)
{
	if (_rNote.m_Effect == 0 && _rNote.m_EffectParam == 0)
	{
		_rNote.m_Effect = -1;
		return;
	}

	switch (_rNote.m_Effect)
	{
		case 0x0:
			_rNote.m_Effect = CModule::EEffect_Arpeggio;
			break;

		case 0x1:
			_rNote.m_Effect = CModule::EEffect_SlideUp;
			break;

		case 0x2:
			_rNote.m_Effect = CModule::EEffect_SlideDown;
			break;

		case 0x3:
			_rNote.m_Effect = CModule::EEffect_SlideTo;
			break;

        case 0x4:
			_rNote.m_Effect = CModule::EEffect_Vibrato;
			break;

		case 0x5:
			_rNote.m_Effect = CModule::EEffect_SlideTo_VolumeSlide;
			break;

		case 0x6:
			_rNote.m_Effect = CModule::EEffect_Vibrato_VolumeSlide;
			break;

		case 0x7:
			_rNote.m_Effect = CModule::EEffect_Tremolo;
			break;

		case 0x8:
			_rNote.m_Effect = CModule::EEffect_SetPan;
			break;

		case 0x9:
			_rNote.m_Effect = CModule::EEffect_SampleOffset;
			break;

		case 0xA:
			_rNote.m_Effect = CModule::EEffect_VolumeSlide;
			break;

		case 0xB:
			_rNote.m_Effect = CModule::EEffect_PatternJump;
			break;

		case 0xC:
			_rNote.m_Effect = CModule::EEffect_SetVolume;
			break;

		case 0xD:
			_rNote.m_Effect = CModule::EEffect_PatternBreak;
			break;

		case 0xE:
			switch (_rNote.EffectParam0())
			{
				case 0x0:
					_rNote.m_Effect = -1;
					break;

				case 0x1:
					_rNote.m_Effect = CModule::EEffect_FineSlideUp;
					break;

				case 0x2:
					_rNote.m_Effect = CModule::EEffect_FineSlideDown;
					break;

				case 0x5:
					_rNote.m_Effect = CModule::EEffect_SetFineTune;
					break;

				case 0x6:
					_rNote.m_Effect = CModule::EEffect_PatternRepeat;
					break;

				case 0xA:
					_rNote.m_Effect = CModule::EEffect_FineVolumeSlideUp;
					break;

				case 0xB:
					_rNote.m_Effect = CModule::EEffect_FineVolumeSlideDown;
					break;

				case 0xC:
					_rNote.m_Effect = CModule::EEffect_NoteCut;
					break;

				case 0xD:
					_rNote.m_Effect = CModule::EEffect_NoteDelay;
					break;

				case 0xE:
					_rNote.m_Effect = CModule::EEffect_PatternDelay;
					break;

				default:
					CLog::Write("  *** warning: unsupported effect '%x:%x' used\n", _rNote.m_Effect, _rNote.EffectParam0());
					_rNote.m_Effect = -1;
			}

			_rNote.m_EffectParam &= 0xF;
			break;

		case 0xF:
			_rNote.m_Effect = CModule::EEffect_SetSpeed;
			break;

		case 0x10:
			_rNote.m_Effect = CModule::EEffect_SetGlobalVolume;
			break;

		case 0x11:
			_rNote.m_Effect = CModule::EEffect_KeyOff;
			break;

		default:
			CLog::Write("  *** warning: unsupported effect '%x' used\n", _rNote.m_Effect);
			_rNote.m_Effect = -1;
	}
}

// ----------------------------------------------------------------
// Name:		ConvertDeltaToPCM
// Description: None
// ----------------------------------------------------------------
static void ConvertDeltaToPCM(CModule::CSample *_pSample)
{
	int16 PCM = 0;

	for (int i = 0; i < _pSample->m_Data.Length(); i++)
	{
		PCM += _pSample->m_Data[i];
		_pSample->m_Data[i] = PCM;
	}
}

// ----------------------------------------------------------------
// Name:		ComputeEnvelopeTable
// Description: None
// ----------------------------------------------------------------
static TStaticVector<uint8> ComputeEnvelopeTable(int _NumPoints, NMath::TVector2<uint16> _aPoints[12])
{
	TStaticVector<uint8> Table;

	int Length = -1;

	// Find x max
	for (int i = 0; i < _NumPoints; i++)
	{
		if (_aPoints[i].x > Length)
			Length = _aPoints[i].x;
	}

	Table.SetLength(Length);

	// Interpolate y
	int Point0 = -1, Point1, DeltaX;

	for (int i = 0; i < Length; i++)
	{
		Point1 = Min(Point0 + 1, _NumPoints - 1);

		if (i >= _aPoints[Point1].x)
		{
			if (++Point0 == _NumPoints - 1)
				break;

			Point1 = Min(Point0 + 1, _NumPoints - 1);
			DeltaX = _aPoints[Point1].x - _aPoints[Point0].x;

			Assert(DeltaX != 0);
		}

		fp32 Weight = fp32(i - _aPoints[Point0].x) / DeltaX;

		Table[i] = NMath::Lerp(_aPoints[Point0].y, _aPoints[Point1].y, Weight);
	}
	
	return Table;
}

// ----------------------------------------------------------------
// Name:		LoadInstrument
// Description: None
// ----------------------------------------------------------------
static bool LoadInstrument(NFoo::CInputStream &_rStream, CModule::CInstrument &_rInstrument)
{
	uint32	InstrumentSize;
	int8	InstrumentName[23] = { 0 };
	int16	NumSamples = 0;

	uint32 StreamSampleOffset = _rStream.GetPosition();
	_rStream.ReadLE(InstrumentSize);
	_rStream.Read(InstrumentName, 22);
	_rStream.Seek(1, NFoo::CInputStream::ESeekCurrent);
	_rStream.ReadLE(NumSamples);
	
	StreamSampleOffset += InstrumentSize;

//	CLog::Write("Loading Instrument...\n  Name: '%s'\n  Num Samples: %i\n", InstrumentName, NumSamples);

	if (NumSamples > 0)
	{
		_rInstrument.m_Samples.SetLength(NumSamples, 0x0);

		uint32 SampleHeaderSize;
		uint8  NumVolEnvelopePoints, NumPanEnvelopePoints;
		NMath::TVector2<uint16> VolEnvelopePoints[12], PanEnvelopePoints[12];

		_rStream.ReadLE(SampleHeaderSize);
		_rStream.Read(_rInstrument.m_SampleTable, 96);
		_rStream.Read(VolEnvelopePoints, 48);
		_rStream.Read(PanEnvelopePoints, 48);
		_rStream.ReadLE(NumVolEnvelopePoints);
		_rStream.ReadLE(NumPanEnvelopePoints);
		_rStream.ReadLE(_rInstrument.m_VolSustainPoint);
		_rStream.ReadLE(_rInstrument.m_VolLoopStart);
		_rStream.ReadLE(_rInstrument.m_VolLoopEnd);
		_rStream.ReadLE(_rInstrument.m_PanSustainPoint);
		_rStream.ReadLE(_rInstrument.m_PanLoopStart);
		_rStream.ReadLE(_rInstrument.m_PanLoopEnd);
		_rStream.ReadLE(_rInstrument.m_VolEnvelopeType);
		_rStream.ReadLE(_rInstrument.m_PanEnvelopeType);
		_rStream.ReadLE(_rInstrument.m_VibType);
		_rStream.ReadLE(_rInstrument.m_VibSweep);
		_rStream.ReadLE(_rInstrument.m_VibDepth);
		_rStream.ReadLE(_rInstrument.m_VibRate);
		_rStream.ReadLE(_rInstrument.m_VolumeFadeOut);
		_rStream.Seek(2, NFoo::CInputStream::ESeekCurrent);

		// Volume Envelope
		if (_rInstrument.m_VolEnvelopeType && NumVolEnvelopePoints >= 2)
		{
			_rInstrument.m_VolEnvelopeTable = ComputeEnvelopeTable(NumVolEnvelopePoints, VolEnvelopePoints);
			_rInstrument.m_VolSustainPoint = VolEnvelopePoints[_rInstrument.m_VolSustainPoint].x;
			_rInstrument.m_VolLoopStart = VolEnvelopePoints[_rInstrument.m_VolLoopStart].x;
			_rInstrument.m_VolLoopEnd = VolEnvelopePoints[_rInstrument.m_VolLoopEnd].x;
		}
		else
			_rInstrument.m_VolEnvelopeType = 0;

		// Panning Envelope
		if (NumPanEnvelopePoints >= 2)
		{
			_rInstrument.m_PanEnvelopeTable = ComputeEnvelopeTable(NumPanEnvelopePoints, PanEnvelopePoints);
			_rInstrument.m_PanSustainPoint = PanEnvelopePoints[_rInstrument.m_PanSustainPoint].x;
			_rInstrument.m_PanLoopStart = PanEnvelopePoints[_rInstrument.m_PanLoopStart].x;
			_rInstrument.m_PanLoopEnd = PanEnvelopePoints[_rInstrument.m_PanLoopEnd].x;
		}
		else
			_rInstrument.m_PanEnvelopeType = 0;

		// Samples
		TStaticVector<SXMSample> XMSamples(NumSamples);

		_rStream.Seek(StreamSampleOffset);

		for (int j = 0; j < NumSamples; j++)
		{
			int8 SampleName[23] = { 0 };

			_rStream.ReadLE(XMSamples[j].m_DataLength);
			_rStream.ReadLE(XMSamples[j].m_LoopStart);
			_rStream.ReadLE(XMSamples[j].m_LoopLength);
			_rStream.ReadLE(XMSamples[j].m_Volume);
			_rStream.ReadLE(XMSamples[j].m_FineTune);
			_rStream.ReadLE(XMSamples[j].m_Flags);
			_rStream.ReadLE(XMSamples[j].m_Panning);
			_rStream.ReadLE(XMSamples[j].m_RelativeNote);
			_rStream.Seek(1, NFoo::CInputStream::ESeekCurrent);
			_rStream.Read(SampleName, 22);

			if (XMSamples[j].m_DataLength > 1024*1024)
				return false;

			if (XMSamples[j].m_DataLength > 0)
			{
				CModule::CSample *pSample = _rInstrument.m_Samples[j] = new CModule::CSample;

				pSample->m_LoopStart = XMSamples[j].m_LoopStart;
				pSample->m_LoopEnd = XMSamples[j].m_LoopStart + XMSamples[j].m_LoopLength - 1;
				pSample->m_FineTune = XMSamples[j].m_FineTune;
				pSample->m_Volume = XMSamples[j].m_Volume;
				pSample->m_Panning = Clamp((XMSamples[j].m_Panning >> 1) - 64, -64, 64);
				pSample->m_RelativeNote = XMSamples[j].m_RelativeNote;

				// Looping
				if (XMSamples[j].m_Flags & 1)
					pSample->m_PlayMode = ISoundServer::EPlayMode_Loop;
				else if (XMSamples[j].m_Flags & 2)
					pSample->m_PlayMode = ISoundServer::EPlayMode_PingPong;
				else
					pSample->m_PlayMode = ISoundServer::EPlayMode_Normal;
			}
		}

		// Sample Data
		for (int j = 0; j < NumSamples; j++)
		{
			if (XMSamples[j].m_DataLength > 0)
			{
				int Bits = XMSamples[j].m_Flags & 16 ? 16 : 8;
				int Bytes = XMSamples[j].m_DataLength;

				CModule::CSample *pSample = _rInstrument.m_Samples[j];

				if (Bits == 8)
				{
					int8 *pBuff = new int8 [Bytes]; // FIXME: avoid this

					_rStream.Read(pBuff, Bytes);
					pSample->m_Data.SetLength(Bytes);

					for (int k = 0; k < Bytes; k++)
						pSample->m_Data[k] = pBuff[k] << 8;

					SafeArrayDelete(pBuff);
				}
				else
				{
					pSample->m_Data.SetLength(Bytes >> 1);
					_rStream.Read(pSample->m_Data.LinearAddress(), Bytes);

					// Fix loop points in 16 bit
					pSample->m_LoopStart >>= 1;
					pSample->m_LoopEnd >>= 1;
				}

				// Convert delta values
				ConvertDeltaToPCM(pSample);

				// Sanity check
				if (pSample->m_PlayMode != ISoundServer::EPlayMode_Normal)
				{
					if (pSample->m_LoopEnd <= pSample->m_LoopStart)
					{
						pSample->m_PlayMode = ISoundServer::EPlayMode_Normal;
						CLog::Write("*** warning: invalid loop\n");
					}

					if (pSample->m_LoopEnd >= pSample->m_Data.Length())
						CLog::Write("*** warning: 'loop end' out of range\n");
				}

				// Reduce clicking (?)
				if (pSample->m_PlayMode == ISoundServer::EPlayMode_Loop)
					pSample->m_Data[pSample->m_LoopEnd] = pSample->m_Data[pSample->m_LoopStart];
				else if (pSample->m_PlayMode == ISoundServer::EPlayMode_PingPong)
					pSample->m_Data[pSample->m_LoopEnd] = pSample->m_Data[pSample->m_LoopEnd - 1];
			}
		}
	}
	else
	{
		_rStream.Seek(StreamSampleOffset);
	}
	
	return true;
}

// ----------------------------------------------------------------
// Name:		LoadXM
// Description: None
// ----------------------------------------------------------------
bool CModule::LoadXM(NFoo::CInputStream &_rStream)
{
	if (_rStream.IsReady() == false)
		return false;
	
	// ID Text
	int8 ID[18] = { 0 };
	_rStream.Read(ID, 17);

	if (NFoo::StringCompare(ID, "Extended Module: ", 17))
		return false;

	// Song Name
	int8 Name[21] = { 0 };
	_rStream.Read(Name, 20);
	m_Name = Name;

	CLog::Write("Module Name: %s\n", Name);

	// Dummy
	uint8 Dummy;
	_rStream.ReadLE(Dummy);
	
	if (Dummy != 0x1A)
		return false;

	_rStream.Seek(60);
	
	// Header
	uint32 MainHeaderSize;
	uint16 SongLength, RestartPosition;
	uint16 NumChannels, NumPatterns, NumInstruments;
	uint16 Flags, Speed, BPM;
	
	_rStream.ReadLE(MainHeaderSize);
	_rStream.ReadLE(SongLength);
	_rStream.ReadLE(RestartPosition);
	_rStream.ReadLE(NumChannels);
	_rStream.ReadLE(NumPatterns);
	_rStream.ReadLE(NumInstruments);
	_rStream.ReadLE(Flags);
	_rStream.ReadLE(Speed);
	_rStream.ReadLE(BPM);

	if (!(Flags & 1))
		return false;

	CLog::Write("Channels: %i\n", NumChannels);
	CLog::Write("Speed: %i\n", Speed);
	CLog::Write("BPM: %i\n", BPM);

	m_InitialSpeed = Speed;
	m_InitialBPM = BPM;
	m_SongLength = SongLength;

	// Allocate Channels
	AllocateChannels(NumChannels);

	// Pattern Order
	m_PatternOrders.SetLength(256);
	_rStream.Read(m_PatternOrders.LinearAddress(), 256);

	int NumRealPatterns = 0;

	for (int i = 0; i < SongLength; i++)
	{
		if (m_PatternOrders[i] > NumRealPatterns)
			NumRealPatterns = m_PatternOrders[i];
	}

	// Patterns
	_rStream.Seek(60 + MainHeaderSize);
	m_Patterns.SetLength(NumPatterns);

	int l = 10000;

	for (int i = 0; i < NumPatterns; i++)
	{
		uint32 PatternHeaderSize;
		uint16 PatternLength;
		uint16 PatternDataSize;

		_rStream.ReadLE(PatternHeaderSize);
		_rStream.Seek(1, NFoo::CInputStream::ESeekCurrent);
		_rStream.ReadLE(PatternLength);
		_rStream.ReadLE(PatternDataSize);

		if (PatternLength > 256)
			return false;

		m_Patterns[i].m_Length = PatternLength;
		m_Patterns[i].m_Notes.SetLength(PatternLength * NumChannels);

		if (PatternDataSize > 0)
		{
			for (int j = 0; j < m_Patterns[i].m_Notes.Length(); j++)
			{
				uint8 Data;
				CNote &rNote = m_Patterns[i].m_Notes[j];

				int Note		= -1;
				int Instrument	= -1;
				int Volume		= 0;
				int Effect		= 0;
				int EffectParam = 0;

				_rStream.ReadLE(Data);

				if (Data & 0x80)
				{
					if (Data & 1)
						Note = _rStream.ReadLE<uint8>() - 1;
					if (Data & 2)
						Instrument = _rStream.ReadLE<uint8>() - 1;
					if (Data & 4)
						Volume = _rStream.ReadLE<uint8>();
					if (Data & 8)
						Effect = _rStream.ReadLE<uint8>();
					if (Data & 16)
						EffectParam = _rStream.ReadLE<uint8>();
				}
				else
				{
					Note = Data - 1;
					Instrument = _rStream.ReadLE<uint8>() - 1;
					Volume = _rStream.ReadLE<uint8>();
					Effect = _rStream.ReadLE<uint8>();
					EffectParam = _rStream.ReadLE<uint8>();
				}

				// Key Off
				if (Note == 96)
					Note = ENote_KeyOff;

				if (Instrument > 0x80)
					Instrument = -1;

				rNote.m_Note = Note;
				rNote.m_iInstrument = Instrument;
				rNote.m_Volume = Volume;
				rNote.m_Effect = Effect;
				rNote.m_EffectParam = EffectParam;
				
				ConvertXMEffectToInternal(rNote);
			}
		}
	}

	// Instruments
	m_Instruments.SetLength(NumInstruments);

	for (int i = 0; i < NumInstruments; i++)
		if (!LoadInstrument(_rStream, m_Instruments[i]))
			return false;

	/*
	int i = 3;
	int s = 0;

	if (m_Instruments[i].m_Samples.Length() > s && m_Instruments[i].m_Samples[s])
	{
		CSoundSource Sound;
		Sound.m_DataLength = m_Instruments[i].m_Samples[s]->m_Data.Length();
		Sound.m_pData = m_Instruments[i].m_Samples[s]->m_Data.LinearAddress();
		Sound.m_Frequency = 20000;
		Sound.m_LoopStart = m_Instruments[i].m_Samples[s]->m_LoopStart;
		Sound.m_LoopEnd = m_Instruments[i].m_Samples[s]->m_LoopEnd;
		Sound.m_PlayMode = m_Instruments[i].m_Samples[s]->m_PlayMode;

		ISoundServer::Instance().TriggSound(Sound);
	}
	*/

	m_PeriodType = EPeriodType_Linear;

	m_Loaded = true;
	m_Playing = false;

	return true;
}

