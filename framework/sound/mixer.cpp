// ----------------------------------------------------------------
// File: mixer.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include "soundserver.h"
#include "config.h"
#include "mixer.h"

using namespace NFramework;

namespace
{
	int32 SampleRate = -1;
}

const int32 FracScale = 16;
const int32 FracMask = (1L << FracScale) - 1L;

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CMixerChannel::CMixerChannel()
{
	m_Enabled	= false;
	m_Reverse	= false;
	m_Stereo	= false;
	m_Volume	= 128;
	m_LVolume	= 128;
	m_RVolume	= 128;
	m_Pan		= 0;
	m_Position	= 0;
	m_LoopStart = 0;
	m_LoopEnd	= 0;
	m_PlayMode	= ISoundServer::EPlayMode_Normal;
}

// ----------------------------------------------------------------
// Name:		Enable
// Description: None
// ----------------------------------------------------------------
void CMixerChannel::Enable()
{
	m_Enabled = true;
	m_Reverse = false;
}

// ----------------------------------------------------------------
// Name:		Disable
// Description: None
// ----------------------------------------------------------------
void CMixerChannel::Disable()
{
	m_Enabled = false;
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
	m_Pan			= _SoundSource.m_Pan;
	m_PlayMode		= _SoundSource.m_PlayMode;
	m_LoopStart		= _SoundSource.m_LoopStart;
	m_LoopEnd		= _SoundSource.m_LoopEnd;
	m_Reverse		= false;

	SetFrequency(_SoundSource.m_Frequency);
	Enable();
}

// ----------------------------------------------------------------
// Name:		SetVolume
// Description: None
// ----------------------------------------------------------------
void CMixerChannel::SetVolume(int _Volume)
{
	m_Volume = _Volume;
	m_LVolume = m_Volume;
	m_RVolume = m_Volume;

	if (m_Pan > 0)
		m_LVolume = m_LVolume * (64 - m_Pan) >> 6;
	else if (m_Pan < 0)
		m_RVolume = m_RVolume * (64 + m_Pan) >> 6;
}

// ----------------------------------------------------------------
// Name:		SetPan
// Description: None
// ----------------------------------------------------------------
void CMixerChannel::SetPan(int _Pan)
{
	m_Pan = _Pan;

	m_LVolume = m_Volume;
	m_RVolume = m_Volume;

	if (m_Pan > 0)
		m_LVolume = m_LVolume * (64 - m_Pan) >> 6;
	else if (m_Pan < 0)
		m_RVolume = m_RVolume * (64 + m_Pan) >> 6;
}

// ----------------------------------------------------------------
// Name:		SetData
// Description: None
// ----------------------------------------------------------------
void CMixerChannel::SetData(int16 *_pData, int _Length)
{
	m_pData = _pData;
	m_DataLength = _Length;
	m_ScaledDataLength = int64(m_DataLength) << FracScale;
}

// ----------------------------------------------------------------
// Name:		SetLoopStart
// Description: None
// ----------------------------------------------------------------
void CMixerChannel::SetLoopStart(int l)
{
	m_LoopStart = l;
	m_ScaledLoopStart = int64(m_LoopStart) << FracScale;
}

// ----------------------------------------------------------------
// Name:		SetLoopEnd
// Description: None
// ----------------------------------------------------------------
void CMixerChannel::SetLoopEnd(int l)
{
	m_LoopEnd = l;
	m_ScaledLoopEnd = int64(m_LoopEnd) << FracScale;
}

// ----------------------------------------------------------------
// Name:		SetPosition
// Description: None
// ----------------------------------------------------------------
void CMixerChannel::SetPosition(uint32 _Position)
{
	m_Position = int64(_Position) << FracScale;
}

// ----------------------------------------------------------------
// Name:		SetFrequency
// Description: None
// ----------------------------------------------------------------
void CMixerChannel::SetFrequency(uint32 _Frequency)
{
	m_Speed = (int64(_Frequency) << FracScale) / SampleRate;
}

