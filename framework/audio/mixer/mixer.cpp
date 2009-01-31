// ----------------------------------------------------------------
// File: mixer.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

// TODO: Better volume ramping code

#include <framework/base/libc.h>
#include <framework/math/math.h>
#include <framework/audio/audiodevice.h>
#include "mixereffect.h"
#include "mixer.h"

using namespace NFramework;
using namespace NAudioKit;

// Limits
const int32		ClipMin				= -0x8000;
const int32		ClipMax				= 0x7FFF;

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

// Statics
uint64						CSoftwareMixer::ms_SampleRateFactor = 0;
CSoftwareMixer::MixFunction CSoftwareMixer::ms_pfnMixFunction = 0x0;
TFixedArray<int32>			CSoftwareMixer::ms_MixBuffer;

// ----------------------------------------------------------------
// Name:		SampleMonoData
// Description: Sample from a mono signal. Supports interpolation
// ----------------------------------------------------------------
inline void SampleMonoData(int32 &rOutput, const volatile int16 *pData, const volatile int64 &Position)
{
#ifdef MIXER_INTERPOLATION
	int32 iSample	= int32(Position >> FracBits);
	int32 Weight	= int32(Position & FracMask);
	int32 Data0		= pData[iSample];
	int32 Data1		= pData[iSample + 1];

	rOutput = Data0 + int32(int64(Data1-Data0) * Weight >> FracBits);
#else
	rOutput = pData[Position >> FracBits];
#endif
}

// ----------------------------------------------------------------
// Name:		SampleStereoData
// Description: Sample from a stereo signal. Supports interpolation
// ----------------------------------------------------------------
inline void SampleStereoData(int32 &rOutputL, int32 &rOutputR, const volatile int16 *pData[], const volatile int64 &Position)
{
#ifdef MIXER_INTERPOLATION
	int32 iSample = int32(Position >> FracBits);
	int32 Weight = int32(Position & FracMask);

	int32 Data0, Data1;

	Data0 = pData[0][iSample];
	Data1 = pData[0][iSample + 1];
	rOutputL = Data0 + int32(int64(Data1-Data0) * Weight >> FracBits);

	Data0 = pData[1][iSample];
	Data1 = pData[1][iSample + 1];
	rOutputR = Data0 + int32(int64(Data1-Data0) * Weight >> FracBits);
#else
	int32 iSample = Position >> FracBits;
	rOutputL = pData[0][iSample];
	rOutputR = pData[1][iSample];
#endif
}

#ifdef MIXER_VOLUME_RAMPING

// ----------------------------------------------------------------
// Name:		EnableRamping
// Description: None
// ----------------------------------------------------------------
void CVoice::EnableRamping()
{
	m_Ramping = true;
	m_RampStep = 1;
}

// ----------------------------------------------------------------
// Name:		EnableRetrigRamping
// Description: None
// ----------------------------------------------------------------
void CVoice::EnableRetrigRamping()
{
	if (m_Ramping)
		return;

	// Stereo sample?
	if (IsStereo())
	{
 #ifdef MIXER_DSP_EFFECTS
		if (Abs((m_pData[0][m_Position >> FracBits] * m_LVolume >> VolumeBits) - m_LastLOutput) > RampSampleThreshold ||
			Abs((m_pData[1][m_Position >> FracBits] * m_RVolume >> VolumeBits) - m_LastROutput) > RampSampleThreshold)
 #else
		if (Abs(m_pData[0][m_Position >> FracBits] * m_LVolume - m_LastLOutput) > (RampSampleThreshold << VolumeBits) ||
			Abs(m_pData[1][m_Position >> FracBits] * m_RVolume - m_LastROutput) > (RampSampleThreshold << VolumeBits))
 #endif
			EnableRamping();
	}
	else
	{
		int16 Data = m_pData[0][m_Position >> FracBits];

 #ifdef MIXER_DSP_EFFECTS
		if (Abs((Data * m_LVolume >> VolumeBits) - m_LastLOutput) > RampSampleThreshold ||
			Abs((Data * m_RVolume >> VolumeBits) - m_LastROutput) > RampSampleThreshold)
 #else
		if (Abs(Data * m_LVolume - m_LastLOutput) > (RampSampleThreshold << VolumeBits) ||
			Abs(Data * m_RVolume - m_LastROutput) > (RampSampleThreshold << VolumeBits))
 #endif
			EnableRamping();
	}
}

