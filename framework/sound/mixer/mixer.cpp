// ----------------------------------------------------------------
// File: mixer.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/math/math.h>
#include <framework/sound/soundserver.h>
#include "mixereffect.h"
#include "mixer.h"

using namespace NFramework;

namespace 
{
	// Precision
	const int32		RateBits			= 24;
	const int32		FracBits			= 16;
	const int32		FracMask			= (1UL << FracBits) - 1;

	// Volume Bits
	const int32		VolumeBits 			= 7;

	// Ramping
	const int32		RampBits			= 4;
	const int32		RampSteps			= 1 << RampBits;
	const int32		RampSampleThreshold	= 5000;
	const int32		RampVolumeThreshold	= 20;

	// Variables
	int64			g_SampleRateFactor;
	bool			g_StereoOutput;

	// ----------------------------------------------------------------
	// Name:		ReadMonoData
	// Description: None
	// ----------------------------------------------------------------
	inline void ReadMonoData(int32 &rOutput, const volatile int16 *pData, const volatile int64 &Position)
	{
#ifdef ENABLE_INTERPOLATION
		int32 iSample	= Position >> FracBits;
		int32 Weight	= Position & FracMask;
		int32 Data0		= pData[iSample];
		int32 Data1		= pData[iSample + 1];

		rOutput = int16(Data0 + ((Data1 - Data0) * Weight >> FracBits));
#else
		rOutput = pData[Position >> FracBits];
#endif
	}

	// ----------------------------------------------------------------
	// Name:		ReadStereoData
	// Description: None
	// ----------------------------------------------------------------
	inline void ReadStereoData(int32 &rLOutput, int32 &rROutput, const volatile int16 *pData[], const volatile int64 &Position)
	{
#ifdef ENABLE_INTERPOLATION
		int32 iSample = Position >> FracBits;
		int32 Weight = Position & FracMask;

		if (Weight != 0)
		{
			int32 Data0, Data1;

			Data0 = pData[0][iSample];
			Data1 = pData[0][iSample + 1];
			rLOutput = int16(Data0 + ((Data1 - Data0) * Weight >> FracBits));

			Data0 = pData[1][iSample];
			Data1 = pData[1][iSample + 1];
			rROutput = int16(Data0 + ((Data1 - Data0) * Weight >> FracBits));
		}
		else
		{
			rLOutput = pData[0][iSample];
			rROutput = pData[1][iSample];
		}
#else
		int32 iSample = Position >> FracBits;
		rLOutput = pData[0][iSample];
		rROutput = pData[1][iSample];
#endif
	}
}

#ifdef ENABLE_RAMPING

// ----------------------------------------------------------------
// Name:		EnableRamping
// Description: None
// ----------------------------------------------------------------
void CMixerChannel::EnableRamping()
{
	m_Ramping = true;
	m_RampStep = 1;
}

// ----------------------------------------------------------------
// Name:		EnableRetrigRamping
// Description: None
// ----------------------------------------------------------------
void CMixerChannel::EnableRetrigRamping()
{
	if (m_Ramping)
		return;

	// Stereo sample?
	if (m_Stereo)
	{
		if (NMath::Abs((m_pData[0][m_Position >> FracBits] * m_LVolume >> VolumeBits) - m_LastLOutput) > RampSampleThreshold ||
			NMath::Abs((m_pData[1][m_Position >> FracBits] * m_RVolume >> VolumeBits) - m_LastROutput) > RampSampleThreshold)
			EnableRamping();
	}
	else
	{
		if (g_StereoOutput)
		{
			int16 Data = m_pData[0][m_Position >> FracBits];

			if (NMath::Abs((Data * m_LVolume >> VolumeBits) - m_LastLOutput) > RampSampleThreshold ||
				NMath::Abs((Data * m_RVolume >> VolumeBits) - m_LastROutput) > RampSampleThreshold)
				EnableRamping();
		}
		else
		{
			if (NMath::Abs(m_pData[0][m_Position >> FracBits] * m_Volume >> VolumeBits - m_LastLOutput) > RampSampleThreshold)
				EnableRamping();
		}
	}
}

