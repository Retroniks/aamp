// ----------------------------------------------------------------
// File: mixer.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

// TODO: Better volume ramping code

#include <foo/base/memory.h>
#include <framework/math/math.h>
#include <framework/audio/audiokit.h>
#include "mixereffect.h"
#include "mixer.h"

using namespace NFramework;

// Precision
const int32		FracBits			= 24;
const int32		FracMask			= (1UL << FracBits) - 1;
const int32		RateHackBits		= 32;

// Volume Bits
const int32		VolumeBits 			= 7;

// Volume Ramping
const int32		RampBits			= 4;
const int32		RampSteps			= 1 << RampBits;
const int32		RampSampleThreshold	= 5000;
const int32		RampVolumeThreshold	= 20;

// Global Variables
static uint64	g_SampleRateFactor;
static bool		g_StereoOutput;

// ----------------------------------------------------------------
// Name:		ReadMonoData
// Description: Reads a sample from a mono signal and interpolates
// ----------------------------------------------------------------
inline void ReadMonoData(int32 &rOutput, const volatile int16 *pData, const volatile int64 &Position)
{
#ifdef ENABLE_INTERPOLATION
	int32 iSample	= Position >> FracBits;
	int32 Weight	= Position & FracMask;
	int32 Data0		= pData[iSample];
	int32 Data1		= pData[iSample + 1];

  #if FracBits == 16
	rOutput = int16(Data0 + ((Data1-Data0) * Weight >> FracBits));
  #else
	rOutput = Data0 + (int64(Data1-Data0) * Weight >> FracBits);
  #endif
#else
	rOutput = pData[Position >> FracBits];
#endif
}

// ----------------------------------------------------------------
// Name:		ReadStereoData
// Description: Reads a sample from a stereo signal and interpolates
// ----------------------------------------------------------------
inline void ReadStereoData(int32 &rOutputL, int32 &rOutputR, const volatile int16 *pData[], const volatile int64 &Position)
{
#ifdef ENABLE_INTERPOLATION
	int32 iSample = Position >> FracBits;
	int32 Weight = Position & FracMask;

	if (Weight != 0)
	{
		int32 Data0, Data1;

		Data0 = pData[0][iSample];
		Data1 = pData[0][iSample + 1];
  #if FracBits == 16
		rOutputL = int16(Data0 + ((Data1-Data0) * Weight >> FracBits));
  #else
		rOutputL = Data0 + (int64(Data1-Data0) * Weight >> FracBits);
  #endif

		Data0 = pData[1][iSample];
		Data1 = pData[1][iSample + 1];
  #if FracBits == 16
		rOutputR = int16(Data0 + ((Data1-Data0) * Weight >> FracBits));
  #else
		rOutputR = Data0 + (int64(Data1-Data0) * Weight >> FracBits);
  #endif
	}
	else
	{
		rOutputL = pData[0][iSample];
		rOutputR = pData[1][iSample];
	}
#else
	int32 iSample = Position >> FracBits;
	rOutputL = pData[0][iSample];
	rOutputR = pData[1][iSample];
#endif
}

#ifdef ENABLE_RAMPING

// ----------------------------------------------------------------
// Name:		EnableRamping
// Description: None
// ----------------------------------------------------------------
void CMixerVoice::EnableRamping()
{
	m_Ramping = true;
	m_RampStep = 1;
}

// ----------------------------------------------------------------
// Name:		EnableRetrigRamping
// Description: None
// ----------------------------------------------------------------
void CMixerVoice::EnableRetrigRamping()
{
	if (m_Ramping)
		return;

	// Stereo sample?
	if (IsStereo())
	{
 #ifdef ENABLE_DSP_EFFECTS
		if (NMath::Abs((m_pData[0][m_Position >> FracBits] * m_LVolume >> VolumeBits) - m_LastLOutput) > RampSampleThreshold ||
			NMath::Abs((m_pData[1][m_Position >> FracBits] * m_RVolume >> VolumeBits) - m_LastROutput) > RampSampleThreshold)
 #else
		if (NMath::Abs(m_pData[0][m_Position >> FracBits] * m_LVolume - m_LastLOutput) > (RampSampleThreshold << VolumeBits) ||
			NMath::Abs(m_pData[1][m_Position >> FracBits] * m_RVolume - m_LastROutput) > (RampSampleThreshold << VolumeBits))
 #endif
			EnableRamping();
	}
	else
	{
		if (g_StereoOutput)
		{
			int16 Data = m_pData[0][m_Position >> FracBits];

 #ifdef ENABLE_DSP_EFFECTS
			if (NMath::Abs((Data * m_LVolume >> VolumeBits) - m_LastLOutput) > RampSampleThreshold ||
				NMath::Abs((Data * m_RVolume >> VolumeBits) - m_LastROutput) > RampSampleThreshold)
 #else
			if (NMath::Abs(Data * m_LVolume - m_LastLOutput) > (RampSampleThreshold << VolumeBits) ||
				NMath::Abs(Data * m_RVolume - m_LastROutput) > (RampSampleThreshold << VolumeBits))
 #endif
				EnableRamping();
		}
		else
		{
 #ifdef ENABLE_DSP_EFFECTS
			if ((NMath::Abs(m_pData[0][m_Position >> FracBits] * m_Volume >> VolumeBits) - m_LastLOutput) > RampSampleThreshold)
 #else
			if (NMath::Abs(m_pData[0][m_Position >> FracBits] * m_Volume - m_LastLOutput) > (RampSampleThreshold << VolumeBits))
 #endif
				EnableRamping();
		}
	}
}