#endif

// ----------------------------------------------------------------
// Name:		CVoice
// Description: None
// ----------------------------------------------------------------
CVoice::CVoice()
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
	m_PlayMode	= PLAYMODE_NORMAL;
	m_pData[0]	= 0x0;
	m_pData[1]	= 0x0;

#ifdef MIXER_STATISTICS
	m_StatsOutputLevel = 0;
	m_StatsOutputSamples = 0;
#endif

#ifdef MIXER_DSP_EFFECTS
	m_pEffect	= 0x0;
#endif

#ifdef MIXER_VOLUME_RAMPING
	m_Ramping	= false;
	m_RampStep	= 1;
	m_LastLOutput = 0;
	m_LastROutput = 0;
#endif
}

// ----------------------------------------------------------------
// Name:		~CVoice
// Description: None
// ----------------------------------------------------------------
CVoice::~CVoice()
{
#ifdef MIXER_DSP_EFFECTS
	SafeDelete(m_pEffect);
#endif
}

// ----------------------------------------------------------------
// Name:		Enable
// Description: None
// ----------------------------------------------------------------
void CVoice::Enable()
{
	if (!m_pData[0])
		return;

	m_Enabled = true;
	m_Reverse = false;

#ifdef MIXER_VOLUME_RAMPING
	EnableRetrigRamping();
#endif
}

// ----------------------------------------------------------------
// Name:		Disable
// Description: None
// ----------------------------------------------------------------
void CVoice::Disable()
{
#ifdef MIXER_DSP_EFFECTS
	if (m_pEffect)
	{
		if (!m_pEffect->IsDone(m_Position >> FracBits, m_DataLength))
			return;

		m_pEffect->Reset();
	}
#endif

	m_Enabled = false;

#ifdef MIXER_VOLUME_RAMPING
	m_LastLOutput = 0;
	m_LastROutput = 0;
#endif
}

// ----------------------------------------------------------------
// Name:		ForceDisable
// Description: None
// ----------------------------------------------------------------
void CVoice::ForceDisable()
{
	m_Enabled = false;

#ifdef MIXER_DSP_EFFECTS
	if (m_pEffect)
		m_pEffect->Reset();
#endif

#ifdef MIXER_VOLUME_RAMPING
	m_LastLOutput = 0;
	m_LastROutput = 0;
#endif
}

// ----------------------------------------------------------------
// Name:		GetPosition
// Description: None
// ----------------------------------------------------------------
int32 CVoice::GetPosition() const
{
	return int32(m_Position >> FracBits);
}

// ----------------------------------------------------------------
// Name:		GetOutputLevel
// Description: None
// ----------------------------------------------------------------
int32 CVoice::GetOutputLevel()
{
#ifdef MIXER_STATISTICS
	if (m_StatsOutputSamples == 0)
		return 0;

	int32 Output = m_StatsOutputLevel;
	int32 Samples = m_StatsOutputSamples;

#ifdef MIXER_STATISTICS
	m_StatsOutputLevel = 0;
	m_StatsOutputSamples = 0;
#endif

#ifndef MIXER_DSP_EFFECTS
	Output = Output >> VolumeBits;
#endif

	return Clamp(Output / Samples, 0, ClipMax);
#else
	return 0;
#endif
}

// ----------------------------------------------------------------
// Name:		ResetPosition
// Description: None
// ----------------------------------------------------------------
void CVoice::ResetPosition()
{
	m_Position = 0;

#ifdef MIXER_VOLUME_RAMPING
	EnableRetrigRamping();
#endif
}

// ----------------------------------------------------------------
// Name:		SetVolume
// Description: None
// ----------------------------------------------------------------
void CVoice::SetVolume(int Volume)
{
#ifdef MIXER_VOLUME_RAMPING
	if (Abs(m_Volume - Volume) > RampVolumeThreshold)
		EnableRamping();
#endif

	m_Volume = Volume;
	m_LVolume = m_Volume * (64 - m_Pan) >> 6;
	m_RVolume = m_Volume * (64 + m_Pan) >> 6;
}