#endif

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
	m_pData[0]	= 0x0;
	m_pData[1]	= 0x0;

#ifdef ENABLE_DSP_EFFECTS
	m_pEffect	= 0x0;
#endif

#ifdef ENABLE_RAMPING
	m_Ramping	= false;
	m_RampStep	= 1;
	m_LastLOutput = 0;
	m_LastROutput = 0;
#endif
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CMixerChannel::~CMixerChannel()
{
#ifdef ENABLE_DSP_EFFECTS	
	SafeDelete(m_pEffect);
#endif
}

// ----------------------------------------------------------------
// Name:		Enable
// Description: None
// ----------------------------------------------------------------
void CMixerChannel::Enable()
{
	m_Enabled = true;
	m_Reverse = false;

#ifdef ENABLE_RAMPING
	EnableRetrigRamping();
#endif
}

// ----------------------------------------------------------------
// Name:		Disable
// Description: None
// ----------------------------------------------------------------
void CMixerChannel::Disable()
{
#ifdef ENABLE_DSP_EFFECTS
	if (m_pEffect)
	{
		if (!m_pEffect->IsDone(m_Position >> FracBits, m_DataLength))
			return;

		m_pEffect->Reset();
	}
#endif

	m_Enabled = false;

#ifdef ENABLE_RAMPING
	m_LastLOutput = 0;
	m_LastROutput = 0;
#endif
}

// ----------------------------------------------------------------
// Name:		ForceDisable
// Description: None
// ----------------------------------------------------------------
void CMixerChannel::ForceDisable()
{
	m_Enabled = false;

#ifdef ENABLE_DSP_EFFECTS
	if (m_pEffect)
		m_pEffect->Reset();
#endif

#ifdef ENABLE_RAMPING
	m_LastLOutput = 0;
	m_LastROutput = 0;
#endif
}

// ----------------------------------------------------------------
// Name:		GetPosition
// Description: None
// ----------------------------------------------------------------
int32 CMixerChannel::GetPosition() const
{
	return m_Position >> FracBits;
}

// ----------------------------------------------------------------
// Name:		ResetPosition
// Description: None
// ----------------------------------------------------------------
void CMixerChannel::ResetPosition()
{
	m_Position = 0;

#ifdef ENABLE_RAMPING
	EnableRetrigRamping();
#endif
}

// ----------------------------------------------------------------
// Name:		SetVolume
// Description: None
// ----------------------------------------------------------------
void CMixerChannel::SetVolume(int Volume)
{
#ifdef ENABLE_RAMPING
	if (NMath::Abs(m_Volume - Volume) > RampVolumeThreshold)
		EnableRamping();
#endif

	m_Volume = Volume;
	m_LVolume = m_Volume;
	m_RVolume = m_Volume;

	// Compute Left and Right volume
	if (m_Pan > 0)
		m_LVolume = m_LVolume * (64 - m_Pan) >> 6;
	else if (m_Pan < 0)
		m_RVolume = m_RVolume * (64 + m_Pan) >> 6;
}

// ----------------------------------------------------------------
// Name:		SetPan
// Description: None
// ----------------------------------------------------------------
void CMixerChannel::SetPan(int Pan)
{
#ifdef ENABLE_RAMPING
	if (NMath::Abs(m_Pan - Pan) > RampVolumeThreshold)
		EnableRamping();
#endif

	m_Pan = Pan;
	m_LVolume = m_Volume;
	m_RVolume = m_Volume;

	if (m_Pan > 0)
		m_LVolume = m_LVolume * (64 - m_Pan) >> 6;
	else if (m_Pan < 0)
		m_RVolume = m_RVolume * (64 + m_Pan) >> 6;
}

// ----------------------------------------------------------------
// Name:		SetEffect
// Description: None
// ----------------------------------------------------------------
void CMixerChannel::SetEffect(IMixerEffect *pEffect)
{
#ifdef ENABLE_DSP_EFFECTS
	m_pEffect = pEffect;
#endif
}

