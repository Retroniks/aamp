// ----------------------------------------------------------------
// File: memorysample.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <cstdio>
#include <foo/base/memory.h>
#include <framework/utils/vorbis/vorbisfile.h>
#include <framework/sound/softmixer/mixer.h>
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
	m_pChannel = 0x0;
	m_DataLength = 0;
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
void CMemorySample::EnableLooping(int32 _Start, int32 _End)
{
	if (_Start == -1)
	{
		m_SoundSource.m_LoopStart = 0;
		m_SoundSource.m_LoopEnd = m_DataLength;
	}
	else
	{
		m_SoundSource.m_LoopStart = _Start;
		m_SoundSource.m_LoopEnd = _End;
	}

	m_SoundSource.m_PlayMode = ISoundServer::EPlayMode_Loop;
}

// ----------------------------------------------------------------
// Name:		Play
// Description: None
// ----------------------------------------------------------------
void CMemorySample::Play(uint8 _Volume, int8 _Pan)
{
	if (m_DataLength == 0)
		return;

	m_SoundSource.m_pData[0] = m_pData[0];
	m_SoundSource.m_pData[1] = m_pData[1];
	m_SoundSource.m_DataLength = m_DataLength;
	m_SoundSource.m_Volume = _Volume;
	m_SoundSource.m_Pan = _Pan;

	m_pChannel = ISoundServer::Instance().TriggSound(m_SoundSource);
	m_pChannel->Enable();
}

// ----------------------------------------------------------------
// Name:		LoadWAV
// Description: None
// ----------------------------------------------------------------
bool CMemorySample::LoadWAV(NFoo::CInputStream &_rStream)
{
	if (!_rStream.IsReady())
		return false;

	SWavHeader Header;
	ReadWavHeader(_rStream, Header);

	m_DataLength = Header.DataLength / Header.Channels;

	if (Header.Channels == 1)
	{
		m_SoundSource.m_Stereo = false;
		m_pData[0] = new int16 [m_DataLength + 1];
	}
	else if (Header.Channels == 2)
	{
		m_SoundSource.m_Stereo = true;
		m_pData[0] = new int16 [m_DataLength + 1];
		m_pData[1] = new int16 [m_DataLength + 1];
	}
	else
		return false;

	m_SoundSource.m_Frequency = Header.SamplesPerSec;

	// Read Data
	if (Header.FmtSpecific == 8)
	{
		// 8-bit data
		uint8 *pData = new uint8 [Header.DataLength];
		_rStream.Read(pData, Header.DataLength);

		if (m_SoundSource.m_Stereo)
		{
			for (int i = 0; i < Header.DataLength; i += 2)
			{
				m_pData[0][i] = (pData[i] - 128) << 8;
				m_pData[1][i + 1] = (pData[i + 1] - 128) << 8;
			}
		}
		else
		{
			for (int i = 0; i < Header.DataLength; i++)
				m_pData[0][i] = (pData[i] - 128) << 8;
		}

		SafeArrayDelete(pData);
	}
	else if (Header.FmtSpecific == 16)
	{
		// 16-bit data
		int16 *pData = new int16 [Header.DataLength];
		_rStream.Read(pData, Header.DataLength);

		if (m_SoundSource.m_Stereo)
		{
			for (int i = 0; i < Header.DataLength; i += 2)
			{
				m_pData[0][i >> 1] = pData[i];
				m_pData[1][i >> 1] = pData[i + 1];
			}
		}
		else
		{
			NFoo::MemoryCopy(m_pData[0], pData, Header.DataLength * 2);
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
bool CMemorySample::LoadOGG(const int8 *_pFilename)
{
    FILE *pFile = fopen(_pFilename, "rb");

	if (!pFile)
        return false;

	OggVorbis_File vf;
    int current_section = 0;
   
    if (ov_open(pFile, &vf, NULL, 0) < 0)
		return false;

	// Info
	vorbis_info *pInfo = ov_info(&vf, -1);

	m_DataLength = ov_pcm_total(&vf, -1);
	
	int32 NumSamples = m_DataLength  * pInfo->channels;
	int32 NumBytes = NumSamples * 2; // 16 bit

	m_SoundSource.m_Frequency = pInfo->rate;

	if (pInfo->channels == 1)
	{
		m_SoundSource.m_Stereo = false;
		m_pData[0] = new int16 [m_DataLength + 1];
	}
	else if (pInfo->channels == 2)
	{
		m_SoundSource.m_Stereo = true;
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

	if (m_SoundSource.m_Stereo)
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