// ----------------------------------------------------------------
// Name:		SetPan
// Description: None
// ----------------------------------------------------------------
void CVoice::SetPan(int Pan)
{
#ifdef MIXER_VOLUME_RAMPING
	if (Abs(m_Pan - Pan) > RampVolumeThreshold)
		EnableRamping();
#endif

	m_Pan = Pan;
	m_LVolume = m_Volume * (64 - m_Pan) >> 6;
	m_RVolume = m_Volume * (64 + m_Pan) >> 6;
}

// ----------------------------------------------------------------
// Name:		SetEffect
// Description: None
// ----------------------------------------------------------------
void CVoice::SetEffect(CMixerEffect *pEffect)
{
#ifdef MIXER_DSP_EFFECTS
	m_pEffect = pEffect;
#endif
}

// ----------------------------------------------------------------
// Name:		SetData
// Description: None
// ----------------------------------------------------------------
void CVoice::SetData(const int16 *pData0, const int16 *pData1, int Length)
{
	m_pData[0] = pData0;
	m_pData[1] = pData1;
	m_DataLength = Length;
	m_ScaledDataLength = int64(m_DataLength) << FracBits;
}

// ----------------------------------------------------------------
// Name:		SetLoopParams
// Description: None
// ----------------------------------------------------------------
void CVoice::SetLoopParams(int Start, int End)
{
	m_LoopStart = Start;
	m_LoopEnd = End;
	m_ScaledLoopStart = int64(m_LoopStart) << FracBits;
	m_ScaledLoopEnd = int64(m_LoopEnd) << FracBits;
}

// ----------------------------------------------------------------
// Name:		SetPosition
// Description: None
// ----------------------------------------------------------------
void CVoice::SetPosition(uint32 Position)
{
	if (Position >= m_DataLength)
		return;

	m_Position = int64(Position) << FracBits;

#ifdef MIXER_VOLUME_RAMPING
	EnableRetrigRamping();
#endif
}

// ----------------------------------------------------------------
// Name:		SetSampleRate
// Description: None
// ----------------------------------------------------------------
void CVoice::SetSampleRate(uint32 SampleRate)
{
	//m_Speed = (int64(SampleRate) << FracBits) / NAudioKit::GetFormat().m_SampleRate;
	m_Speed = int32(SampleRate * CSoftwareMixer::ms_SampleRateFactor >> RateHackBits); // Speed hack
}

// ----------------------------------------------------------------
// Name:		GetMonoData
// Description: None
// ----------------------------------------------------------------
void CVoice::GetMonoData(int32 &Output)
{
	if (IsStereo())
	{
		// Stereo Data
		int32 LOutput, ROutput;

#ifdef MIXER_DSP_EFFECTS
		if (m_Position < m_ScaledDataLength)
		{
			SampleStereoData(LOutput, ROutput, m_pData, m_Position);
			Output = (LOutput + ROutput) * m_Volume >> VolumeBits; // Apply Volume
		}
		else
			Output = 0;

		if (m_pEffect)
			m_pEffect->Process(Output, Output);
#else
		SampleStereoData(LOutput, ROutput, m_pData, m_Position);
		Output = (LOutput + ROutput) * m_Volume; // Apply Volume
#endif

#ifdef MIXER_STATISTICS
		m_StatsOutputLevel += Abs(Output);
		m_StatsOutputSamples++;
#endif
	}
	else
	{
		// Mono Data
#ifdef MIXER_DSP_EFFECTS
		if (m_Position < m_ScaledDataLength)
		{
			SampleMonoData(Output, m_pData[0], m_Position);
			Output = Output * m_Volume >> VolumeBits; // Apply Volume
		}
		else
			Output = 0;

		if (m_pEffect)
			m_pEffect->Process(Output, Output);
#else
		SampleMonoData(Output, m_pData[0], m_Position);
		Output = Output * m_Volume; // Apply Volume
#endif

#ifdef MIXER_STATISTICS
		m_StatsOutputLevel += Abs(Output);
		m_StatsOutputSamples++;
#endif
	}

#ifdef MIXER_VOLUME_RAMPING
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

	Step();
}

