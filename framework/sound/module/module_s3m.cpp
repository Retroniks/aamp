// ----------------------------------------------------------------
// File: module_s3m.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifdef NO_S3M_SUPPORT_AT_THE_MOMENT

#include <foo/func/stream.h>
#include <framework/base/log.h>
#include <framework/sound/soundserver.h>
#include "module.h"

using namespace NFramework;

//
// S3M Format
//
class CS3MFormat : public CModuleFormat
{
public:
	bool	CanHandle(const NFoo::CMime &);
	bool	Load(NFoo::CInputStream &, CModule &);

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
bool CS3MFormat::CanHandle(const NFoo::CMime &_Mime)
{
	if (_Mime == ms_Mime)
		return true;

	return false;
}

// ----------------------------------------------------------------
// Name:		Load
// Description: None
// ----------------------------------------------------------------
bool CS3MFormat::Load(NFoo::CInputStream &_rStream, CModule &_rModule)
{
	return _rModule.LoadS3M(_rStream);
}

// ----------------------------------------------------------------
// Name:		LoadInstrument
// Description: None
// ----------------------------------------------------------------
static bool LoadInstrument(NFoo::CInputStream &_rStream, CModule::CInstrument &_rInstrument)
{
	uint8  MemSegHigh;
	uint16 MemSegLow;
	uint32 Length, LoopStart, LoopEnd;
	uint8  Volume, Pack, Flags;
	uint32 C4Freq, Identification;

	// Read
	_rStream.ReadLE(MemSegHigh);
	_rStream.ReadLE(MemSegLow);
	_rStream.ReadLE(Length);
	_rStream.ReadLE(LoopStart);
	_rStream.ReadLE(LoopEnd);
	_rStream.ReadLE(Volume);
	_rStream.ReadLE(Pack);
	_rStream.Seek(1, NFoo::CInputStream::ESeekCurrent);
	_rStream.ReadLE(Flags);
	_rStream.ReadLE(C4Freq);
	_rStream.Seek(12 + 28, NFoo::CInputStream::ESeekCurrent);
	_rStream.ReadLE(Identification);

	if (Identification != 0x53524353 || Pack != 0)
		return false;
    
	_rInstrument.m_Samples.SetLength(1, new CModule::CSample);
	CModule::CSample &rSample = *_rInstrument.m_Samples[0];

	// Assign
	rSample.m_Valid = true;
	rSample.m_FineTune = C4Freq;
	rSample.m_Volume = Volume;
	rSample.m_LoopStart = LoopStart;
	rSample.m_LoopEnd = LoopEnd;
	rSample.m_DataLength = Length;
	rSample.m_pData = new int16 [rSample.m_DataLength + 1];
	rSample.m_RelativeNote = 0;
	rSample.m_Pan = 128;

	// Looping
	if (Flags & 1)
		rSample.m_PlayMode = ISoundServer::EPlayMode_Normal;
	else
		rSample.m_PlayMode = ISoundServer::EPlayMode_Loop;

	// Sample Data
	_rStream.Seek((uint32(MemSegHigh) << 16 | MemSegLow) << 4);

	if (Flags & 2)
		NFoo::DebugBreak();

	if (Flags & 4)
	{
		// 16-bit
		uint16 Data;

		for (int i = 0; i < rSample.m_DataLength; i++)
		{
			_rStream.ReadLE(Data);
			rSample.m_pData[i] = Data - 0x8000;
		}
	}
	else
	{
		// 8-bit
		uint8 Data;

		for (int i = 0; i < rSample.m_DataLength; i++)
		{
			_rStream.Read(&Data, 1);
			rSample.m_pData[i] = ((int)Data - 128) << 8;
		}
	}

	return true;
}

// ----------------------------------------------------------------
// Name:		LoadPattern
// Description: None
// ----------------------------------------------------------------
static bool LoadPattern(NFoo::CInputStream &_rStream, CModule::CPattern &_rPattern, int _NumChannels)
{
	int Row = 0;
	uint8 Data;
	
	while (Row < 64)
	{
		_rStream.Read(&Data, 1);

		if (Data)
		{
			int Channel = Data & 31;
			CModule::CNote &rNote = _rPattern.m_Notes[Row * _NumChannels + Channel];

			if (Data & 32)
			{
				rNote.m_Note = _rStream.ReadLE<uint8>() - 1;
				rNote.m_iInstrument = _rStream.ReadLE<uint8>() - 1;
			}

			if (Data & 64)
			{
				rNote.m_ExtEffect = CModule::EExtEffect_SetVolume;
				rNote.m_ExtEffectParam = Clamp(_rStream.ReadLE<uint8>(), 0, 64);
			}

			if (Data & 128)
			{
				_rStream.ReadLE<uint8>();
				_rStream.ReadLE<uint8>();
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
bool CModule::LoadS3M(NFoo::CInputStream &_rStream)
{
	if (_rStream.IsReady() == false)
		return false;

	// Song Name
	_rStream.Seek(28);

	if (_rStream.ReadLE<uint16>() != 0x101A)
		return false;

	_rStream.Seek(0x20);

	uint16 NumOrders, NumInstruments, NumPatterns;
	uint16 Flags, CreatedWith, FileFormatInfo;

	_rStream.ReadLE(NumOrders);
	_rStream.ReadLE(NumInstruments);
	_rStream.ReadLE(NumPatterns);
	_rStream.ReadLE(Flags);
	_rStream.ReadLE(CreatedWith);
	_rStream.ReadLE(FileFormatInfo);

	if (_rStream.ReadLE<uint32>() != 0x4D524353) // 'S' 'C' 'R' 'M'
		return false;

	uint8 GlobalVolume, MasterVolume, InitialBPM, InitialSpeed;
	uint8 ChannelSettings[32];

	_rStream.ReadLE(GlobalVolume);
	_rStream.ReadLE(InitialSpeed);
	_rStream.ReadLE(InitialBPM);
	_rStream.ReadLE(MasterVolume);
	_rStream.Seek(0x40);
	_rStream.Read(ChannelSettings, 32);

	int NumChannels = 0;

	for (int i = 0; i < 32; i++)
	{
		if (ChannelSettings[i] < 128)
			NumChannels++;
		else if (ChannelSettings[i] >= 16 && ChannelSettings[i] <= 32) // Adlib shit, huh?
			return false;
	}

	AllocateChannels(NumChannels);

	// Assign variables
	m_InitialSpeed	= InitialSpeed;
	m_InitialBPM	= InitialBPM;
	m_GlobalVolume	= GlobalVolume;
    m_PatternOrders.SetLength(NumOrders);

	// Read Orders
	for (int i = 0; i < NumOrders; i++)
		_rStream.ReadLE(m_PatternOrders[i]);

	// Read Parapointers
	TStaticVector<uint16> InstrumentPointers;
	TStaticVector<uint16> PatternPointers;

	InstrumentPointers.SetLength(NumInstruments);
	PatternPointers.SetLength(NumPatterns);

	for (int i = 0; i < NumInstruments; i++)
		_rStream.ReadLE(InstrumentPointers[i]);

	for (int i = 0; i < NumPatterns; i++)
		_rStream.ReadLE(PatternPointers[i]);

	// Read Instruments
	m_Instruments.SetLength(NumInstruments);

	for (int i = 0; i < NumInstruments; i++)
	{
		// Seek
		_rStream.Seek(InstrumentPointers[i] * 16 + 13);

		LoadInstrument(_rStream, m_Instruments[i]);
	}

	// Read Patterns
	m_Patterns.SetLength(NumPatterns);

	for (int i = 0; i < NumPatterns; i++)
	{
		// Seek
		_rStream.Seek(PatternPointers[i] * 16 + 2);

		m_Patterns[i].m_Length = 64;
		m_Patterns[i].m_Notes.SetLength(64 * NumChannels);

		LoadPattern(_rStream, m_Patterns[i], NumChannels);
	}

	// Everythins seems fine...
	m_Mode = EMode_ScreamTracker;

	// Prepare module (remove invalid notes etc)
	Prepare();

	m_Loaded = true;
	m_Playing = false;

	return true;
}

#endif