// ----------------------------------------------------------------
// Name:		SetData
// Description: None
// ----------------------------------------------------------------
void CMixerChannel::SetData(const int16 *pData0, const int16 *pData1, int Length)
{
	m_pData[0] = pData0;
	m_pData[1] = pData1;
	m_DataLength = Length;
	m_ScaledDataLength = int64(m_DataLength) << FracBits;
}

// ----------------------------------------------------------------
// Name:		SetLoopStart
// Description: None
// ----------------------------------------------------------------
void CMixerChannel::SetLoopStart(int l)
{
	m_LoopStart = l;
	m_ScaledLoopStart = int64(m_LoopStart) << FracBits;
}

// ----------------------------------------------------------------
// Name:		SetLoopEnd
// Description: None
// ----------------------------------------------------------------
void CMixerChannel::SetLoopEnd(int l)
{
	m_LoopEnd = l;
	m_ScaledLoopEnd = int64(m_LoopEnd) << FracBits;
}

// ----------------------------------------------------------------
// Name:		SetPosition
// Description: None
// ----------------------------------------------------------------
void CMixerChannel::SetPosition(uint32 Position)
{
	if (Position >= m_DataLength)
		return;

	m_Position = int64(Position) << FracBits;

#ifdef ENABLE_RAMPING
	EnableRetrigRamping();
#endif
}

// ----------------------------------------------------------------
// Name:		SetFrequency
// Description: None
// ----------------------------------------------------------------
void CMixerChannel::SetFrequency(uint32 Frequency)
{
//	m_Speed = (int64(Frequency) << FracBits) / ISoundServer::GetInstance().GetSoundFormat().m_SampleRate;
	m_Speed = Frequency * g_SampleRateFactor >> RateBits; // Hack to avoid division
}

// ----------------------------------------------------------------
// Name:		GetMonoData
// Description: None
// ----------------------------------------------------------------
void CMixerChannel::GetMonoData(int32 &Output)
{
	if (m_Stereo)
	{
		// Stereo Data
		int32 LOutput, ROutput;
		ReadStereoData(LOutput, ROutput, m_pData, m_Position);

		Output = (LOutput + ROutput) * m_Volume >> VolumeBits;
	}
	else
	{
		// Mono Data
		ReadMonoData(Output, m_pData[0], m_Position);
		Output = Output * m_Volume >> VolumeBits;
	}

#ifdef ENABLE_RAMPING
	if (m_Ramping)
	{
		// Interpolate
		Output = m_LastLOutput + ((Output - m_LastLOutput) * m_RampStep >> RampBits);

		if (++m_RampStep >= RampSteps)
		{
			m_LastLOutput = Output;
			m_Ramping = false;
		}
	}
	else
		m_LastLOutput = Output;
#endif

	Advance();
}