// ----------------------------------------------------------------
// Name:		GetStereoData
// Description: None
// ----------------------------------------------------------------
void CVoice::GetStereoData(int32 &LOutput, int32 &ROutput)
{
	if (IsStereo())
	{
		// Stereo Data
#ifdef MIXER_DSP_EFFECTS
		if (m_Position < m_ScaledDataLength)
		{
			SampleStereoData(LOutput, ROutput, m_pData, m_Position);

			LOutput = LOutput * m_LVolume >> VolumeBits; // Apply Volume and Pan
			ROutput = ROutput * m_RVolume >> VolumeBits; // Apply Volume and Pan
		}
		else
			LOutput = ROutput = 0;

		if (m_pEffect)
			m_pEffect->Process(LOutput, ROutput, LOutput, ROutput);
#else
		SampleStereoData(LOutput, ROutput, m_pData, m_Position);

		LOutput = LOutput * m_LVolume; // Apply Volume and Pan
		ROutput = ROutput * m_RVolume; // Apply Volume and Pan
#endif

#ifdef MIXER_STATISTICS
		m_StatsOutputLevel += Abs(LOutput + ROutput);
		m_StatsOutputSamples++;
#endif
	}
	else
	{
		// Mono Data
#ifdef MIXER_DSP_EFFECTS
		if (m_Position < m_ScaledDataLength)
		{
			int32 Data;
			SampleMonoData(Data, m_pData[0], m_Position);

			LOutput = Data * m_LVolume >> VolumeBits; // Apply Volume and Pan
			ROutput = Data * m_RVolume >> VolumeBits; // Apply Volume and Pan
		}
		else
			LOutput = ROutput = 0;

		if (m_pEffect)
			m_pEffect->Process(LOutput, ROutput, LOutput, ROutput);
#else
		int32 Data;
		SampleMonoData(Data, m_pData[0], m_Position);

		LOutput = Data * m_LVolume; // Apply Volume and Pan
		ROutput = Data * m_RVolume; // Apply Volume and Pan
#endif

#ifdef MIXER_STATISTICS
		m_StatsOutputLevel += Abs(LOutput + ROutput);
		m_StatsOutputSamples++;
#endif
	}

#ifdef MIXER_VOLUME_RAMPING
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

	Step();
}

