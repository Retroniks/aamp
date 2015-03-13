// ----------------------------------------------------------------
// File: streamsample.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

//#include <framework/utils/vorbis/vorbisfile.h>
#include <framework/audio/mixer/mixer.h>
#include "sample.h"
#include "wav.h"

// ----------------------------------------------------------------
// Function:	CStreamSample
// Description: N/A
// ----------------------------------------------------------------
CStreamSample::CStreamSample()
{
	m_pStream = nullptr;
	m_pData[0] = nullptr;
	m_pData[1] = nullptr;
	m_pTempBuffer = nullptr;
}

// ----------------------------------------------------------------
// Function:	~CStreamSample
// Description: N/A
// ----------------------------------------------------------------
CStreamSample::~CStreamSample()
{
	F_SAFEARRAYDELETE(m_pData[0]);
	F_SAFEARRAYDELETE(m_pData[1]);
	F_SAFEARRAYDELETE(m_pTempBuffer);
}

// ----------------------------------------------------------------
// Function:	Load
// Description: N/A
// ----------------------------------------------------------------
bool CStreamSample::Load(FInputStream& rStream)
{
	if (!rStream.IsReady())
		return false;

	F_SAFEARRAYDELETE(m_pData[0]);
	F_SAFEARRAYDELETE(m_pData[1]);
	F_SAFEARRAYDELETE(m_pTempBuffer);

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
// Function:	Play
// Description: N/A
// ----------------------------------------------------------------
void CStreamSample::Play(FVoicePool* pMixer, int Channel, uint8 Volume, int8 Pan)
{
	if (!m_pStream)
		return;

	if (Channel < 0)
		Channel = pMixer->GetFreeVoiceIndex();

	FVoice* pVoice = pMixer->GetVoice(Channel);

	pVoice->Disable();
	pVoice->SetData(m_pData[0], m_pData[1], EBufferSize);
	pVoice->SetSampleRate(m_SampleRate);
	pVoice->SetVolume(Volume);
	pVoice->SetPan(Pan);
	pVoice->SetPlayMode(FVoice::PLAYMODE_LOOP);
	pVoice->SetLoopParams(0, EBufferSize);
	pVoice->ResetPosition();

	m_BufferToFill = 1; // Second half

	FillFirstHalf();

	pVoice->Enable();
}

// ----------------------------------------------------------------
// Function:	FillFirstHalf
// Description: N/A
// ----------------------------------------------------------------
void CStreamSample::FillFirstHalf()
{
	if (m_pData[1]) // If Stereo
	{
		fint BytesRead = m_pStream->Read(m_pTempBuffer, m_BufferFillBytes);

		if (BytesRead < m_BufferFillBytes)
		{
			// End of sample. Fill with zeros and disable looping
			FMemory::Zero(m_pTempBuffer, m_BufferFillBytes);
			m_pVoice->SetPlayMode(FVoice::PLAYMODE_NORMAL);
		}

		for (int i = 0; i < EBufferSize / 2; i++)
		{
			m_pData[0][i] = m_pTempBuffer[2*i];
			m_pData[1][i] = m_pTempBuffer[2*i + 1];
		}
	}
	else
	{
		int8* pBuffer = (int8*)m_pData[0];

		int BytesRead = (int)m_pStream->Read(pBuffer, m_BufferFillBytes);

		if (BytesRead < m_BufferFillBytes)
		{
			// End of sample. Fill with zeros and disable looping
			FMemory::Zero(pBuffer + BytesRead, 2 * m_BufferFillBytes - BytesRead);
			m_pVoice->SetPlayMode(FVoice::PLAYMODE_NORMAL);
		}
	}
}

// ----------------------------------------------------------------
// Function:	FillSecondHalf
// Description: N/A
// ----------------------------------------------------------------
void CStreamSample::FillSecondHalf()
{
	if (m_pData[1]) // If Stereo
	{
		fint BytesRead = m_pStream->Read(m_pTempBuffer, m_BufferFillBytes);

		if (BytesRead < m_BufferFillBytes)
		{
			// End of sample. Fill with zeros and disable looping
			FMemory::Zero(m_pTempBuffer, m_BufferFillBytes);
			m_pVoice->SetPlayMode(FVoice::PLAYMODE_NORMAL);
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
		int8* pBuffer = (int8*)(m_pData[0] + EBufferSize / 2);

		int BytesRead = (int)m_pStream->Read(pBuffer, m_BufferFillBytes);

		if (BytesRead < m_BufferFillBytes)
		{
			// End of sample. Fill with zeros and disable looping
			FMemory::Zero(pBuffer + BytesRead, m_BufferFillBytes - BytesRead);
			m_pVoice->SetPlayMode(FVoice::PLAYMODE_NORMAL);
		}
	}
}

// ----------------------------------------------------------------
// Function:	Poll
// Description: N/A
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
