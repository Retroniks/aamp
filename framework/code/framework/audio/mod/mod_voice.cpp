// ----------------------------------------------------------------
// File: mod_voice.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/audio/base/audiodrv.h>
#include <framework/audio/base/audioutil.h>
#include <framework/audio/base/mixer/mixer.h>
#include <framework/audio/base/mixer/submixvoice.h>
#include "replayer/mod_waveform.h"
#include "mod_voice.h"

// Voice flags
enum FVoiceFlags
{
	F_VOICEFLAG_PLAYING		= F_BIT(0), // Currently playing
	F_VOICEFLAG_STOPPING	= F_BIT(1),	// Pending stop (fading out)
	F_VOICEFLAG_REVERSE		= F_BIT(2), // Is playing in reverse
	F_VOICEFLAG_CAN_RESUME	= F_BIT(3), // Was stopped and can be resumed
};

// Constants
const auto F_MIXER_FRACTION_MASK = (1UL << F_AUDIO_MIXER_FRACTION_BITS) - 1;
const auto F_MIXER_FRACTION_RCP = 1.0f / float32(1UL << F_AUDIO_MIXER_FRACTION_BITS);
const auto F_MIXER_RAMP_SENSITIVITY = 1024;
const auto F_MIXER_RAMP_DURATION = 170.0f;

// ----------------------------------------------------------------
// Function:	SampleMonoWaveform
// Description:	Sample a mono waveform
// ----------------------------------------------------------------
F_INLINE float32 SampleMonoWaveform(const int16* pData, const int64 Position)
{
	return float32(pData[Position >> F_AUDIO_MIXER_FRACTION_BITS]) * (1.0f / 0x8000);
}

// ----------------------------------------------------------------
// Function:	SampleMonoWaveformCubic
// Description:	Sample a mono waveform with cubic interpolation
// ----------------------------------------------------------------
F_INLINE float32 SampleMonoWaveformCubic(const int16* pData, const int64 Position)
{
	const int iSample = int(Position >> F_AUDIO_MIXER_FRACTION_BITS);
	const float32 Fraction = float32(Position & F_MIXER_FRACTION_MASK) * F_MIXER_FRACTION_RCP;

	const int s0 = pData[FMax(0, iSample - 1)];
	const int s1 = pData[iSample];
	const int s2 = pData[iSample + 1];
	const int s3 = pData[iSample + 2];

	// Hermite polynomial
	const float32 a = (3.0f * (s1 - s2) - s0 + s3) * 0.5f;
	const float32 b = 2.0f * s2 + s0 - (5.0f * s1 + s3) * 0.5f;
	const float32 c = (s2 - s0) * 0.5f;

	float32 Interpolated;
	Interpolated = a * Fraction + b;
	Interpolated = Interpolated * Fraction + c;
	Interpolated = Interpolated * Fraction + s1;
	Interpolated *= 1.0f / 0x8000;

	return Interpolated;
}

// ----------------------------------------------------------------
// Function:	RampVolume
// Description:	N/A
// ----------------------------------------------------------------
F_INLINE void RampVolume(float32& rCurrent, float32 Target, float32 Speed)
{
	if (Target > rCurrent)
		rCurrent = FMin(Target, rCurrent + Speed);
	else if (Target < rCurrent)
		rCurrent = FMax(Target, rCurrent - Speed);
}

// ----------------------------------------------------------------
// Function:	StepLoopNone
// Description:	N/A
// ----------------------------------------------------------------
F_INLINE void StepLoopNone(int64& rPosition, uint8& rFlags, const int64 Speed, const int64 WaveformEnd)
{
	rPosition += Speed;

	if (rPosition >= WaveformEnd)
		rFlags &= ~F_VOICEFLAG_PLAYING;
}

// ----------------------------------------------------------------
// Function:	StepLoopForward
// Description:	N/A
// ----------------------------------------------------------------
F_INLINE void StepLoopForward(int64& rPosition, const int64 Speed, const int64& LoopStart, const int64& LoopEnd)
{
	rPosition += Speed;

	while (rPosition >= LoopEnd)
		rPosition -= LoopEnd - LoopStart;
}

// ----------------------------------------------------------------
// Function:	StepLoopBidirectional
// Description:	N/A
// ----------------------------------------------------------------
F_INLINE void StepLoopBidirectional(int64& rPosition, uint8& rFlags, const int64 Speed, const int64& LoopStart, const int64& LoopEnd)
{
	if (rFlags & F_VOICEFLAG_REVERSE)
	{
		rPosition -= Speed;

		if (rPosition < LoopStart)
		{
			rPosition = LoopStart + (LoopStart - rPosition);
			rFlags &= ~F_VOICEFLAG_REVERSE;
		}
	}
	else
	{
		rPosition += Speed;

		if (rPosition >= LoopEnd)
		{
			rPosition = LoopEnd - (rPosition - LoopEnd);
			rFlags |= F_VOICEFLAG_REVERSE;
		}
	}
}

