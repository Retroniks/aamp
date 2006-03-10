// ----------------------------------------------------------------
// File: streamsample.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <cstdio>
#include <foo/base/memory.h>
#include <framework/base/log.h>
#include <framework/utils/vorbis/vorbisfile.h>
#include <framework/sound/mixer/mixer.h>
#include "sample.h"
#include "wav.h"

using namespace NFramework;

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CStreamSample::CStreamSample()
{
	m_pStream = 0x0;
	m_pData[0] = 0x0;
	m_pData[1] = 0x0;
	m_pTempBuffer = 0x0;
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CStreamSample::~CStreamSample()
{
	SafeArrayDelete(m_pData[0]);
	SafeArrayDelete(m_pData[1]);
	SafeArrayDelete(m_pTempBuffer);
}

// ----------------------------------------------------------------
// Name:		Load
// Description: None
// ----------------------------------------------------------------
bool CStreamSample::Load(NFoo::CInputStream &rStream)
{
	if (!rStream.IsReady())
		return false;

	SafeArrayDelete(m_pData[0]);
	SafeArrayDelete(m_pData[1]);
	SafeArrayDelete(m_pTempBuffer);

	SWavHeader Header;

	if (!ReadWavHeader(rStream, Header))
		return false;

	if (Header.Channels == 1)
	{
		m_pData[0] = new int16 [EBufferSize + 1];
	}
	else if (Header.Channels == 2)
	{
		m_pData[0] = new int16 [EBufferSize + 1];
		m_pData[1] = new int16 [EBufferSize + 1];
		m_pTempBuffer = new int16 [EBufferSize];
	}
	else
		return false;
	
	m_SampleRate = Header.SamplesPerSec;
	m_pStream = &rStream;
	m_BufferFillBytes = EBufferSize / 2 * Header.Channels * Header.FmtSpecific / 8;

	return true;
}

// ----------------------------------------------------------------
// Name:		Play
// Description: None
// ----------------------------------------------------------------
void CStreamSample::Play(CAudioServer::CVoiceLump *pVoiceLump, int Channel, uint8 Volume, int8 Pan)
{
	if (!m_pStream)
		return;

	if (Channel < 0)
		Channel = pVoiceLump->GetFreeChannel();

	CMixerVoice &rVoice = pVoiceLump->m_Voices[Channel];

	rVoice.Disable();
	rVoice.SetData(m_pData[0], m_pData[1], EBufferSize);
	rVoice.SetSampleRate(m_SampleRate);
	rVoice.SetVolume(Volume);
	rVoice.SetPan(Pan);
	rVoice.SetPlayMode(CAudioServer::EPlayMode_Loop);
	rVoice.SetLoopStart(0);
	rVoice.SetLoopEnd(EBufferSize);
	rVoice.ResetPosition();

	m_BufferToFill = 1; // Second half

	FillFirstHalf();

	rVoice.Enable();
}

// ----------------------------------------------------------------
// Name:		FillFirstHalf
// Description: None
// ----------------------------------------------------------------
void CStreamSample::FillFirstHalf()
{
	if (m_pData[1]) // If Stereo
	{
		int BytesRead = m_pStream->Read(m_pTempBuffer, m_BufferFillBytes);

		if (BytesRead < m_BufferFillBytes)
		{
			// End of sample. Fill with zeros and disable looping
			NFoo::MemorySet(m_pTempBuffer, 0, m_BufferFillBytes);
			m_pVoice->SetPlayMode(CAudioServer::EPlayMode_Normal);
		}

		for (int i = 0; i < EBufferSize / 2; i++)
		{
			m_pData[0][i] = m_pTempBuffer[2*i];
			m_pData[1][i] = m_pTempBuffer[2*i + 1];
		}
	}
	else
	{
		int8 *pBuffer = (int8 *)m_pData[0];

		int BytesRead = m_pStream->Read(pBuffer, m_BufferFillBytes);

		if (BytesRead < m_BufferFillBytes)
		{
			// End of sample. Fill with zeros and disable looping
			NFoo::MemorySet(pBuffer + BytesRead, 0, 2 * m_BufferFillBytes - BytesRead);
			m_pVoice->SetPlayMode(CAudioServer::EPlayMode_Normal);
		}
	}
}

// ----------------------------------------------------------------
// Name:		FillSecondHalf
// Description: None
// ----------------------------------------------------------------
void CStreamSample::FillSecondHalf()
{
	if (m_pData[1]) // If Stereo
	{
		int BytesRead = m_pStream->Read(m_pTempBuffer, m_BufferFillBytes);

		if (BytesRead < m_BufferFillBytes)
		{
			// End of sample. Fill with zeros and disable looping
			NFoo::MemorySet(m_pTempBuffer, 0, m_BufferFillBytes);
			m_pVoice->SetPlayMode(CAudioServer::EPlayMode_Normal);
		}

		for (int i = 0; i < EBufferSize / 2; i++)
		{
			int32 iSample = EBufferSize / 2 + i;

			m_pData[0][iSample] = m_pTempBuffer[2*i];
			m_pData[1][iSample] = m_pTempBuffer[2*i + 1];
		}
	}
	else
	{
		int8 *pBuffer = (int8 *)(m_pData[0] + EBufferSize / 2);

		int BytesRead = m_pStream->Read(pBuffer, m_BufferFillBytes);

		if (BytesRead < m_BufferFillBytes)
		{
			// End of sample. Fill with zeros and disable looping
			NFoo::MemorySet(pBuffer + BytesRead, 0, m_BufferFillBytes - BytesRead);
			m_pVoice->SetPlayMode(CAudioServer::EPlayMode_Normal);
		}
	}
}

// ----------------------------------------------------------------
// Name:		Poll
// Description: None
// ----------------------------------------------------------------
void CStreamSample::Poll()
{
	if (!m_pStream || !m_pVoice->IsEnabled())
		return;

	if (m_BufferToFill)
	{
		// Second half
		if (m_pVoice->GetPosition() < EBufferSize / 2)
		{
			FillSecondHalf();
			m_BufferToFill ^= 1;
		}
	}
	else
	{
		// First half
        if (m_pVoice->GetPosition() >= EBufferSize / 2)
		{
			FillFirstHalf();
			m_BufferToFill ^= 1;
		}
	}
}
