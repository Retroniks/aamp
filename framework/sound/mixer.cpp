// ----------------------------------------------------------------
// File: mixer.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/log.h>
#include "soundserver.h"
#include "mixer.h"

using namespace NFramework;

const int FixedPointScale = 16;

//#define ENABLE_INTERPOLATION

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CMixerChannel::CMixerChannel()
{
	m_Enabled	= false;
	m_Reverse	= false;
	m_Volume	= 128;
	m_Panning	= 0;
	m_Position	= 0;
	m_LoopStart = 0;
	m_LoopEnd	= 0;
	m_PlayMode	= ISoundServer::EPlayMode_Normal;
}

// ----------------------------------------------------------------
// Name:		TriggSound
// Description: None
// ----------------------------------------------------------------
void CMixerChannel::TriggSound(const CSoundSource &_SoundSource)
{
	m_Position		= 0;
	m_pData			= _SoundSource.m_pData;
	m_DataLength	= _SoundSource.m_DataLength;
	m_Stereo		= _SoundSource.m_Stereo;
	m_Volume		= _SoundSource.m_Volume;
	m_Panning		= _SoundSource.m_Panning;
	m_PlayMode		= _SoundSource.m_PlayMode;
	m_LoopStart		= _SoundSource.m_LoopStart;
	m_LoopEnd		= _SoundSource.m_LoopEnd;

	SetFrequency(_SoundSource.m_Frequency);
	Enable();
}

// ----------------------------------------------------------------
// Name:		SetPosition
// Description: None
// ----------------------------------------------------------------
void CMixerChannel::SetPosition(uint32 _Position)
{
	m_Position = uint64(Min(_Position, m_DataLength)) << FixedPointScale;
}

// ----------------------------------------------------------------
// Name:		SetFrequency
// Description: None
// ----------------------------------------------------------------
void CMixerChannel::SetFrequency(uint32 _Frequency)
{
	uint32 SampleRate = ISoundServer::Instance().SoundFormat().m_SampleRate;
	m_Speed = (uint64(_Frequency) << FixedPointScale) / SampleRate; // FIXME: Fixed-point?

	if (m_Stereo)
		m_Speed <<= 1;
}

// ----------------------------------------------------------------
// Name:		GetLVolume
// Description: None
// ----------------------------------------------------------------
uint8 CMixerChannel::GetLVolume()
{
#ifdef FOO_MODE_DEBUG
	Assert(m_Panning >= -64 && m_Panning <= 64);
#endif

	if (m_Panning > 0)
		return m_Volume * (64 - m_Panning) >> 6;

	return m_Volume;
}

// ----------------------------------------------------------------
// Name:		GetRVolume
// Description: None
// ----------------------------------------------------------------
uint8 CMixerChannel::GetRVolume()
{
	if (m_Panning < 0)
		return m_Volume * (64 + m_Panning) >> 6;

	return m_Volume;
}

// ----------------------------------------------------------------
// Name:		GetNextMonoData
// Description: None
// ----------------------------------------------------------------
void CMixerChannel::GetNextMonoData(int16 &_rData)
{
#ifndef ENABLE_INTERPOLATION
	_rData = m_pData[m_Position >> FixedPointScale];
#else
	uint32 Position0 = m_Position >> FixedPointScale;
	uint32 Position1 = Min(Position0 + 1, m_DataLength - 1);

	uint32 Weight = m_Position & 0xFFFF;

	int32 Data0 = m_pData[Position0];
	int32 Data1 = m_pData[Position1];
	_rData = (Data0 * (0xFFFF - Weight) + Data1 * Weight) >> FixedPointScale;
#endif

	Advance();
}

// ----------------------------------------------------------------
// Name:		GetNextStereoData
// Description: None
// ----------------------------------------------------------------
void CMixerChannel::GetNextStereoData(int16 &_rL, int16 &_rR)
{
	int Position = (m_Position >> FixedPointScale);

	_rL = m_pData[Position];
	_rR = m_pData[Position + 1];

	Advance();
}