#endif

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CMixerVoice::CMixerVoice()
{
	m_Enabled	= false;
	m_Reverse	= false;
	m_Volume	= 128;
	m_LVolume	= 128;
	m_RVolume	= 128;
	m_Pan		= 0;
	m_Position	= 0;
	m_LoopStart = 0;
	m_LoopEnd	= 0;
	m_PlayMode	= EPlayMode_Normal;
	m_pData[0]	= 0x0;
	m_pData[1]	= 0x0;
	m_UserData	= 0;
	m_OutputSample = 0;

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
CMixerVoice::~CMixerVoice()
{
#ifdef ENABLE_DSP_EFFECTS	
	SafeDelete(m_pEffect);
#endif
}

// ----------------------------------------------------------------
// Name:		Enable
// Description: None
// ----------------------------------------------------------------
void CMixerVoice::Enable()
{
	if (!m_pData[0])
		return;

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
void CMixerVoice::Disable()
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
void CMixerVoice::ForceDisable()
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
int32 CMixerVoice::GetPosition() const
{
	return m_Position >> FracBits;
}

// ----------------------------------------------------------------
// Name:		GetOutputSample
// Description: None
// ----------------------------------------------------------------
int32 CMixerVoice::GetOutputSample() const
{
#ifdef ENABLE_DSP_EFFECTS
	return m_OutputSample;
#else
	return m_OutputSample >> VolumeBits;
#endif
}

// ----------------------------------------------------------------
// Name:		ResetPosition
// Description: None
// ----------------------------------------------------------------
void CMixerVoice::ResetPosition()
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
void CMixerVoice::SetVolume(int Volume)
{
#ifdef ENABLE_RAMPING
	if (NMath::Abs(m_Volume - Volume) > RampVolumeThreshold)
		EnableRamping();
#endif

	m_Volume = Volume;
	m_LVolume = m_Volume * (64 - m_Pan) >> 6;
	m_RVolume = m_Volume * (64 + m_Pan) >> 6;

	/*
	if (m_Pan > 0)
		m_LVolume = m_LVolume * (64 - m_Pan) >> 6;
	else if (m_Pan < 0)
		m_RVolume = m_RVolume * (64 + m_Pan) >> 6;
	*/
}

// ----------------------------------------------------------------
// Name:		SetPan
// Description: None
// ----------------------------------------------------------------
void CMixerVoice::SetPan(int Pan)
{
#ifdef ENABLE_RAMPING
	if (NMath::Abs(m_Pan - Pan) > RampVolumeThreshold)
		EnableRamping();
#endif

	m_Pan = Pan;
	m_LVolume = m_Volume * (64 - m_Pan) >> 6;
	m_RVolume = m_Volume * (64 + m_Pan) >> 6;

	/*
	if (m_Pan > 0)
		m_LVolume = m_LVolume * (64 - m_Pan) >> 6;
	else if (m_Pan < 0)
		m_RVolume = m_RVolume * (64 + m_Pan) >> 6;
		*/
}

// ----------------------------------------------------------------
// Name:		SetEffect
// Description: None
// ----------------------------------------------------------------
void CMixerVoice::SetEffect(CMixerEffect *pEffect)
{
#ifdef ENABLE_DSP_EFFECTS
	m_pEffect = pEffect;
#endif
}

// ----------------------------------------------------------------
// Name:		SetData
// Description: None
// ----------------------------------------------------------------
void CMixerVoice::SetData(const int16 *pData0, const int16 *pData1, int Length)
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
void CMixerVoice::SetLoopStart(int l)
{
	m_LoopStart = l;
	m_ScaledLoopStart = int64(m_LoopStart) << FracBits;
}

// ----------------------------------------------------------------
// Name:		SetLoopEnd
// Description: None
// ----------------------------------------------------------------
void CMixerVoice::SetLoopEnd(int l)
{
	m_LoopEnd = l;
	m_ScaledLoopEnd = int64(m_LoopEnd) << FracBits;
}

// ----------------------------------------------------------------
// Name:		SetPosition
// Description: None
// ----------------------------------------------------------------
void CMixerVoice::SetPosition(uint32 Position)
{
	if (Position >= m_DataLength)
		return;

	m_Position = int64(Position) << FracBits;

#ifdef ENABLE_RAMPING
	EnableRetrigRamping();
#endif
}
#include <framework/base/log.h>
// ----------------------------------------------------------------
// Name:		SetSampleRate
// Description: None
// ----------------------------------------------------------------
void CMixerVoice::SetSampleRate(uint32 SampleRate)
{
//	m_Speed = (int64(SampleRate) << FracBits) / CAudioKit::GetInstance().GetFormat().m_SampleRate;
	m_Speed = SampleRate * g_SampleRateFactor >> RateHackBits; // Speed hack
}

// ----------------------------------------------------------------
// Name:		GetMonoData
// Description: None
// ----------------------------------------------------------------
void CMixerVoice::GetMonoData(int32 &Output)
{
	if (IsStereo())
	{
		// Stereo Data
		int32 LOutput, ROutput;

#ifdef ENABLE_DSP_EFFECTS
		if (m_Position < m_ScaledDataLength)
		{
			ReadStereoData(LOutput, ROutput, m_pData, m_Position);
			Output = (LOutput + ROutput) * m_Volume >> VolumeBits; // Apply Volume
		}
		else
			Output = 0;

		if (m_pEffect)
			m_pEffect->Process(Output, Output);
#else
		ReadStereoData(LOutput, ROutput, m_pData, m_Position);
		Output = (LOutput + ROutput) * m_Volume; // Apply Volume
#endif

		m_OutputSample = Output;
	}
	else
	{
		// Mono Data
#ifdef ENABLE_DSP_EFFECTS
		if (m_Position < m_ScaledDataLength)
		{
			ReadMonoData(Output, m_pData[0], m_Position);
			Output = Output * m_Volume >> VolumeBits; // Apply Volume
		}
		else
			Output = 0;

		if (m_pEffect)
			m_pEffect->Process(Output, Output);
#else
		ReadMonoData(Output, m_pData[0], m_Position);
		Output = Output * m_Volume; // Apply Volume
#endif

		m_OutputSample = Output;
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
void CMixerVoice::GetStereoData(int32 &LOutput, int32 &ROutput)
{
	if (IsStereo())
	{
		// Stereo Data
#ifdef ENABLE_DSP_EFFECTS
		if (m_Position < m_ScaledDataLength)
		{
			ReadStereoData(LOutput, ROutput, m_pData, m_Position);

			LOutput = LOutput * m_LVolume >> VolumeBits; // Apply Volume and Pan
			ROutput = ROutput * m_RVolume >> VolumeBits; // Apply Volume and Pan
		}
		else
			LOutput = ROutput = 0;

		if (m_pEffect)
			m_pEffect->Process(LOutput, ROutput, LOutput, ROutput);
#else
		ReadStereoData(LOutput, ROutput, m_pData, m_Position);

		LOutput = LOutput * m_LVolume; // Apply Volume and Pan
		ROutput = ROutput * m_RVolume; // Apply Volume and Pan
#endif

		m_OutputSample = Max(LOutput, ROutput);
	}
	else
	{
		// Mono Data
#ifdef ENABLE_DSP_EFFECTS
		if (m_Position < m_ScaledDataLength)
		{
			int32 Data;
			ReadMonoData(Data, m_pData[0], m_Position);

			LOutput = Data * m_LVolume >> VolumeBits; // Apply Volume and Pan
			ROutput = Data * m_RVolume >> VolumeBits; // Apply Volume and Pan
		}
		else
			LOutput = ROutput = 0;

		if (m_pEffect)
			m_pEffect->Process(LOutput, ROutput, LOutput, ROutput);
#else
		int32 Data;
		ReadMonoData(Data, m_pData[0], m_Position);

		LOutput = Data * m_LVolume; // Apply Volume and Pan
		ROutput = Data * m_RVolume; // Apply Volume and Pan
#endif

		m_OutputSample = Max(LOutput, ROutput);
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
void CMixerVoice::Advance()
{
	if (m_PlayMode == EPlayMode_Normal)
	{
		// Normal Playback
		m_Position += m_Speed;

		if (m_Position >= m_ScaledDataLength)
			Disable();
	}
	else if (m_PlayMode == EPlayMode_Loop)
	{
		// Looped Playback
		m_Position += m_Speed;

		if (m_Position >= m_ScaledLoopEnd)
			m_Position -= m_ScaledLoopEnd - m_ScaledLoopStart;
	}
	else// if (m_PlayMode == EPlayMode_PingPong)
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
// Name:		None
// Description: None
// ----------------------------------------------------------------
CMixerChunk::CMixerChunk(int n)
{
	m_pVoices = new CMixerVoice [n];
	m_NumVoices = n;
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CMixerChunk::~CMixerChunk()
{
	SafeArrayDelete(m_pVoices);
}

// ----------------------------------------------------------------
// Name:		GetFreeVoice
// Description: None
// ----------------------------------------------------------------
int CMixerChunk::GetFreeVoice()
{
	for (int i = 0; i < m_NumVoices; i++)
		if (!m_pVoices[i].IsEnabled())
			return i;

	return 0;
}



// ----------------------------------------------------------------
// Name:		Initialize
// Description: None
// ----------------------------------------------------------------
bool CMixer::Initialize(int32 SampleRate, int FormatChannels)
{
	g_SampleRateFactor = (uint64(1) << (FracBits + RateHackBits)) / SampleRate;
	g_StereoOutput = FormatChannels == 2;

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
void CMixer::Mix1Ch(int32 *pOutput, int Length, CMixerVoice *pVoices, int NumVoices)
{
	int32 Data;
	int32 *pOut;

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
				pVoices[i].GetMonoData(Data);
				*pOut++ += Data;

				if (!pVoices[i].m_Enabled)
					break;
			}
		}
}

// ----------------------------------------------------------------
// Name:		Mix2Ch
// Description: None
// ----------------------------------------------------------------
void CMixer::Mix2Ch(int32 *pOutput, int Length, CMixerVoice *pVoices, int NumVoices)
{
	int32 LData, RData;
	int32 *pOut;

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

#define MACRO_CALL_MEMBER(Object, Func)  ((Object).*(Object.Func))

// ----------------------------------------------------------------
// Name:		MixerCallback
// Description: None
// ----------------------------------------------------------------
void CAudioKit::MixerCallback(int16 *pOutput, uint32 Frames)
{
	static int32 TimeCounter;

	// Module player
	if (m_pModule && m_pModule->IsPlaying())
	{
		// Some Sample Rate -> BPM Conversion
		TimeCounter += Frames * m_pModule->GetBPM() << 1;

		if (TimeCounter >= m_Format.m_SampleRate * 5)
		{
			TimeCounter -= m_Format.m_SampleRate * 5;
			m_pModule->PlayTick();
		}
	}

	int32 *pMixBuffer = m_MixBuffer.GetPointer();
	int Samples = Frames * m_Format.m_NumChannels;

	// Make silence
	NFoo::MemorySet(pMixBuffer, 0, sizeof(*pMixBuffer) * Samples);

	// Mix voices
	for (int i = 0; i < m_MixerChunks.GetLength(); i++)
		MACRO_CALL_MEMBER(m_Mixer, Mix)(pMixBuffer, Samples, m_MixerChunks[i]->GetVoices(), m_MixerChunks[i]->GetNumVoices());

	// Fill output buffer
#ifdef ENABLE_DSP_EFFECTS
	if (m_pEffect)
	{
		if (m_Format.m_Channels == 1)
		{
			for (int i = 0; i < m_Format.m_BufferSize; i++)
			{
				m_pEffect->Process(pMixBuffer[i], pMixBuffer[i]);
				*pOutput++ = int16(Clamp(pMixBuffer[i] >> m_MixVolume, -0x8000, 0x7FFF));
			}
		}
		else
		{
			for (int i = 0; i < m_Format.m_BufferSize; i += 2)
			{
				m_pEffect->Process(pMixBuffer[i], pMixBuffer[i+1], pMixBuffer[i], pMixBuffer[i+1]);
				*pOutput++ = int16(Clamp(pMixBuffer[i] >> m_MixVolume, -0x8000, 0x7FFF));
				*pOutput++ = int16(Clamp(pMixBuffer[i+1] >> m_MixVolume, -0x8000, 0x7FFF));
			}
		}
	}
	else
		for (int i = 0; i < m_Format.m_BufferSize; i++)
			*pOutput++ = int16(Clamp(*pMixBuffer++ >> m_MixVolume, -0x8000, 0x7FFF));
#else
	int MixVolume = m_MixVolume + VolumeBits;

	for (int i = 0; i < Samples; i++)
		*pOutput++ = int16(Clamp(*pMixBuffer++ >> MixVolume, -0x8000, 0x7FFF));
#endif
}
