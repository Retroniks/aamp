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
	
	// ID text
	char ID[18] = { 0 };
	_rStream.Read(ID, 17);

	if (NFoo::StringCompare(ID, "Extended Module: ", 17))
		return false;

	// Song name
	char Name[21] = { 0 };
	_rStream.Read(Name, 20);
	m_Name = Name;

	CLog::Write("Module Name: %s\n", Name);

	// Dummy
	uint8 Dummy;
	_rStream.Read(&Dummy, 1);
	
	if (Dummy != 0x1A)
		return false;
	
	// Tracker name
	char TrackerName[21] = { 0 };
	_rStream.Read(TrackerName, 20);
	
	CLog::Write("Tracker Name: %s\n", TrackerName);

	// Version
	uint16 Version;
	_rStream.ReadLE(Version);
	
	CLog::Write("%x\n", Version);
	
	// Header
	uint32 HeaderSize;
	uint16 SongLength, RestartPosition;
	uint16 NumChannels, NumPatterns, NumInstruments;
	uint16 Flags, Speed, BPM;
	
	_rStream.ReadLE(HeaderSize);
	_rStream.ReadLE(SongLength);
	_rStream.ReadLE(RestartPosition);
	_rStream.ReadLE(NumChannels);
	_rStream.ReadLE(NumPatterns);
	_rStream.ReadLE(NumInstruments);
	_rStream.ReadLE(Flags);
	_rStream.ReadLE(Speed);
	_rStream.ReadLE(BPM);

	return true;
}