// ----------------------------------------------------------------
// Name:		Advance
// Description: None
// ----------------------------------------------------------------
void CMixerChannel::Advance()
{
	if (m_Reverse)
		m_Position -= m_Speed;
	else
		m_Position += m_Speed;

	if (m_PlayMode == ISoundServer::EPlayMode_Normal)
	{
		uint64 End = uint64(m_DataLength) << FixedPointScale;

		if (m_Position >= End)
		{
			m_Position = End - FixedPointScale;
			m_Enabled = false;
		}
	}
	else
    {
		int32 Position = m_Position >> FixedPointScale;

		if (m_PlayMode == ISoundServer::EPlayMode_Loop)
		{
			if (Position > m_LoopEnd)
				m_Position = uint64(m_LoopStart) << FixedPointScale;
		}
		else if (m_PlayMode == ISoundServer::EPlayMode_PingPong)
		{
			if (m_Reverse)
			{
				if (Position < m_LoopStart)
				{
					m_Position = uint64(m_LoopStart) << FixedPointScale;
					m_Reverse = !m_Reverse;
				}
			}
			else
			{
				if (Position >= m_LoopEnd)
				{
					m_Position = uint64(m_LoopEnd) << FixedPointScale;
					m_Reverse = !m_Reverse;;
				}
			}
		}
	}
}

// ----------------------------------------------------------------
// Name:		IsPlaying
// Description: None
// ----------------------------------------------------------------
bool CMixerChannel::IsPlaying() const
{
	if (m_Enabled == false)
		return false;

	if (m_PlayMode != ISoundServer::EPlayMode_Normal)
		return true;

	if (m_Stereo)
		return ((m_Position >> FixedPointScale) << 1) + 1 < m_DataLength;
	else
		return (m_Position >> FixedPointScale) < m_DataLength;
}

// ----------------------------------------------------------------
// Name:		Init
// Description: None
// ----------------------------------------------------------------
bool CMixer::Init(int _FormatChannels)
{
	switch (_FormatChannels)
	{
		case 1:
			Mix = &CMixer::Mix1Ch;
			break;

		case 2:
			Mix = &CMixer::Mix2Ch;
			break;

		default:
			return false;
	}

	return true;
}

// ----------------------------------------------------------------
// Name:		Mix1Ch
// Description: Mono mixing
// ----------------------------------------------------------------
void CMixer::Mix1Ch(int32 *_pOutput, int _Length, CMixerChannel *_pVoices, int _NumVoices)
{
	for (int i = 0; i < _Length; i++)
	{
		for (int j = 0; j < _NumVoices; j++)
			if (_pVoices[j].IsPlaying())
			{
				if (_pVoices[j].m_Stereo)
				{
					int16 LData, RData;
					_pVoices[j].GetNextStereoData(LData, RData);

					_pOutput[i] += _pVoices[j].m_Volume * (LData + RData) >> 7;
				}
				else
				{
					int16 Data;
					_pVoices[j].GetNextMonoData(Data);

					_pOutput[i] += _pVoices[j].m_Volume * Data >> 7;
				}
			}
	}
}

// ----------------------------------------------------------------
// Name:		Mix2Ch
// Description: None
// ----------------------------------------------------------------
void CMixer::Mix2Ch(int32 *_pOutput, int _Length, CMixerChannel *_pVoices, int _NumVoices)
{
	for (int i = 0; i < _Length; i += 2)
	{
		for (int j = 0; j < _NumVoices; j++)
			if (_pVoices[j].IsPlaying())
			{
				int LVolume = _pVoices[j].GetLVolume();
				int RVolume = _pVoices[j].GetRVolume();

				if (_pVoices[j].m_Stereo)
				{
					int16 LData, RData;
					_pVoices[j].GetNextStereoData(LData, RData);

					_pOutput[i] += LVolume * LData >> 7;
					_pOutput[i + 1] += RVolume * RData >> 7;
				}
				else
				{
					int16 Data;
					_pVoices[j].GetNextMonoData(Data);

					_pOutput[i] += LVolume * Data >> 7;
					_pOutput[i + 1] += RVolume * Data >> 7;
				}
			}
	}
}