// ----------------------------------------------------------------
// Name:		Step
// Description: None
// ----------------------------------------------------------------
void CVoice::Step()
{
	if (m_PlayMode == PLAYMODE_NORMAL)
	{
		// Normal Playback
		m_Position += m_Speed;

		if (m_Position >= m_ScaledDataLength)
			Disable();
	}
	else if (m_PlayMode == PLAYMODE_LOOP)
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
CMixerBoard::CMixerBoard(int NumVoices)
{
	FW_ASSERT(NumVoices > 0);

	m_pVoices = new CVoice [NumVoices];
	m_Gain = 0;
	m_NumVoices = NumVoices;
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CMixerBoard::~CMixerBoard()
{
	SafeArrayDelete(m_pVoices);
}

// ----------------------------------------------------------------
// Name:		GetFreeVoiceIndex
// Description: None
// ----------------------------------------------------------------
int CMixerBoard::GetFreeVoiceIndex()
{
	for (int i = 0; i < m_NumVoices; i++)
		if (!m_pVoices[i].IsEnabled())
			return i;

	return 0;
}

//////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Name:		MixMono
// Description: Mono mixing
// ----------------------------------------------------------------
void CSoftwareMixer::MixMono(int32 *pOutput, int Length, CVoice *pVoices, int NumVoices)
{
	int32 Data;
	int32 *pOut;

	for (int i = 0; i < NumVoices; i++)
	{
		if (pVoices[i].m_Enabled)
		{
#ifdef MIXER_ZEROVOL_OPT
  #ifdef MIXER_VOLUME_RAMPING
			if (!pVoices[i].m_Ramping && !pVoices[i].m_Volume)
  #else
			if (!pVoices[i].m_Volume)
  #endif
			{
				for (int j = 0; j < Length; j++)
					pVoices[i].Step();
				continue;
			}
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
}

// ----------------------------------------------------------------
// Name:		MixStereo
// Description: Stereo mixing
// ----------------------------------------------------------------
void CSoftwareMixer::MixStereo(int32 *pOutput, int Length, CVoice *pVoices, int NumVoices)
{
	int32 LData, RData;
	int32 *pOut;

	for (int i = 0; i < NumVoices; i++)
	{
		if (pVoices[i].m_Enabled)
		{
#ifdef MIXER_ZEROVOL_OPT
  #ifdef MIXER_VOLUME_RAMPING
			if (!pVoices[i].m_Ramping && !pVoices[i].m_Volume)
  #else
			if (!pVoices[i].m_Volume)
  #endif
			{
				for (int j = 0; j < Length; j += 2)
					pVoices[i].Step();
				continue;
			}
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
}

// ----------------------------------------------------------------
// Name:		Setup
// Description: None
// ----------------------------------------------------------------
void CSoftwareMixer::Setup(CAudioDevice *pAudioDevice, int NumSamples)
{
	ms_MixBuffer.SetSize(NumSamples);
	ms_pfnMixFunction = 0x0;
	ms_SampleRateFactor = (uint64(1) << (FracBits + RateHackBits)) / pAudioDevice->GetSampleRate();

	switch (pAudioDevice->GetFormat())
	{
	case FMT_MONO:
		ms_pfnMixFunction = MixMono;
		break;
	case FMT_STEREO:
		ms_pfnMixFunction = MixStereo;
		break;
	case FMT_SURROUND_5_1:
	default:
		FW_BREAKPOINT();
	}
}

// ----------------------------------------------------------------
// Name:		MixerCallback
// Description: None
// ----------------------------------------------------------------
void NFramework::NAudioKit::MixerCallback(CAudioDevice *pAudioDevice, int16 *pOutput, int Frames)
{
	#define MACRO_CALL_MEMBER(pObject, Func)  (pObject->*(pObject->Func))

	// Music player
	CMusicCallback *pMusicCallback = pAudioDevice->m_pMusicCallback;

	if (pMusicCallback)
	{
		// Sample Rate -> BPM Conversion
		static int32 Counter;

		int32 SampleRate = pAudioDevice->GetSampleRate();
		Counter += Frames * pMusicCallback->GetBPM() << 1;

		if (Counter >= SampleRate * 5)
		{
			Counter -= SampleRate * 5;
			pMusicCallback->PlayTick();
		}
	}

	// Number of samples
	int Samples = Frames * pAudioDevice->GetNumberOfChannels();

	FW_ASSERT(Samples <= CSoftwareMixer::ms_MixBuffer.GetSize());

	int32 *pMixBuffer		= CSoftwareMixer::ms_MixBuffer.GetPointer();
	int32 VolumeReduction	= pAudioDevice->m_MixVolumeReduction;
	CMixerBoard **pMixers	= pAudioDevice->m_Mixers.GetPointer();

	// Make silence
	MemFill(pMixBuffer, 0, sizeof(*pMixBuffer) * Samples);

	// Mix voices
	for (int i = pAudioDevice->m_Mixers.GetSize() - 1; i >= 0; i--)
		CSoftwareMixer::ms_pfnMixFunction(pMixBuffer, Samples, pMixers[i]->GetVoiceArray(), pMixers[i]->GetNumberOfVoices());

	// Fill output buffer
#ifdef MIXER_DSP_EFFECTS
	if (g_pGlobalPostEffect)
	{
		if (g_StreamFormat.m_NumChannels == 1)
		{
			for (int i = 0; i < Samples; i++)
			{
				g_pGlobalPostEffect->Process(pMixBuffer[i], pMixBuffer[i]);
				*pOutput++ = (int16)Clamp(pMixBuffer[i] >> VolumeReduction, ClipMin, ClipMax);
			}
		}
		else
		{
			for (int i = 0; i < Samples; i += 2)
			{
				g_pGlobalPostEffect->Process(pMixBuffer[i], pMixBuffer[i+1], pMixBuffer[i], pMixBuffer[i+1]);
				*pOutput++ = (int16)Clamp(pMixBuffer[i] >> VolumeReduction, ClipMin, ClipMax);
				*pOutput++ = (int16)Clamp(pMixBuffer[i+1] >> VolumeReduction, ClipMin, ClipMax);
			}
		}
	}
	else
		for (int i = 0; i < Samples; i++)
			*pOutput++ = (int16)Clamp(*pMixBuffer++ >> VolumeReduction, ClipMin, ClipMax);
#else
	int BitShift = VolumeReduction + VolumeBits;

	for (int i = 0; i < Samples; i++)
		*pOutput++ = (int16)Clamp(*pMixBuffer++ >> BitShift, ClipMin, ClipMax);
#endif
}
