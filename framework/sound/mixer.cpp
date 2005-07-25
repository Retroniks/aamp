// ----------------------------------------------------------------
// File: mixer.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include "soundserver.h"
#include "config.h"
#include "mixer.h"

using namespace NFramework;

const int FixedPointScale = 16;
const int FixedPointMask = (uint64(1) << FixedPointScale) - 1;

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

    m_Echo = true;
    m_EchoTime = 1000;
    m_EchoCount = 8;
    m_EchoDecay = 96;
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
// Name:		SetPosition
// Description: None
// ----------------------------------------------------------------
void CMixerChannel::SetPosition(uint32 _Position)
{
	m_Position = int64(Min(_Position, m_DataLength - 1)) << FixedPointScale;
}

// ----------------------------------------------------------------
// Name:		SetFrequency
// Description: None
// ----------------------------------------------------------------
void CMixerChannel::SetFrequency(uint32 _Frequency)
{
	uint64 SampleRate = ISoundServer::Instance().SoundFormat().m_SampleRate;
	m_Speed = (uint64(_Frequency) << FixedPointScale) / SampleRate;
}

// ----------------------------------------------------------------
// Name:		ReadMonoData
// Description: None
// ----------------------------------------------------------------
void CMixerChannel::ReadMonoData(int16 &_rData)
{
#ifndef ENABLE_INTERPOLATION
 #ifdef ENABLE_EFFECT_ECHO
	int32 Position = m_Position >> FixedPointScale;

	if (Position < m_DataLength)
		_rData = m_pData[Position];
	else
		_rData = 0;

	if (m_Echo)
	{
		int32 EchoPosition = Position - (int32)m_EchoTime;
		int32 EchoDecay = m_EchoDecay;

		for (int i = 0; i < m_EchoCount; i++)
		{
			if (EchoPosition < 0)
				break;

			if (EchoPosition < m_DataLength)
				_rData += (int32)m_pData[EchoPosition] * EchoDecay >> 7;

			EchoPosition -= m_EchoTime;
			EchoDecay = EchoDecay * EchoDecay >> 7;
		}
	}
 #else
	_rData = m_pData[m_Position >> FixedPointScale];
 #endif
#else
    uint32 Position0 = m_Position >> FixedPointScale;
    uint32 Position1 = Min(Position0 + 1, m_DataLength - 1);

	int32 Weight = m_Position & FixedPointMask;

	int32 Data0 = m_pData[Position0];
	int32 Data1 = m_pData[Position1];
	_rData = Data0 + (((Data1 - Data0) * Weight) >> FixedPointScale);
#endif

	int16 data16 = _rData;
	if (_rData != data16)
		NFoo::DebugBreak();

	Advance();
}

// ----------------------------------------------------------------
// Name:		ReadStereoData
// Description: None
// ----------------------------------------------------------------
void CMixerChannel::ReadStereoData(int16 &_rL, int16 &_rR)
{
	uint32 Position = (m_Position >> FixedPointScale) << 1;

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

	int32 Position = GetDataPosition();

	if (m_PlayMode == ISoundServer::EPlayMode_Normal)
	{
#ifdef ENABLE_EFFECT_ECHO
    	if (m_Echo && (Position - m_EchoTime * m_EchoCount) >= (int32)m_DataLength)
        {
            m_Position = uint64(m_DataLength - 1) << FixedPointScale;
            m_Enabled = false;
        }
		else if (!m_Echo && Position >= m_DataLength)
		{
            m_Position = uint64(m_DataLength - 1) << FixedPointScale;
            m_Enabled = false;
		}
#else
		if (Position >= m_DataLength)
		{
			m_Position = uint64(m_DataLength - 1) << FixedPointScale;
			m_Enabled = false;
		}
#endif
	}
	else
    {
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
					m_Reverse = !m_Reverse;
				}
			}
		}
	}
}

// ----------------------------------------------------------------
// Name:		GetDataPosition
// Description: None
// ----------------------------------------------------------------
int32 CMixerChannel::GetDataPosition()
{
	if (m_Stereo)
		return ((m_Position >> FixedPointScale) << 1);
	else
		return (m_Position >> FixedPointScale);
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
	static int16 LData, RData;
	static int32 LVolume, RVolume;
	static int32 *pOutput;

	for (int i = 0; i < _NumVoices; i++)
		if (_pVoices[i].m_Enabled)
		{
			pOutput = _pOutput;

			for (int j = 0; j < _Length; j++)
			{
				LVolume = _pVoices[i].m_LVolume;
				RVolume = _pVoices[i].m_RVolume;

				if (_pVoices[i].m_Stereo)
				{
					_pVoices[i].ReadStereoData(LData, RData);
					*pOutput++ += LVolume * (LData + RData) >> 7;
				}
				else
				{
					_pVoices[i].ReadMonoData(LData);
					*pOutput++ += RVolume * LData >> 7;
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