#define F_MIX_BEGIN						while ((Flags & F_VOICEFLAG_PLAYING) && nFrames--) \
										{
#define F_MIX_SAMPLE_MONO					Sample = SampleMonoWaveform(pWaveformData, Position);
#define F_MIX_SAMPLE_MONO_CUBIC				Sample = SampleMonoWaveformCubic(pWaveformData, Position);
#define F_MIX_RUN_ENVELOPE					MixInfo.m_MeanSquareFollower.Run(Sample*Sample, MeanSquareEnvelope);
#define F_MIX_RAMP_ON						RampVolume(CurrentVolumeL, TargetVolumeL, RampSpeed); \
											RampVolume(CurrentVolumeR, TargetVolumeR, RampSpeed);
#define F_MIX_RAMP_OFF
#define F_MIX_OUTPUT						*pBuffer++ += Sample * CurrentVolumeL * OuterVolume; \
											*pBuffer++ += Sample * CurrentVolumeR * OuterVolume;
#define F_MIX_STEP_LOOP_NONE				StepLoopNone(Position, Flags, Speed, WaveformEnd);
#define F_MIX_STEP_LOOP_FORWARD				StepLoopForward(Position, Speed, LoopStart, LoopEnd);
#define F_MIX_STEP_LOOP_BIDIRECTIONAL		StepLoopBidirectional(Position, Flags, Speed, LoopStart, LoopEnd);
#define F_MIX_END						}

#define F_MIX(FUNCTION, LOOP, RAMP)		F_MIX_BEGIN \
										F_MIX_SAMPLE_##FUNCTION \
										F_MIX_RUN_ENVELOPE \
										F_MIX_##RAMP \
										F_MIX_OUTPUT \
										F_MIX_STEP_##LOOP \
										F_MIX_END

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	Start
// Description:	N/A
// ----------------------------------------------------------------
bool FModuleVoice::Start(uint SampleOffset)
{
	if (!m_pWaveform || SampleOffset >= m_pWaveform->GetNumSamples())
		return false;

	m_Position = int64(SampleOffset) << F_AUDIO_MIXER_FRACTION_BITS;
	m_Flags = F_VOICEFLAG_PLAYING;

	const bool bVolumeRamp = SampleOffset > 0 || FMath::Abs(m_pWaveform->GetPCM()[SampleOffset]) > F_MIXER_RAMP_SENSITIVITY;

	if (bVolumeRamp)
	{
		// Start with volume ramping
		FMemory::Zero(m_aCurrentVolume);
	}
	else
	{
		// Start with full volume
		FMemory::Copy(m_aCurrentVolume, m_aVolume);
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	Stop
// Description:	N/A
// ----------------------------------------------------------------
bool FModuleVoice::Stop()
{
	if (m_Flags & F_VOICEFLAG_PLAYING)
	{
		m_ResumeFlags = m_Flags;
		m_ResumePosition = m_Position;
		m_MeanSquareEnvelope = 0.0f;

		if (m_aCurrentVolume[0] < FAudioUtil::ms_Silence_Linear && m_aCurrentVolume[1] < FAudioUtil::ms_Silence_Linear)
			m_Flags &= ~(F_VOICEFLAG_PLAYING | F_VOICEFLAG_STOPPING);
		else
			m_Flags |= F_VOICEFLAG_STOPPING;

		m_Flags |= F_VOICEFLAG_CAN_RESUME;

		return true;
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	Resume
// Description:	N/A
// ----------------------------------------------------------------
bool FModuleVoice::Resume()
{
	if (m_Flags & F_VOICEFLAG_CAN_RESUME)
	{
		F_ASSERT(m_ResumePosition != -1);

		m_Flags = m_ResumeFlags & ~F_VOICEFLAG_CAN_RESUME;
		m_Position = m_ResumePosition;
		m_ResumePosition = -1;

		return true;
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	SetWaveform
// Description:	N/A
// ----------------------------------------------------------------
void FModuleVoice::SetWaveform(const FModuleWaveform* pWaveform)
{
	m_pWaveform = pWaveform;
	m_LoopStart = int64(pWaveform->GetLoopStart()) << F_AUDIO_MIXER_FRACTION_BITS;
	m_LoopEnd = int64(pWaveform->GetLoopEnd()) << F_AUDIO_MIXER_FRACTION_BITS;
	m_WaveformEnd = int64(pWaveform->GetNumSamples()) << F_AUDIO_MIXER_FRACTION_BITS;
}

// ----------------------------------------------------------------
// Function:	SetInterpolation
// Description:	N/A
// ----------------------------------------------------------------
void FModuleVoice::SetInterpolation(bool bInterpolation)
{
	m_bInterpolation.store(bInterpolation, std::memory_order_relaxed);
}

// ----------------------------------------------------------------
// Function:	IsPlaying
// Description:	N/A
// ----------------------------------------------------------------
bool FModuleVoice::IsPlaying() const
{
	return (m_Flags & F_VOICEFLAG_PLAYING) != 0;
}

// ----------------------------------------------------------------
// Function:	Reset
// Description:	N/A
// ----------------------------------------------------------------
void FModuleVoice::Reset(const FAudioMixInfo&)
{
}

// ----------------------------------------------------------------
// Function:	Mix
// Description:	N/A
// ----------------------------------------------------------------
void FModuleVoice::Mix(const FAudioMixInfo& MixInfo, float32 OuterVolume)
{
	F_ASSERT(MixInfo.m_nChannels == 2);

	if ((m_Flags & F_VOICEFLAG_PLAYING) == 0)
		return;

	const bool bStopping = (m_Flags & F_VOICEFLAG_STOPPING) != 0;
	auto nFrames = MixInfo.m_nFrames;
	auto pBuffer = MixInfo.m_pBuffer;
	auto CurrentVolumeL = m_aCurrentVolume[0];
	auto CurrentVolumeR = m_aCurrentVolume[1];
	auto MeanSquareEnvelope = m_MeanSquareEnvelope;

	if (bStopping && CurrentVolumeL < FAudioUtil::ms_Silence_Linear && CurrentVolumeR < FAudioUtil::ms_Silence_Linear)
	{
		m_Flags &= ~(F_VOICEFLAG_PLAYING | F_VOICEFLAG_STOPPING);
		return;
	}

	if (m_SampleRate > 0)
	{
		m_Speed = int32(m_SampleRate * MixInfo.m_SampleRateRcpI64 >> F_AUDIO_MIXER_SAMPLE_RATE_RCP_BITS);
		m_SampleRate = 0;
	}

	if (m_bMute)
		OuterVolume = 0.0f;

	const auto* pWaveformData = m_pWaveform->GetPCM();
	const auto TargetVolumeL = bStopping ? 0.0f : m_aVolume[0];
	const auto TargetVolumeR = bStopping ? 0.0f : m_aVolume[1];
	const auto WaveformEnd = m_WaveformEnd;
	const auto LoopStart = m_LoopStart;
	const auto LoopEnd = m_LoopEnd;
	const auto Speed = m_Speed;
	const auto RampSpeed = F_MIXER_RAMP_DURATION * MixInfo.m_SampleRateRcp;
	const bool bRamping = CurrentVolumeL != TargetVolumeL || CurrentVolumeR != TargetVolumeR;
	auto Position = m_Position;
	auto Flags = m_Flags;
	float32 Sample;

	if (m_bInterpolation.load(std::memory_order_relaxed))
	{
		switch (m_pWaveform->GetLoopMode())
		{
		case FModuleWaveform::LOOP_NONE:			if (bRamping) { F_MIX(MONO_CUBIC, LOOP_NONE, RAMP_ON);			} else { F_MIX(MONO_CUBIC, LOOP_NONE, RAMP_OFF);			} break;
		case FModuleWaveform::LOOP_FORWARD:			if (bRamping) { F_MIX(MONO_CUBIC, LOOP_FORWARD, RAMP_ON);		} else { F_MIX(MONO_CUBIC, LOOP_FORWARD, RAMP_OFF);			} break;
		case FModuleWaveform::LOOP_BIDIRECTIONAL:	if (bRamping) { F_MIX(MONO_CUBIC, LOOP_BIDIRECTIONAL, RAMP_ON);	} else { F_MIX(MONO_CUBIC, LOOP_BIDIRECTIONAL, RAMP_OFF);	} break;
		}
	}
	else
	{
		switch (m_pWaveform->GetLoopMode())
		{
		case FModuleWaveform::LOOP_NONE:			if (bRamping) { F_MIX(MONO, LOOP_NONE, RAMP_ON);				} else { F_MIX(MONO, LOOP_NONE, RAMP_OFF);			} break;
		case FModuleWaveform::LOOP_FORWARD:			if (bRamping) { F_MIX(MONO, LOOP_FORWARD, RAMP_ON);				} else { F_MIX(MONO, LOOP_FORWARD, RAMP_OFF);		} break;
		case FModuleWaveform::LOOP_BIDIRECTIONAL:	if (bRamping) { F_MIX(MONO, LOOP_BIDIRECTIONAL, RAMP_ON);		} else { F_MIX(MONO, LOOP_BIDIRECTIONAL, RAMP_OFF);	} break;
		}
	}

	m_MeanSquareEnvelope = MeanSquareEnvelope;
	m_aCurrentVolume[0] = CurrentVolumeL;
	m_aCurrentVolume[1] = CurrentVolumeR;
	m_Position = Position;
	m_Flags = Flags;
}
