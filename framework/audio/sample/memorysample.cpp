// ----------------------------------------------------------------
// File: memorysample.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <cstdio>
#include <foo/base/memory.h>
#include <framework/utils/vorbis/vorbisfile.h>
#include <framework/audio/mixer/mixer.h>
#include "sample.h"
#include "wav.h"

using namespace NFramework;

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CMemorySample::CMemorySample()
{
	m_pData[0] = 0x0;
	m_pData[1] = 0x0;
	m_DataLength = 0;
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CMemorySample::~CMemorySample()
{
	SafeArrayDelete(m_pData[0]);
	SafeArrayDelete(m_pData[1]);
}

// ----------------------------------------------------------------
// Name:		DoPadding
// Description: None
// ----------------------------------------------------------------
void CMemorySample::DoPadding()
{
	if (m_pData[0])
		m_pData[0][m_DataLength] = m_pData[0][m_DataLength - 1];

	if (m_pData[1])
		m_pData[1][m_DataLength] = m_pData[1][m_DataLength - 1];
}

// ----------------------------------------------------------------
// Name:		EnableLooping
// Description: None
// ----------------------------------------------------------------
void CMemorySample::EnableLooping(int32 Start, int32 End)
{
	/*
	if (Start == -1)
	{
		m_Sound.m_LoopStart = 0;
		m_Sound.m_LoopEnd = m_DataLength;
	}
	else
	{
		m_Sound.m_LoopStart = Start;
		m_Sound.m_LoopEnd = End;
	}

	m_Sound.m_PlayMode = CMixerVoice::EPlayMode_Loop;
	*/
}

// ----------------------------------------------------------------
// Name:		Play
// Description: None
// ----------------------------------------------------------------
void CMemorySample::Play(CMixerChunk *pMixerChunk, int Channel, uint8 Volume, int8 Pan)
{
	if (m_DataLength == 0)
		return;

	if (Channel < 0)
		Channel = pMixerChunk->GetFreeVoice();

	CMixerVoice &rVoice = pMixerChunk->GetVoice(Channel);

	rVoice.Disable();
	rVoice.SetData(m_pData[0], m_pData[1], m_DataLength);
	rVoice.SetSampleRate(m_SampleRate);
	rVoice.SetVolume(Volume);
	rVoice.SetPan(Pan);
	rVoice.SetPlayMode(CMixerVoice::EPlayMode_Normal);
	rVoice.ResetPosition();
	rVoice.Enable();
}

// ----------------------------------------------------------------
// Name:		LoadWAV
// Description: None
// ----------------------------------------------------------------
bool CMemorySample::LoadWAV(NFoo::CInputStream &rStream)
{
	if (!rStream.IsReady())
		return false;

	SWavHeader Header;
	if (!ReadWavHeader(rStream, Header))
		return false;

	m_DataLength = Header.DataLength * 8 / (Header.FmtSpecific * Header.Channels);

	if (Header.Channels == 1)
	{
		m_pData[0] = new int16 [m_DataLength + 1];
		m_pData[1] = 0x0;
	}
	else if (Header.Channels == 2)
	{
		m_pData[0] = new int16 [m_DataLength + 1];
		m_pData[1] = new int16 [m_DataLength + 1];
	}
	else
		return false;

	m_SampleRate = Header.SamplesPerSec;

	// Read Data
	if (Header.FmtSpecific == 8)
	{
		// 8-bit data
		uint8 *pData = new uint8 [Header.DataLength];
		rStream.Read(pData, Header.DataLength);

		if (m_pData[1]) // If Stereo
		{
			for (int i = 0; i < m_DataLength; i++)
			{
				m_pData[0][i] = (pData[2*i] - 0x80) << 8;
				m_pData[1][i] = (pData[2*i + 1] - 0x80) << 8;
			}
		}
		else
		{
			for (int i = 0; i < Header.DataLength; i++)
				m_pData[0][i] = (pData[i] - 0x80) << 8;
		}

		SafeArrayDelete(pData);
	}
	else if (Header.FmtSpecific == 16)
	{
		// 16-bit data
		int16 *pData = new int16 [Header.DataLength];
		rStream.Read(pData, Header.DataLength);

		if (m_pData[1]) // If Stereo
		{
			for (int i = 0; i < m_DataLength; i++)
			{
				m_pData[0][i] = pData[2*i];
				m_pData[1][i] = pData[2*i + 1];
			}
		}
		else
		{
			NFoo::MemoryCopy(m_pData[0], pData, Header.DataLength);
		}

		SafeArrayDelete(pData);
	}
	else
		return false;

	DoPadding();

	return true;
}

// ----------------------------------------------------------------
// Name:		LoadOGG
// Description: None
// ----------------------------------------------------------------
bool CMemorySample::LoadOGG(const int8 *pFilename)
{
    FILE *pFile = fopen(pFilename, "rb");

	if (!pFile)
        return false;

	OggVorbis_File vf;
    int current_section = 0;
   
    if (ov_open(pFile, &vf, NULL, 0) < 0)
		return false;

	// Info
	vorbis_info *pInfo = ov_info(&vf, -1);

	m_DataLength = ov_pcm_total(&vf, -1);
	
	int32 NumSamples = m_DataLength * pInfo->channels;
	int32 NumBytes = NumSamples * 2; // 16 bit

	m_SampleRate = pInfo->rate;

	if (pInfo->channels == 1)
	{
		m_pData[0] = new int16 [m_DataLength + 1];
	}
	else if (pInfo->channels == 2)
	{
		m_pData[0] = new int16 [m_DataLength + 1];
		m_pData[1] = new int16 [m_DataLength + 1];
	}
	else
		return false;

	// Data
	int16 *pTempData = new int16 [NumSamples];
	int8 *pDst = (int8*)pTempData;
    int32 BytesRemaining = NumBytes;
 
    while(1)
    {
		int Ret = ov_read(&vf, pDst, BytesRemaining, 0, 2, 1, &current_section); // little endian

		if (Ret == 0)
			break;
		else if (Ret < 0)
		{
			NFoo::DebugBreak();
			break;
		}
		else
		{
			BytesRemaining -= Ret;
			pDst += Ret;
		}
	}

	if (m_pData[1]) // If Stereo
	{
		for (int i = 0; i < NumSamples; i += 2)
		{
			m_pData[0][i >> 1] = pTempData[i];
			m_pData[1][i >> 1] = pTempData[i + 1];
		}
	}
	else
		NFoo::MemoryCopy(m_pData[0], pTempData, NumBytes);

	SafeArrayDelete(pTempData);

    ov_clear(&vf);
    fclose(pFile);

	DoPadding();

	return true;
}
