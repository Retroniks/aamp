// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: mixer.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

// TODO: Better volume ramping code

#include <framework/base/libc.h>
#include <framework/audio/audiodevice.h>
#include "mixerdsp.h"
#include "mixer.h"

using namespace NFramework;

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

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SampleMonoData
// Description: Sample from a mono signal. Supports interpolation
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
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

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SampleStereoData
// Description: Sample from a stereo signal. Supports interpolation
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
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

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	EnableRamping
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CVoice::EnableRamping()
{
	m_bRamping = true;
	m_RampStep = 1;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	EnableRetrigRamping
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CVoice::EnableRetrigRamping()
{
	if (m_bRamping)
		return;

	// Stereo sample?
	if (IsStereo())
	{
 #ifdef MIXER_DSP
		if (FAbs((m_pData[0][m_Position >> FracBits] * m_VolumeL >> VolumeBits) - m_LastLOutput) > RampSampleThreshold ||
			FAbs((m_pData[1][m_Position >> FracBits] * m_VolumeR >> VolumeBits) - m_LastROutput) > RampSampleThreshold)
 #else
		if (FAbs(m_pData[0][m_Position >> FracBits] * m_VolumeL - m_LastLOutput) > (RampSampleThreshold << VolumeBits) ||
			FAbs(m_pData[1][m_Position >> FracBits] * m_VolumeR - m_LastROutput) > (RampSampleThreshold << VolumeBits))
 #endif
			EnableRamping();
	}
	else
	{
		int16 Data = m_pData[0][m_Position >> FracBits];

 #ifdef MIXER_DSP
		if (FAbs((Data * m_VolumeL >> VolumeBits) - m_LastLOutput) > RampSampleThreshold ||
			FAbs((Data * m_VolumeR >> VolumeBits) - m_LastROutput) > RampSampleThreshold)
 #else
		if (FAbs(Data * m_VolumeL - m_LastLOutput) > (RampSampleThreshold << VolumeBits) ||
			FAbs(Data * m_VolumeR - m_LastROutput) > (RampSampleThreshold << VolumeBits))
 #endif
			EnableRamping();
	}
}

#endif

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CVoice
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CVoice::CVoice()
{
	m_bEnabled	= false;
	m_bReverse	= false;
	m_Volume	= 128;
	m_VolumeL	= 128;
	m_VolumeR	= 128;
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

#ifdef MIXER_DSP
	m_pDSP	= 0x0;
#endif

#ifdef MIXER_VOLUME_RAMPING
	m_bRamping	= false;
	m_RampStep	= 1;
	m_LastLOutput = 0;
	m_LastROutput = 0;
#endif
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	~CVoice
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CVoice::~CVoice()
{
#ifdef MIXER_DSP
	F_SAFEDELETE(m_pDSP);
#endif
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Enable
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CVoice::Enable()
{
	if (!m_pData[0])
		return;

	m_bEnabled = true;
	m_bReverse = false;

#ifdef MIXER_VOLUME_RAMPING
	EnableRetrigRamping();
#endif
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Disable
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CVoice::Disable()
{
#ifdef MIXER_DSP
	if (m_pDSP)
	{
		if (!m_pDSP->IsDone(m_Position >> FracBits, m_DataLength))
			return;

		m_pDSP->Reset();
	}
#endif

	m_bEnabled = false;

#ifdef MIXER_VOLUME_RAMPING
	m_LastLOutput = 0;
	m_LastROutput = 0;
#endif
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ForceDisable
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CVoice::ForceDisable()
{
	m_bEnabled = false;

#ifdef MIXER_DSP
	if (m_pDSP)
		m_pDSP->Reset();
#endif

#ifdef MIXER_VOLUME_RAMPING
	m_LastLOutput = 0;
	m_LastROutput = 0;
#endif
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetPosition
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int32 CVoice::GetPosition() const
{
	return int32(m_Position >> FracBits);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetOutputLevel
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int32 CVoice::GetOutputLevel()
{
#ifdef MIXER_STATISTICS
	if (m_StatsOutputSamples == 0)
		return 0;

	uint64 Output = m_StatsOutputLevel;
	uint16 Samples = m_StatsOutputSamples;

	m_StatsOutputLevel = 0;
	m_StatsOutputSamples = 0;

  #ifndef MIXER_DSP
	Output = Output >> VolumeBits;
  #endif

	return Clamp(Output / Samples, 0, ClipMax);
#else
	return 0;
#endif
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ResetPosition
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CVoice::ResetPosition()
{
	m_Position = 0;

#ifdef MIXER_VOLUME_RAMPING
	EnableRetrigRamping();
#endif
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetVolume
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CVoice::SetVolume(int Volume)
{
#ifdef MIXER_VOLUME_RAMPING
	if (FAbs(m_Volume - Volume) > RampVolumeThreshold)
		EnableRamping();
#endif

	m_Volume = Volume;
	m_VolumeL = m_Volume * (64 - m_Pan) >> 6;
	m_VolumeR = m_Volume * (64 + m_Pan) >> 6;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetPan
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CVoice::SetPan(int Pan)
{
#ifdef MIXER_VOLUME_RAMPING
	if (FAbs(m_Pan - Pan) > RampVolumeThreshold)
		EnableRamping();
#endif

	m_Pan = Pan;
	m_VolumeL = m_Volume * (64 - m_Pan) >> 6;
	m_VolumeR = m_Volume * (64 + m_Pan) >> 6;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetEffect
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CVoice::SetEffect(CMixerDSP *pEffect)
{
#ifdef MIXER_DSP
	m_pDSP = pEffect;
#endif
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetData
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CVoice::SetData(const int16 *pData0, const int16 *pData1, int Length)
{
	m_pData[0] = pData0;
	m_pData[1] = pData1;
	m_DataLength = Length;
	m_ScaledDataLength = int64(m_DataLength) << FracBits;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetLoopParams
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CVoice::SetLoopParams(int Start, int End)
{
	m_LoopStart = Start;
	m_LoopEnd = End;
	m_ScaledLoopStart = int64(m_LoopStart) << FracBits;
	m_ScaledLoopEnd = int64(m_LoopEnd) << FracBits;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetPosition
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CVoice::SetPosition(uint32 Position)
{
	if (Position >= m_DataLength)
		return;

	m_Position = int64(Position) << FracBits;

#ifdef MIXER_VOLUME_RAMPING
	EnableRetrigRamping();
#endif
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetSampleRate
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CVoice::SetSampleRate(uint32 SampleRate)
{
	//m_Speed = (int64(SampleRate) << FracBits) / GetFormat().m_SampleRate;
	m_Speed = int32(SampleRate * ms_pMixer->m_SampleRateFactor >> RateHackBits); // Speed hack
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetMonoData
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CVoice::GetMonoData(int32 &Output)
{
	if (IsStereo())
	{
		// Stereo Data
		int32 LOutput, ROutput;

#ifdef MIXER_DSP
		if (m_Position < m_ScaledDataLength)
		{
			SampleStereoData(LOutput, ROutput, m_pData, m_Position);
			Output = (LOutput + ROutput) * m_Volume >> VolumeBits; // Apply Volume
		}
		else
			Output = 0;

		if (m_pDSP)
			m_pDSP->Process(Output, Output);
#else
		SampleStereoData(LOutput, ROutput, m_pData, m_Position);
		Output = (LOutput + ROutput) * m_Volume; // Apply Volume
#endif

#ifdef MIXER_STATISTICS
		m_StatsOutputLevel += FAbs(Output);
		m_StatsOutputSamples++;
#endif
	}
	else
	{
		// Mono Data
#ifdef MIXER_DSP
		if (m_Position < m_ScaledDataLength)
		{
			SampleMonoData(Output, m_pData[0], m_Position);
			Output = Output * m_Volume >> VolumeBits; // Apply Volume
		}
		else
			Output = 0;

		if (m_pDSP)
			m_pDSP->Process(Output, Output);
#else
		SampleMonoData(Output, m_pData[0], m_Position);
		Output = Output * m_Volume; // Apply Volume
#endif

#ifdef MIXER_STATISTICS
		m_StatsOutputLevel += FAbs(Output);
		m_StatsOutputSamples++;
#endif
	}

#ifdef MIXER_VOLUME_RAMPING
	if (m_bRamping)
	{
		// Interpolate
		Output = m_LastLOutput + ((Output - m_LastLOutput) * m_RampStep >> RampBits);

		if (++m_RampStep >= RampSteps)
		{
			m_LastLOutput = Output;
			m_bRamping = false;
		}
	}
	else
		m_LastLOutput = Output;
#endif

	Step();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetStereoData
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CVoice::GetStereoData(int32 &LOutput, int32 &ROutput)
{
	if (IsStereo())
	{
		// Stereo Data
#ifdef MIXER_DSP
		if (m_Position < m_ScaledDataLength)
		{
			SampleStereoData(LOutput, ROutput, m_pData, m_Position);

			LOutput = LOutput * m_VolumeL >> VolumeBits; // Apply Volume and Pan
			ROutput = ROutput * m_VolumeR >> VolumeBits; // Apply Volume and Pan
		}
		else
			LOutput = ROutput = 0;

		if (m_pDSP)
			m_pDSP->Process(LOutput, ROutput, LOutput, ROutput);
#else
		SampleStereoData(LOutput, ROutput, m_pData, m_Position);

		LOutput = LOutput * m_VolumeL; // Apply Volume and Pan
		ROutput = ROutput * m_VolumeR; // Apply Volume and Pan
#endif

#ifdef MIXER_STATISTICS
		m_StatsOutputLevel += FAbs(LOutput + ROutput);
		m_StatsOutputSamples++;
#endif
	}
	else
	{
		// Mono Data
#ifdef MIXER_DSP
		if (m_Position < m_ScaledDataLength)
		{
			int32 Data;
			SampleMonoData(Data, m_pData[0], m_Position);

			LOutput = Data * m_VolumeL >> VolumeBits; // Apply Volume and Pan
			ROutput = Data * m_VolumeR >> VolumeBits; // Apply Volume and Pan
		}
		else
			LOutput = ROutput = 0;

		if (m_pDSP)
			m_pDSP->Process(LOutput, ROutput, LOutput, ROutput);
#else
		int32 Data;
		SampleMonoData(Data, m_pData[0], m_Position);

		LOutput = Data * m_VolumeL; // Apply Volume and Pan
		ROutput = Data * m_VolumeR; // Apply Volume and Pan
#endif

#ifdef MIXER_STATISTICS
		m_StatsOutputLevel += FAbs(LOutput + ROutput);
		m_StatsOutputSamples++;
#endif
	}

#ifdef MIXER_VOLUME_RAMPING
	if (m_bRamping)
	{
		// Interpolate
		LOutput = m_LastLOutput + ((LOutput - m_LastLOutput) * m_RampStep >> RampBits);
		ROutput = m_LastROutput + ((ROutput - m_LastROutput) * m_RampStep >> RampBits);

		if (++m_RampStep >= RampSteps)
		{
			m_LastLOutput = LOutput;
			m_LastROutput = ROutput;
			m_bRamping = false;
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

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Step
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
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
		if (m_bReverse)
		{
			m_Position -= m_Speed;

			if (m_Position < m_ScaledLoopStart)
			{
				m_Position = m_ScaledLoopStart + (m_ScaledLoopStart - m_Position);
				m_bReverse = !m_bReverse;
			}
		}
		else
		{
			m_Position += m_Speed;

			if (m_Position >= m_ScaledLoopEnd)
			{
				m_Position = m_ScaledLoopEnd - (m_Position - m_ScaledLoopEnd);
				m_bReverse = !m_bReverse;
			}
		}
	}
}



// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CVoicePool
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CVoicePool::CVoicePool(int nVoices)
{
	F_ASSERT(nVoices > 0);

	m_pVoices = FNew CVoice [nVoices];
	m_nVoices = nVoices;
	m_Gain = 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	~CVoicePool
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CVoicePool::~CVoicePool()
{
	F_SAFEARRAYDELETE(m_pVoices);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetFreeVoiceIndex
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int CVoicePool::GetFreeVoiceIndex()
{
	for (int i = 0; i < m_nVoices; i++)
		if (!m_pVoices[i].IsEnabled())
			return i;

	return 0;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CSoftwareMixer
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
NFramework::CSoftwareMixer::CSoftwareMixer()
{
	m_SampleRateFactor = 0;
	m_pfnMixFunction = 0x0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	~CSoftwareMixer
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
NFramework::CSoftwareMixer::~CSoftwareMixer()
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	MixStereo
// Description: Stereo mixing
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CSoftwareMixer::MixStereo(int32 *pOutput, int Length, CVoice *pVoices, int nVoices)
{
	int32 LData, RData;
	int32 *pOut;

	for (int i = 0; i < nVoices; i++)
	{
		if (pVoices[i].m_bEnabled)
		{
#ifdef MIXER_ZEROVOL_OPT
  #ifdef MIXER_VOLUME_RAMPING
			if (!pVoices[i].m_bRamping && !pVoices[i].m_Volume)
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

				if (!pVoices[i].m_bEnabled)
					break;
			}
		}
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Init
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CSoftwareMixer::Init(CAudioDevice *pAudioDevice, int nSamples)
{
	m_MixBuffer.SetSize(nSamples);
	m_pfnMixFunction = 0x0;
	m_SampleRateFactor = (uint64(1) << (FracBits + RateHackBits)) / pAudioDevice->GetSampleRate();

	switch (pAudioDevice->GetFormat())
	{
		case AD_FMT_STEREO:
			m_pfnMixFunction = &CSoftwareMixer::MixStereo;
			break;
		default:
			F_BREAKPOINT;
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	MixerCallback
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::MixerCallback(CAudioDevice *pAudioDevice, int16 *pOutput, int nFrames)
{
	// Music player
	CMusicCallback *pMusicCallback = pAudioDevice->m_pMusicCallback;

	if (pMusicCallback)
	{
		// Sample Rate -> BPM conversion
		static int32 Counter;

		int32 SampleRate = pAudioDevice->GetSampleRate();
		Counter += nFrames * pMusicCallback->GetBPM() << 1;

		if (Counter >= SampleRate * 5)
		{
			Counter -= SampleRate * 5;
			pMusicCallback->PlayTick();
		}
	}

	// Number of samples
	int nSamples = nFrames * pAudioDevice->GetNumberOfChannels();

	F_ASSERT(nSamples <= CSoftwareMixer::m_MixBuffer.GetSize());

	int32 *pMixBuffer		= CSoftwareMixer::m_MixBuffer.GetPtr();
	int32 VolumeReduction	= pAudioDevice->m_MixVolumeReduction;
	CVoicePool **ppMixers	= pAudioDevice->m_Mixers.GetPtr();

	// Make silence
	FMemZero(pMixBuffer, sizeof(*pMixBuffer) * nSamples);

	// Mix voices
	for (int i = pAudioDevice->m_Mixers.GetSize(); i--;)
		CSoftwareMixer::m_pfnMixFunction(pMixBuffer, nSamples, ppMixers[i]->GetVoiceArray(), ppMixers[i]->GetNumberOfVoices());

	// Fill output buffer
#ifdef MIXER_DSP
	/*
	if (g_pGlobalPostEffect)
	{
		if (g_StreamFormat.m_NumChannels == 1)
		{
			for (int i = 0; i < nSamples; i++)
			{
				g_pGlobalPostEffect->Process(pMixBuffer[i], pMixBuffer[i]);
				*pOutput++ = (int16)Clamp(pMixBuffer[i] >> VolumeReduction, ClipMin, ClipMax);
			}
		}
		else
		{
			for (int i = 0; i < nSamples; i += 2)
			{
				g_pGlobalPostEffect->Process(pMixBuffer[i], pMixBuffer[i+1], pMixBuffer[i], pMixBuffer[i+1]);
				*pOutput++ = (int16)Clamp(pMixBuffer[i] >> VolumeReduction, ClipMin, ClipMax);
				*pOutput++ = (int16)Clamp(pMixBuffer[i+1] >> VolumeReduction, ClipMin, ClipMax);
			}
		}
	}
	else
	*/
		for (int i = 0; i < nSamples; i++)
			*pOutput++ = (int16)Clamp(*pMixBuffer++ >> VolumeReduction, ClipMin, ClipMax);
#else
	int BitShift = VolumeReduction + VolumeBits;

	for (int i = 0; i < nSamples; i++)
		*pOutput++ = (int16)Clamp(*pMixBuffer++ >> BitShift, ClipMin, ClipMax);
#endif
}
