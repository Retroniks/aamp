// ----------------------------------------------------------------
// File: sample.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <foo/base/string.h>
#include <foo/base/memory.h>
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
	
	bool ReadWavHeader(NFoo::CInputStream &_rStream, SWavHeader &_rHeader)
	{
		_rStream.Read(_rHeader.aRiffID, 4);
		_rStream.ReadLE(_rHeader.RiffLength);
		_rStream.Read(_rHeader.aWaveID, 4);
		_rStream.Read(_rHeader.aFmtID, 4);
		_rStream.ReadLE(_rHeader.FmtLength);
		_rStream.ReadLE(_rHeader.FormatTag);
		_rStream.ReadLE(_rHeader.Channels);
		_rStream.ReadLE(_rHeader.SamplesPerSec);
		_rStream.ReadLE(_rHeader.AvgBytesPerSec);
		_rStream.ReadLE(_rHeader.BlockAlign);
		_rStream.ReadLE(_rHeader.FmtSpecific);
		_rStream.Read(_rHeader.aDataID, 4);
		_rStream.ReadLE(_rHeader.DataLength);
	
		if (NFoo::StringCompare(_rHeader.aRiffID, "RIFF", 4) ||
			NFoo::StringCompare(_rHeader.aWaveID, "WAVE", 4) ||
			NFoo::StringCompare(_rHeader.aDataID, "data", 4) ||
			!_rHeader.aDataID)
			return false;
		
		return true;
	}
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
ISample::ISample()
{
	m_pChannel = 0x0;
	m_SoundSource.m_Channel = -1;
	m_SoundSource.m_PlayMode = ISoundServer::EPlayMode_Normal;
}

// ----------------------------------------------------------------
// Name:		SetPan
// Description: None
// ----------------------------------------------------------------
void ISample::SetPan(int8 _Pan)
{
	m_pChannel->SetPan(_Pan);
}

/*** Memory Sample ***/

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
void CMemorySample::Play(uint8 _Volume, int8 _Pan)
{
	if (m_Data.Empty())
		return;

	m_SoundSource.m_pData = m_Data.LinearAddress();
	m_SoundSource.m_DataLength = m_Data.Length();
	m_SoundSource.m_Volume = _Volume;
	m_SoundSource.m_Pan = _Pan;

	m_pChannel = ISoundServer::Instance().TriggSound(m_SoundSource);
}

// ----------------------------------------------------------------
// Name:		Load
// Description: None
// ----------------------------------------------------------------
bool CMemorySample::Load(NFoo::CInputStream &_rStream)
{
	if (!_rStream.IsReady())
		return false;

	SWavHeader Header;
	ReadWavHeader(_rStream, Header);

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
			m_Data[i] = (pData[i] - 128) << 8;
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

/*** Stream Sample ***/

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CStreamSample::CStreamSample()
{
	m_pStream = 0x0;
	m_pData = new int16 [EBufferSize];
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CStreamSample::~CStreamSample()
{
	SafeArrayDelete(m_pData);
}

// ----------------------------------------------------------------
// Name:		Load
// Description: None
// ----------------------------------------------------------------
bool CStreamSample::Load(NFoo::CInputStream &_rStream)
{
	if (!_rStream.IsReady())
		return false;

	SWavHeader Header;

	if (!ReadWavHeader(_rStream, Header))
		return false;

	if (Header.Channels == 1)
		m_SoundSource.m_Stereo = false;
	else if (Header.Channels == 2)
		m_SoundSource.m_Stereo = true;
	else
		return false;
	
	if (Header.FmtSpecific != 16)
		return false;

	m_SoundSource.m_Frequency = Header.SamplesPerSec;
	m_pStream = &_rStream;
	m_BufferFillBytes = EBufferSize;

	return true;
}

// ----------------------------------------------------------------
// Name:		Play
// Description: None
// ----------------------------------------------------------------
void CStreamSample::Play(uint8 _Volume, int8 _Pan)
{
	if (!m_pStream)
		return;

	m_SoundSource.m_pData 		= m_pData;
	m_SoundSource.m_DataLength 	= EBufferSize;
	m_SoundSource.m_PlayMode 	= ISoundServer::EPlayMode_Loop;
	m_SoundSource.m_LoopStart 	= 0;
	m_SoundSource.m_LoopEnd 	= EBufferSize - 1;
	m_SoundSource.m_Volume 		= _Volume;
	m_SoundSource.m_Pan 		= _Pan;
	
	m_BufferToFill = 1; // Second half
	m_pStream->Read(m_pData, m_BufferFillBytes); // Fill first half of buffer

	m_pChannel = ISoundServer::Instance().TriggSound(m_SoundSource);
}

// ----------------------------------------------------------------
// Name:		Poll
// Description: None
// ----------------------------------------------------------------
void CStreamSample::Poll()
{
	if (!m_pStream)
		return;

	if (m_BufferToFill)
	{
		// Second half
		if (m_pChannel->GetDataPosition() < EBufferSize / 2)
		{
			int16 *pBuffer = m_pData + EBufferSize / 2;

			int BytesRead = m_pStream->Read(pBuffer, m_BufferFillBytes);

			if (BytesRead < m_BufferFillBytes)
			{
				// End of sample. Fill with zeros and disable looping
				NFoo::MemorySet(pBuffer + BytesRead / 2, 124, m_BufferFillBytes - BytesRead);
				m_pChannel->SetPlayMode(ISoundServer::EPlayMode_Normal);
			}

			m_BufferToFill ^= 1;
		}
	}
	else
	{
		// First half
        if (m_pChannel->GetDataPosition() >= EBufferSize / 2)
		{
			int16 *pBuffer = m_pData;

			int BytesRead = m_pStream->Read(pBuffer, m_BufferFillBytes);

			if (BytesRead < m_BufferFillBytes)
			{
				// End of sample. Fill with zeros and disable looping
				NFoo::MemorySet(pBuffer + BytesRead / 2, 0, 2 * m_BufferFillBytes - BytesRead);
				m_pChannel->SetPlayMode(ISoundServer::EPlayMode_Normal);
			}

			m_BufferToFill ^= 1;
		}
	}
}
