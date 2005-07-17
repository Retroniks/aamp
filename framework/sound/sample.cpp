// ----------------------------------------------------------------
// File: sample.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <foo/base/string.h>
#include <foo/func/stream.h>
#include "soundserver.h"
#include "mixer.h"
#include "sample.h"

using namespace NFramework;

namespace
{
	struct SWavHeader
	{
		int8		aRiffID[4];
		int32		RiffLength;
		int8		aWaveID[4];
		int8		aFmtID[4];
		int32		FmtLength;
		int16   	FormatTag;
		int16		Channels;
		int32		SamplesPerSec;
		int32		AvgBytesPerSec;
		int16		BlockAlign;
		int16		FmtSpecific;
		int8		aDataID[4];
		uint32		DataLength;
	};
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CMemorySample::CMemorySample()
{
	m_pChannel = 0x0;
	m_SoundSource.m_Channel = -1;
	m_SoundSource.m_PlayMode = ISoundServer::EPlayMode_Normal;
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CMemorySample::~CMemorySample()
{
}

// ----------------------------------------------------------------
// Name:		Play
// Description: None
// ----------------------------------------------------------------
void CMemorySample::SetPanning(int8 _Panning)
{
	m_pChannel->m_Panning = _Panning;
}

// ----------------------------------------------------------------
// Name:		Play
// Description: None
// ----------------------------------------------------------------
void CMemorySample::Play(uint8 _Volume, int8 _Panning)
{
	if (m_Data.Empty())
		return;

	m_SoundSource.m_pData = m_Data.LinearAddress();
	m_SoundSource.m_DataLength = m_Data.Length();
	m_SoundSource.m_Volume = _Volume;
	m_SoundSource.m_Panning = _Panning;

	m_pChannel = ISoundServer::Instance().TriggSound(m_SoundSource);
}

// ----------------------------------------------------------------
// Name:		Load
// Description: None
// ----------------------------------------------------------------
bool CMemorySample::Load(NFoo::CInputStream &_rStream)
{
	SWavHeader Header;

	if (!_rStream.IsReady())
		return false;

	_rStream.Read(Header.aRiffID, 4);
	_rStream.ReadLE(Header.RiffLength);
	_rStream.Read(Header.aWaveID, 4);
	_rStream.Read(Header.aFmtID, 4);
	_rStream.ReadLE(Header.FmtLength);
	_rStream.ReadLE(Header.FormatTag);
	_rStream.ReadLE(Header.Channels);
	_rStream.ReadLE(Header.SamplesPerSec);
	_rStream.ReadLE(Header.AvgBytesPerSec);
	_rStream.ReadLE(Header.BlockAlign);
	_rStream.ReadLE(Header.FmtSpecific);
	_rStream.Read(Header.aDataID, 4);
	_rStream.ReadLE(Header.DataLength);

	if (NFoo::StringCompare(Header.aRiffID, "RIFF", 4) ||
		NFoo::StringCompare(Header.aWaveID, "WAVE", 4) ||
		NFoo::StringCompare(Header.aDataID, "data", 4))
		return false;

	if (Header.Channels == 1)
		m_SoundSource.m_Stereo = false;
	else if (Header.Channels == 2)
		m_SoundSource.m_Stereo = true;
	else
		return false;

	if (Header.FmtSpecific == 8)
	{
		m_SoundSource.m_Frequency = Header.SamplesPerSec;
		m_Data.SetLength(Header.DataLength);

		uint8 *pData = new uint8 [Header.DataLength];
		_rStream.Read(pData, Header.DataLength);

		for (int i = 0; i < Header.DataLength; i++)
			m_Data[i] = (pData[i] - 128) << 7;
	}
	else if (Header.FmtSpecific == 16)
	{
		m_SoundSource.m_Frequency = Header.SamplesPerSec;
		m_Data.SetLength(Header.DataLength);

		_rStream.Read(m_Data.LinearAddress(), Header.DataLength);

//		for (int i = 0; i < m_DataLength; i++)
//			_rStream.ReadLE(m_Data[i]);
	}
	else
		return false;

	return true;
}
