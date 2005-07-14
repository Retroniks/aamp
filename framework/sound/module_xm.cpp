// ----------------------------------------------------------------
// File: module_xm.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <foo/base/string.h>
#include <foo/func/stream.h>
#include <framework/base/log.h>
#include "module.h"

using namespace NFramework;

extern uint16 PeriodTable[16][60];

// ----------------------------------------------------------------
// Name:		XMEffectToInternal
// Description: None
// ----------------------------------------------------------------
static void XMEffectToInternal(CModule::CNote &_rNote)
{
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

//		case 0x7:
//			_rNote.m_Effect = CModule::EEffect_Tremolo;
//			break;

		case 0x8:
			_rNote.m_Effect = CModule::EEffect_Pan;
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

		case 0xF:
			_rNote.m_Effect = CModule::EEffect_SetSpeed;
			break;

		case 0xE:
			switch (_rNote.EffectParam0())
			{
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

				case 0xE:
					_rNote.m_Effect = CModule::EEffect_PatternDelay;
					break;

				default:
					CLog::Write("  *** warning: unsupported effect '%x%x' used\n", _rNote.m_Effect, _rNote.EffectParam0());
			}

			_rNote.m_EffectParam &= 0xF;
			break;

		default:
			CLog::Write("  *** warning: unsupported effect '%x' used\n", _rNote.m_Effect);
	}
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

	uint32 PatternHeaderSize;
	uint16 PatternLength;
	uint16 PatternDataSize;

	for (int i = 0; i < NumPatterns; i++)
	{
		_rStream.ReadLE(PatternHeaderSize);
		_rStream.ReadLE<uint8>();
		_rStream.ReadLE(PatternLength);
		_rStream.ReadLE(PatternDataSize);

		m_Patterns[i].m_Length = PatternLength;
		m_Patterns[i].m_Notes.SetLength(PatternLength * NumChannels);

		if (PatternDataSize > 0)
		{
			for (int j = 0; j < m_Patterns[i].m_Notes.Length(); j++)
			{
				uint8 Data;
				CNote &rNote = m_Patterns[i].m_Notes[j];

				int Note = -1;
				int Instrument = -1;
				int Volume = 0;
				int Effect = -1;
				int EffectParam = 0;

				_rStream.ReadLE(Data);

				if (Data & 0x80)
				{
					if (Data & 1)
						Note = _rStream.ReadLE<uint8>();
					if (Data & 2)
						Instrument = _rStream.ReadLE<uint8>();
					if (Data & 4)
						Volume = _rStream.ReadLE<uint8>();
					if (Data & 8)
						Effect = _rStream.ReadLE<uint8>();
					if (Data & 16)
						EffectParam = _rStream.ReadLE<uint8>();
				}
				else
				{
					Note = Data;

					Instrument = _rStream.ReadLE<uint8>();
					Volume = _rStream.ReadLE<uint8>();
					Effect = _rStream.ReadLE<uint8>();
					EffectParam = _rStream.ReadLE<uint8>();
				}

				if (Instrument > 0x80)
					Instrument = 0;
			}
		}
	}

	// Instruments
	uint32 InstrumentSize;

	for (int i = 0; i < NumInstruments; i++)
	{
		int8 InstrumentName[23];
		uint16 NumSamples = 0;

		_rStream.ReadLE(InstrumentSize);
		_rStream.Read(InstrumentName, 23);
		_rStream.ReadLE(NumSamples);

		if (NumSamples > 0)
		{
			uint32 SampleHeaderSize;
			uint8  SampleNumbers[96];
			uint8  VolEnvelopePoints[48], PanEnvelopePoints[48];
			uint8  NumVolEnvelopePoints, NumPanEnvelopePoints;
			uint8  VolSubstainPoint, VolLoopStart, VolLoopEnd;
			uint8  PanSubstainPoint, PanLoopStart, PanLoopEnd;
			uint8  VolType, PanType;
			uint8  VibType, VibSweep, VibDepth, VibRate;
			uint16 VolFadeout;

			_rStream.ReadLE(SampleHeaderSize);
			_rStream.Read(SampleNumbers, 96);
			_rStream.Read(VolEnvelopePoints, 48);
			_rStream.Read(PanEnvelopePoints, 48);
			_rStream.ReadLE(NumVolEnvelopePoints);
			_rStream.ReadLE(NumPanEnvelopePoints);
			_rStream.ReadLE(VolSubstainPoint);
			_rStream.ReadLE(VolLoopStart);
			_rStream.ReadLE(VolLoopEnd);
			_rStream.ReadLE(PanSubstainPoint);
			_rStream.ReadLE(PanLoopStart);
			_rStream.ReadLE(PanLoopEnd);
			_rStream.ReadLE(VolType);
			_rStream.ReadLE(PanType);
			_rStream.ReadLE(VibType);
			_rStream.ReadLE(VibSweep);
			_rStream.ReadLE(VibDepth);
			_rStream.ReadLE(VibRate);
			_rStream.ReadLE(VolFadeout);
			_rStream.ReadLE<uint32>();

			for (int i = 0; i < NumSamples; i++)
			{
				uint32 Length;
				uint32 LoopStart;
				uint32 LoopLength;
				uint8  Volume;
				int8   FineTune;
				uint8  Type;
				uint8  Panning;
				int8   RelNote;
				int8   SampleName[23] = { 0 };

				_rStream.ReadLE(Length);
				_rStream.ReadLE(LoopStart);
				_rStream.ReadLE(LoopLength);
				_rStream.ReadLE(Volume);
				_rStream.ReadLE(FineTune);
				_rStream.ReadLE(Type);
				_rStream.ReadLE(Panning);
				_rStream.ReadLE(RelNote);
				_rStream.ReadLE<uint8>();
				_rStream.Read(SampleName, 22);


				_rStream.Seek(Length, NFoo::CInputStream::ESeekCurrent);
			}
		}
	}

	return true;
}
