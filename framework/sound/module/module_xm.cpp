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

struct SXMSample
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

//
// XM Format
//
class CXMFormat : public CModuleFormat
{
public:
	bool	CanHandle(const NFoo::CMime &);
	bool	Load(NFoo::CInputStream &, CModule &, CModuleInfo *_pModuleInfo);

private:
	static NFoo::CMime ms_Mime;
};

NFoo::CMime CXMFormat::ms_Mime("module/xm");
MACRO_ADD_MIME_FILEEXT(xm, "xm", "module/xm");
MACRO_REGISTER_CLASS(CXMFormat, "moduleformat")

// ----------------------------------------------------------------
// Name:		CanHandle
// Description: None
// ----------------------------------------------------------------
bool CXMFormat::CanHandle(const NFoo::CMime &_Mime)
{
	if (_Mime == ms_Mime)
		return true;

	return false;
}

// ----------------------------------------------------------------
// Name:		Load
// Description: None
// ----------------------------------------------------------------
bool CXMFormat::Load(NFoo::CInputStream &_rStream, CModule &_rModule, CModuleInfo *_pModuleInfo)
{
	return _rModule.LoadXM(_rStream, _pModuleInfo);
}

// ----------------------------------------------------------------
// Name:		TranslateEffects
// Description: None
// ----------------------------------------------------------------
static void TranslateEffects(CModule::CNote &_rNote)
{
	if (_rNote.m_Effect == 0 && _rNote.m_EffectParam == 0)
		_rNote.m_Effect = -1;

	// Volume column
	uint8 VolumeColumn = _rNote.m_ExtEffect;

	if (VolumeColumn >= 0x10 && VolumeColumn <= 0x50)
	{
		_rNote.m_ExtEffect = CModule::EExtEffect_SetVolume;
		_rNote.m_ExtEffectParam = VolumeColumn - 0x10;
	}
	else
	{
		switch (VolumeColumn >> 4)
		{
			case 0x0:
				_rNote.m_ExtEffect = -1;
				_rNote.m_ExtEffectParam = 0;
				break;

			case 0x6:
				_rNote.m_ExtEffect = CModule::EExtEffect_VolumeSlideDown;
				_rNote.m_ExtEffectParam = VolumeColumn & 0xF;
				break;

			case 0x7:
				_rNote.m_ExtEffect = CModule::EExtEffect_VolumeSlideUp;
				_rNote.m_ExtEffectParam = VolumeColumn & 0xF;
				break;

			case 0x8:
				_rNote.m_ExtEffect = CModule::EExtEffect_FineVolumeSlideDown;
				_rNote.m_ExtEffectParam = VolumeColumn & 0xF;
				break;

			case 0x9:
				_rNote.m_ExtEffect = CModule::EExtEffect_FineVolumeSlideUp;
				_rNote.m_ExtEffectParam = VolumeColumn & 0xF;
				break;

			case 0xA:
				_rNote.m_ExtEffect = CModule::EExtEffect_SetVibratoSpeed;
				_rNote.m_ExtEffectParam = (VolumeColumn & 0xF);
				break;

			case 0xB:
				_rNote.m_ExtEffect = CModule::EExtEffect_Vibrato;
				_rNote.m_ExtEffectParam = (VolumeColumn & 0xF);
				break;

			case 0xC:
				_rNote.m_ExtEffect = CModule::EExtEffect_SetPan;
				_rNote.m_ExtEffectParam = (VolumeColumn & 0xF) * 255 / 0xF;
				break;

			case 0xD:
				_rNote.m_ExtEffect = CModule::EExtEffect_PanSlideLeft;
				_rNote.m_ExtEffectParam = VolumeColumn & 0xF;
				break;

			case 0xE:
				_rNote.m_ExtEffect = CModule::EExtEffect_PanSlideRight;
				_rNote.m_ExtEffectParam = VolumeColumn & 0xF;
				break;

			case 0xF:
				_rNote.m_ExtEffect = CModule::EExtEffect_PortaNote;
				_rNote.m_ExtEffectParam = (VolumeColumn & 0xF) << 4;
				break;

			default:
				CLog::Write("DEBUG: unknown volume column value '0x%x'\n", VolumeColumn);
		}
	}

	// Effect column
	switch (_rNote.m_Effect)
	{
		case -1:
			break;

		case 0x0:
			_rNote.m_Effect = CModule::EEffect_Arpeggio;
			break;

		case 0x1:
			if (_rNote.m_ExtEffect == CModule::EExtEffect_PortaNote)
				CLog::Write("DEBUG: illegal effect combination\n");

			_rNote.m_Effect = CModule::EEffect_PortaUp;
			break;

		case 0x2:
			if (_rNote.m_ExtEffect == CModule::EExtEffect_PortaNote)
				CLog::Write("DEBUG: illegal effect combination\n");

			_rNote.m_Effect = CModule::EEffect_PortaDown;
			break;

		case 0x3:
			if (_rNote.m_ExtEffect == CModule::EExtEffect_PortaNote)
				CLog::Write("DEBUG: illegal effect combination\n");

			_rNote.m_Effect = CModule::EEffect_PortaNote;
			break;

        case 0x4:
			_rNote.m_Effect = CModule::EEffect_Vibrato;
			break;

		case 0x5:
			if (_rNote.m_ExtEffect == CModule::EExtEffect_VolumeSlideDown ||
				_rNote.m_ExtEffect == CModule::EExtEffect_VolumeSlideUp)
				CLog::Write("DEBUG: illegal effect combination\n");

			_rNote.m_Effect = CModule::EEffect_VolumeSlide_PortaNote;
			break;

		case 0x6:
			if (_rNote.m_ExtEffect == CModule::EExtEffect_VolumeSlideDown ||
				_rNote.m_ExtEffect == CModule::EExtEffect_VolumeSlideUp)
				CLog::Write("DEBUG: illegal effect combination\n");

			_rNote.m_Effect = CModule::EEffect_VolumeSlide_Vibrato;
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
			if (_rNote.m_ExtEffect == CModule::EExtEffect_VolumeSlideDown ||
				_rNote.m_ExtEffect == CModule::EExtEffect_VolumeSlideUp)
				CLog::Write("DEBUG: illegal effect combination\n");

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
					_rNote.m_Effect = CModule::EEffect_FinePortaUp;
					break;

				case 0x2:
					_rNote.m_Effect = CModule::EEffect_FinePortaDown;
					break;

				case 0x5:
					_rNote.m_Effect = CModule::EEffect_SetFineTune;
					break;

				case 0x6:
					_rNote.m_Effect = CModule::EEffect_PatternRepeat;
					break;

				case 0x9:
					_rNote.m_Effect = CModule::EEffect_Retrig;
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
					if ((_rNote.m_EffectParam & 0xF) > 0)
						_rNote.m_Effect = CModule::EEffect_NoteDelay;
					else
						_rNote.m_Effect = -1;
					break;

				case 0xE:
					_rNote.m_Effect = CModule::EEffect_PatternDelay;
					break;

				default:
					CLog::Write("DEBUG: unsupported effect '0x%x:0x%x' used\n", _rNote.m_Effect, _rNote.EffectParam0());
					_rNote.m_Effect = -1;
			}

			_rNote.m_EffectParam &= 0xF;
			break;

		case 0xF:
			if (_rNote.m_EffectParam <= 0x1F)
			{
				if (_rNote.m_EffectParam > 0)
					_rNote.m_Effect = CModule::EEffect_SetSpeed;
				else
					_rNote.m_Effect = -1;
			}
			else
				_rNote.m_Effect = CModule::EEffect_SetTempo;
			break;

		case 0x10:
			_rNote.m_Effect = CModule::EEffect_SetGlobalVolume;
			break;

		case 0x11:
			_rNote.m_Effect = CModule::EEffect_GlobalVolumeSlide;
			break;

		case 0x14:
			_rNote.m_Effect = CModule::EEffect_KeyOff;
			break;

		case 0x15:
			_rNote.m_Effect = CModule::EEffect_SetEnvelopePosition;
			break;

		case 0x19:
			if (_rNote.m_ExtEffect == CModule::EExtEffect_SetPan ||
				_rNote.m_ExtEffect == CModule::EExtEffect_PanSlideLeft ||
				_rNote.m_ExtEffect == CModule::EExtEffect_PanSlideRight)
				CLog::Write("DEBUG: illegal effect combination\n");

			_rNote.m_Effect = CModule::EEffect_PanSlide;
			break;

		case 0x1B:
			_rNote.m_Effect = CModule::EEffect_MultiRetrig;
			break;

		case 0x21:
			switch (_rNote.EffectParam0())
			{
				case 0x1:
					_rNote.m_Effect = CModule::EEffect_ExtraFinePortaUp;
					break;

				case 0x2:
					_rNote.m_Effect = CModule::EEffect_ExtraFinePortaDown;
					break;
			}

			_rNote.m_EffectParam &= 0xF;
			break;

		default:
			CLog::Write("DEBUG: unsupported effect '0x%x' used\n", _rNote.m_Effect);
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

	for (int i = 0; i < _pSample->m_DataLength; i++)
	{
		PCM += _pSample->m_pData[i];
		_pSample->m_pData[i] = PCM;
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

	Table.SetLength(++Length);

	// Interpolate y
	int Point0 = -1, Point1, DeltaX;

	for (int i = 0; i < Length; i++)
	{
		Point1 = Min(Point0 + 1, _NumPoints - 1);

		if (i >= _aPoints[Point1].x)
		{
			if (++Point0 == _NumPoints - 1)
			{
				Table[i] = _aPoints[Point0].y;
				break;
			}

			Point1 = Min(Point0 + 1, _NumPoints - 1);
			DeltaX = _aPoints[Point1].x - _aPoints[Point0].x;

			if (DeltaX == 0)
				continue;
		}

		//fp32 Weight = fp32(i - _aPoints[Point0].x) / DeltaX;

		int y0 = _aPoints[Point0].y;
		int y1 = _aPoints[Point1].y;

		Table[i] = y0 + (y1 - y0) * (i - _aPoints[Point0].x) / DeltaX;//NMath::Lerp(_aPoints[Point0].y, _aPoints[Point1].y, Weight);
	}

	return Table;
}

// ----------------------------------------------------------------
// Name:		LoadPattern
// Description: None
// ----------------------------------------------------------------
static bool LoadPattern(NFoo::CInputStream &_rStream, CModule::CPattern &_rPattern, int _NumChannels)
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

	_rPattern.m_Length = PatternLength;
	_rPattern.m_Notes.SetLength(PatternLength * _NumChannels);

	if (PatternDataSize > 0)
	{
		for (int j = 0; j < _rPattern.m_Notes.Length(); j++)
		{
			uint8 Data;
			CModule::CNote &rNote = _rPattern.m_Notes[j];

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
		for (int i = 0; i < _rPattern.m_Notes.Length(); i++)
		{
			_rPattern.m_Notes[i].m_Note = -1;
			_rPattern.m_Notes[i].m_iInstrument = -1;
			_rPattern.m_Notes[i].m_Effect = -1;
		}
	}

	return true;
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

	if (NumSamples > 0)
	{
		uint32 SampleHeaderSize;
		uint8  NumVolEnvelopePoints, NumPanEnvelopePoints;
		NMath::TVector2<uint16> VolEnvelopePoints[12], PanEnvelopePoints[12];

		_rStream.ReadLE(SampleHeaderSize);
		_rStream.Read(_rInstrument.m_SampleTable, 96);
		_rStream.Read(VolEnvelopePoints, 48);
		_rStream.Read(PanEnvelopePoints, 48);
		_rStream.ReadLE(NumVolEnvelopePoints);
		_rStream.ReadLE(NumPanEnvelopePoints);
		_rInstrument.m_VolSustainPoint 	= _rStream.ReadLE<uint8>();
		_rInstrument.m_VolLoopStart 	= _rStream.ReadLE<uint8>();
		_rInstrument.m_VolLoopEnd 		= _rStream.ReadLE<uint8>();
		_rInstrument.m_PanSustainPoint 	= _rStream.ReadLE<uint8>();
		_rInstrument.m_PanLoopStart 	= _rStream.ReadLE<uint8>();
		_rInstrument.m_PanLoopEnd		= _rStream.ReadLE<uint8>();
		_rInstrument.m_VolEnvelopeType	= _rStream.ReadLE<uint8>();
		_rInstrument.m_PanEnvelopeType	= _rStream.ReadLE<uint8>();
		_rInstrument.m_VibType			= _rStream.ReadLE<uint8>();
		_rInstrument.m_VibSweep			= _rStream.ReadLE<uint8>();
		_rInstrument.m_VibDepth			= _rStream.ReadLE<uint8>();
		_rInstrument.m_VibRate			= _rStream.ReadLE<uint8>();
		_rInstrument.m_FadeOut			= _rStream.ReadLE<uint16>();
		_rInstrument.m_Valid = true;

		// Valid instrument?
		for (int i = 0; i < 96; i++)
		{
			if (_rInstrument.m_SampleTable[i] >= NumSamples)
			{
				_rInstrument.m_Valid = false;
				break;
			}
		}

		if (_rInstrument.m_VibType > 3)
		{
			CLog::Write("DEBUG: invalid instrument vibrato type\n");
			_rInstrument.m_VibType = 0;
		}

		// Volume Envelope
		if ((_rInstrument.m_VolEnvelopeType & CModule::EEnvelope_On) && NumVolEnvelopePoints >= 2)
		{
			if (NumVolEnvelopePoints > 12)
			{
				CLog::Write("Invalid .xm-file: Too many envelope points\n");
				//return false;
			}

			_rInstrument.m_VolEnvelopeTable = ComputeEnvelopeTable(NumVolEnvelopePoints, VolEnvelopePoints);
			_rInstrument.m_VolSustainPoint = VolEnvelopePoints[_rInstrument.m_VolSustainPoint].x;
			_rInstrument.m_VolLoopStart = VolEnvelopePoints[_rInstrument.m_VolLoopStart].x;
			_rInstrument.m_VolLoopEnd = VolEnvelopePoints[_rInstrument.m_VolLoopEnd].x;
		}
		else
			_rInstrument.m_VolEnvelopeType = 0;

		// Panning Envelope
		if ((_rInstrument.m_PanEnvelopeType & CModule::EEnvelope_On) && NumPanEnvelopePoints >= 2)
		{
			if (NumPanEnvelopePoints > 12)
			{
				CLog::Write("Invalid .xm-file: Too many envelope points\n");
				//return false;
			}

			_rInstrument.m_PanEnvelopeTable = ComputeEnvelopeTable(NumPanEnvelopePoints, PanEnvelopePoints);
			_rInstrument.m_PanSustainPoint = PanEnvelopePoints[_rInstrument.m_PanSustainPoint].x;
			_rInstrument.m_PanLoopStart = PanEnvelopePoints[_rInstrument.m_PanLoopStart].x;
			_rInstrument.m_PanLoopEnd = PanEnvelopePoints[_rInstrument.m_PanLoopEnd].x;
		}
		else
			_rInstrument.m_PanEnvelopeType = 0;

		// Load Samples
		TStaticVector<SXMSample> XMSamples(NumSamples);

		// Seek to sample data
		_rStream.Seek(StreamSampleOffset);

		// Allocate samples
		_rInstrument.m_Samples.SetLength(NumSamples, 0x0);

		for (int j = 0; j < NumSamples; j++)
		{
			_rStream.ReadLE(XMSamples[j].m_DataLength);
			_rStream.ReadLE(XMSamples[j].m_LoopStart);
			_rStream.ReadLE(XMSamples[j].m_LoopLength);
			_rStream.ReadLE(XMSamples[j].m_Volume);
			_rStream.ReadLE(XMSamples[j].m_FineTune);
			_rStream.ReadLE(XMSamples[j].m_Flags);
			_rStream.ReadLE(XMSamples[j].m_Pan);
			_rStream.ReadLE(XMSamples[j].m_RelativeNote);
			_rStream.Seek(23, NFoo::CInputStream::ESeekCurrent);

			CModule::CSample *pSample = _rInstrument.m_Samples[j] = new CModule::CSample;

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
					pSample->m_PlayMode = ISoundServer::EPlayMode_Loop;
				else if (XMSamples[j].m_Flags & 2)
					pSample->m_PlayMode = ISoundServer::EPlayMode_PingPong;
				else
					pSample->m_PlayMode = ISoundServer::EPlayMode_Normal;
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

				CModule::CSample *pSample = _rInstrument.m_Samples[j];

				if (Bits == 8)
				{
					pSample->m_DataLength = Bytes;
					pSample->m_pData = new int16 [pSample->m_DataLength + 1];

					int8 *pBuff = new int8 [Bytes]; // FIXME: avoid allocation
					_rStream.Read(pBuff, Bytes);

					for (int k = 0; k < Bytes; k++)
						pSample->m_pData[k] = int16(pBuff[k]) << 8;

					SafeArrayDelete(pBuff);
				}
				else
				{
					pSample->m_DataLength = Bytes >> 1;
					pSample->m_pData = new int16 [pSample->m_DataLength + 1];

					_rStream.Read(pSample->m_pData, Bytes);

					// Fix loop points in 16 bit
					pSample->m_LoopStart >>= 1;
					pSample->m_LoopEnd >>= 1;
				}

				// Convert delta values
				ConvertDeltaToPCM(pSample);

				// Sanity checks
				if (pSample->m_PlayMode != ISoundServer::EPlayMode_Normal)
				{
					if (pSample->m_LoopEnd <= pSample->m_LoopStart)
					{
						CLog::Write("DEBUG: invalid loop\n");
						pSample->m_PlayMode = ISoundServer::EPlayMode_Normal;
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
		_rInstrument.m_Valid = false;
		_rStream.Seek(StreamSampleOffset);
	}
	
	return true;
}

// ----------------------------------------------------------------
// Name:		LoadXM
// Description: None
// ----------------------------------------------------------------
bool CModule::LoadXM(NFoo::CInputStream &_rStream, CModuleInfo *_pModuleInfo)
{
	if (_rStream.IsReady() == false)
		return false;

	// ID Text
	int8 ID[18] = { 0 };
	_rStream.Read(ID, 17);

	if (NFoo::StringCompare(ID, "Extended Module: ", 17))
		return false;

	// Song Name
	if (_pModuleInfo)
	{
		int8 Name[21] = { 0 };

		_rStream.Read(Name, 20);

		_pModuleInfo->m_pType = "Fast Tracker II";
		_pModuleInfo->m_Name = Name;
	}
	else
		_rStream.Seek(20, NFoo::CInputStream::ESeekCurrent);

	if (_rStream.ReadLE<uint8>() != 0x1A)
		return false;

	// Header
	_rStream.Seek(60);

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

	if (_pModuleInfo)
	{
		_pModuleInfo->m_NumChannels = NumChannels;
		_pModuleInfo->m_NumInstruments = NumInstruments;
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
	_rStream.Read(Orders, 256);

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
	_rStream.Seek(60 + MainHeaderSize);
	m_Patterns.SetLength(Max(NumPatterns, NumRealPatterns));

	for (int i = 0; i < NumPatterns; i++)
	{
		if (!LoadPattern(_rStream, m_Patterns[i], NumChannels))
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
		if (!LoadInstrument(_rStream, m_Instruments[i]))
			return false;

	// Everythins seems fine...
	m_Mode = EMode_FastTracker;

	// Prepare module (remove invalid notes etc)
	Prepare();

	m_Ready = true;
	m_Playing = false;

	return true;
}