// ----------------------------------------------------------------
// Name:		ReadMonoData
// Description: None
// ----------------------------------------------------------------
void CMixerChannel::ReadMonoData(int16 &_rData)
{
#ifndef ENABLE_INTERPOLATION
	_rData = m_pData[m_Position >> FracScale];
#else
 #ifdef INTERPOLATION_HINT
	if (m_Speed < SampleRate)
	{
 #endif
		int32 Position	= m_Position >> FracScale;
		int32 Weight	= m_Position & FracMask;
		int32 Data0		= m_pData[Position];
		int32 Data1		= m_pData[Position + 1];

		_rData = Data0 + ((Data1 - Data0) * Weight >> FracScale);

 #ifdef INTERPOLATION_HINT
	}
	else
		_rData = m_pData[m_Position >> FracScale];
 #endif
#endif

	Advance();
}

// ----------------------------------------------------------------
// Name:		ReadStereoData
// Description: None
// ----------------------------------------------------------------
void CMixerChannel::ReadStereoData(int16 &_rL, int16 &_rR)
{
	uint32 Position = (m_Position >> FracScale) << 1;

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
	if (m_PlayMode == ISoundServer::EPlayMode_Normal)
	{
		m_Position += m_Speed;

		if (m_Position >= m_ScaledDataLength)
			m_Enabled = false;
	}
	else
    {
		if (m_PlayMode == ISoundServer::EPlayMode_Loop)
		{
			m_Position += m_Speed;

			if (m_Position >= m_ScaledLoopEnd)
				m_Position -= m_ScaledLoopEnd - m_ScaledLoopStart;
		}
		else if (m_PlayMode == ISoundServer::EPlayMode_PingPong)
		{
			if (m_Reverse)
			{
				m_Position -= m_Speed;

				if (m_Position < m_ScaledLoopStart)
				{
					m_Position = m_ScaledLoopStart + (m_ScaledLoopStart - m_Position);
					m_Reverse = !m_Reverse;
				}
			}
			else
			{
				m_Position += m_Speed;

				if (m_Position >= m_ScaledLoopEnd)
				{
					m_Position = m_ScaledLoopEnd - (m_Position - m_ScaledLoopEnd);
					m_Reverse = !m_Reverse;
				}
			}
		}
	}
}

// ----------------------------------------------------------------
// Name:		Init
// Description: None
// ----------------------------------------------------------------
bool CMixer::Init(int32 _SampleRate, int _FormatChannels)
{
	SampleRate = _SampleRate;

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
	static int16 LData, RData;
	static int32 LVolume, RVolume;
	static int32 *pOutput;

	for (int i = 0; i < _NumVoices; i++)
		if (_pVoices[i].m_Enabled)
		{
			pOutput = _pOutput;

			for (int j = 0; j < _Length; j++)
			{
				if (_pVoices[i].m_Stereo)
				{
					LVolume = _pVoices[i].m_LVolume;
					RVolume = _pVoices[i].m_RVolume;
		
					_pVoices[i].ReadStereoData(LData, RData);
					*pOutput++ += LVolume * (LData + RData) >> 7;
				}
				else
				{
					_pVoices[i].ReadMonoData(LData);
					*pOutput++ += _pVoices[i].m_Volume * LData >> 7;
				}

				if (!_pVoices[i].m_Enabled)
					break;
			}
		}
}

// ----------------------------------------------------------------
// Name:		Mix2Ch
// Description: None
// ----------------------------------------------------------------
void CMixer::Mix2Ch(int32 *_pOutput, int _Length, CMixerChannel *_pVoices, int _NumVoices)
{
	static int16 LData, RData;
	static int32 LVolume, RVolume;
	static int32 *pOutput;

	for (int i = 0; i < _NumVoices; i++)
		if (_pVoices[i].m_Enabled)
		{
			pOutput = _pOutput;

			for (int j = 0; j < _Length; j += 2)
			{
				LVolume = _pVoices[i].m_LVolume;
				RVolume = _pVoices[i].m_RVolume;

				if (_pVoices[i].m_Stereo)
				{
					_pVoices[i].ReadStereoData(LData, RData);
					*pOutput++ += LVolume * LData >> 7;
					*pOutput++ += RVolume * RData >> 7;
				}
				else
				{
					_pVoices[i].ReadMonoData(LData);
					*pOutput++ += LVolume * LData >> 7;
					*pOutput++ += RVolume * LData >> 7;
				}

				if (!_pVoices[i].m_Enabled)
					break;
			}
		}
}