// ----------------------------------------------------------------
// Name:		GetStereoData
// Description: None
// ----------------------------------------------------------------
void CMixerChannel::GetStereoData(int32 &LOutput, int32 &ROutput)
{
	if (m_Stereo)
	{
		// Stereo Data
#ifdef ENABLE_DSP_EFFECTS
		if (m_Position < m_ScaledDataLength)
		{
			ReadStereoData(LOutput, ROutput, m_pData, m_Position);

			LOutput = LOutput * m_LVolume >> VolumeBits;
			ROutput = ROutput * m_RVolume >> VolumeBits;
		}
		else
			LOutput = ROutput = 0;

		if (m_pEffect)
			m_pEffect->Process(LOutput, ROutput, LOutput, ROutput);
#else
		ReadStereoData(LOutput, ROutput, m_pData, m_Position);

		LOutput = LOutput * m_LVolume >> VolumeBits;
		ROutput = ROutput * m_RVolume >> VolumeBits;
#endif
	}
	else
	{
		// Mono Data
#ifdef ENABLE_DSP_EFFECTS
		if (m_Position < m_ScaledDataLength)
		{
			int32 Data;
			ReadMonoData(Data, m_pData[0], m_Position);

			LOutput = Data * m_LVolume >> VolumeBits;
			ROutput = Data * m_RVolume >> VolumeBits;
		}
		else
			LOutput = ROutput = 0;

		if (m_pEffect)
			m_pEffect->Process(LOutput, ROutput, LOutput, ROutput);
#else
		int32 Data;
		ReadMonoData(Data, m_pData[0], m_Position);

		LOutput = Data * m_LVolume >> VolumeBits;
		ROutput = Data * m_RVolume >> VolumeBits;
#endif
	}

#ifdef ENABLE_RAMPING
	if (m_Ramping)
	{
		// Interpolate
		LOutput = m_LastLOutput + ((LOutput - m_LastLOutput) * m_RampStep >> RampBits);
		ROutput = m_LastROutput + ((ROutput - m_LastROutput) * m_RampStep >> RampBits);

		if (++m_RampStep >= RampSteps)
		{
			m_LastLOutput = LOutput;
			m_LastROutput = ROutput;
			m_Ramping = false;
		}
	}
	else
	{
		m_LastLOutput = LOutput;
		m_LastROutput = ROutput;
	}
#endif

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
		// Normal Playback
		m_Position += m_Speed;

		if (m_Position >= m_ScaledDataLength)
			Disable();
	}
	else if (m_PlayMode == ISoundServer::EPlayMode_Loop)
	{
		// Looped Playback
		m_Position += m_Speed;

		if (m_Position >= m_ScaledLoopEnd)
			m_Position -= m_ScaledLoopEnd - m_ScaledLoopStart;
	}
	else// if (m_PlayMode == ISoundServer::EPlayMode_PingPong)
	{
		// Ping-Pong Looped Playback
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

// ----------------------------------------------------------------
// Name:		Init
// Description: None
// ----------------------------------------------------------------
bool CMixer::Init(int32 SampleRate, int FormatChannels)
{
	g_SampleRateFactor = (int64(1) << (FracBits + RateBits)) / SampleRate;
	g_StereoOutput = ISoundServer::GetInstance().GetSoundFormat().m_FormatChannels == 2;

	switch (FormatChannels)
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
void CMixer::Mix1Ch(int32 *pOutput, int Length, CMixerChannel *pVoices, int NumVoices)
{
	static int32 LData;
	static int32 *pOut;

	for (int i = 0; i < NumVoices; i++)
		if (pVoices[i].m_Enabled)
		{
#ifdef ENABLE_ZEROVOL_OPT
#ifdef ENABLE_RAMPING
			if (!pVoices[i].m_Ramping && !pVoices[i].m_Volume)
			{
				pVoices[i].Advance();
				continue;
			}
#else
			if (!pVoices[i].m_Volume)
			{
				pVoices[i].Advance();
				continue;
			}
#endif
#endif

			pOut = pOutput;

			for (int j = 0; j < Length; j++)
			{
				pVoices[i].GetMonoData(LData);
				*pOut++ += LData;

				if (!pVoices[i].m_Enabled)
					break;
			}
		}
}

// ----------------------------------------------------------------
// Name:		Mix2Ch
// Description: None
// ----------------------------------------------------------------
void CMixer::Mix2Ch(int32 *pOutput, int Length, CMixerChannel *pVoices, int NumVoices)
{
	static int32 LData, RData;
	static int32 *pOut;

	for (int i = 0; i < NumVoices; i++)
		if (pVoices[i].m_Enabled)
		{

#ifdef ENABLE_ZEROVOL_OPT
#ifdef ENABLE_RAMPING
			if (!pVoices[i].m_Ramping && !pVoices[i].m_Volume)
			{
				pVoices[i].Advance();
				continue;
			}
#else
			if (!pVoices[i].m_Volume)
			{
				pVoices[i].Advance();
				continue;
			}
#endif
#endif
			pOut = pOutput;

			for (int j = 0; j < Length; j += 2)
			{
				pVoices[i].GetStereoData(LData, RData);
				*pOut++ += LData;
				*pOut++ += RData;

				if (!pVoices[i].m_Enabled)
					break;
			}
		}
}
