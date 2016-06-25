// ----------------------------------------------------------------
// File: voice.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/cpu/v128.h>
#include <framework/audio/audiodrv.h>
#include <framework/audio/audioutil.h>
#include "waveform.h"
#include "submixvoice.h"
#include "voice.h"

// Configuration
#define MIXER_INTERPOLATION

// Voice flags
enum FVoiceFlags
{
	F_VOICEFLAG_PLAYING		= F_BIT(0), // Currently playing
	F_VOICEFLAG_STOPPING	= F_BIT(1),	// Pending stop (fading out)
	F_VOICEFLAG_REVERSE		= F_BIT(2), // Is playing in reverse
	F_VOICEFLAG_CAN_RESUME	= F_BIT(3), // Was stopped and can be resumed
};

// Constants
const int F_MIXER_FRACTION_BITS = 24;
const int F_MIXER_FRACTION_MASK = (1UL << F_MIXER_FRACTION_BITS) - 1;
const int F_MIXER_SAMPLE_RATE_RCP_BITS = 32;
const fp32 F_MIXER_VOLUME_SILENCE = FAudioUtil::ConvertdB2Linear(-100.0f);
const fp32 F_MIXER_VOLUME_RAMP_SPEED = 1.0f / 256.0f;

// ----------------------------------------------------------------
// Function:	SampleMonoWaveform
// Description: Sample a mono waveform. Supports interpolation
// ----------------------------------------------------------------
F_FORCEINLINE static fp32 SampleMonoWaveform(const int16* pData, const int64& Position)
{
#ifdef MIXER_INTERPOLATION
	const int iSample = int(Position >> F_MIXER_FRACTION_BITS);
	const int Weight = int(Position & F_MIXER_FRACTION_MASK);
	const int Data0 = pData[iSample];
	const int Data1 = pData[iSample + 1];
	const int Interpolated = Data0 + int(int64(Data1 - Data0) * Weight >> F_MIXER_FRACTION_BITS);

	return fp32(Interpolated) * (1.0f / 0x8000);
#else
	return fp32(pData[Position >> F_MIXER_FRACTION_BITS]) * (1.0f / 0x8000);
#endif
}

// ----------------------------------------------------------------
// Function:	RampVolume
// Description: N/A
// ----------------------------------------------------------------
F_FORCEINLINE static void RampVolume(fp32& rCurrent, fp32 Target, fp32 Speed)
{
	if (Target > rCurrent)
		rCurrent = FMin(Target, rCurrent + Speed);
	else if (Target < rCurrent)
		rCurrent = FMax(Target, rCurrent - Speed);
}

// ----------------------------------------------------------------
// Function:	StepOneShot
// Description: N/A
// ----------------------------------------------------------------
F_FORCEINLINE void StepOneShot(int64& rPosition, uint8& rFlags, const int64 Speed, const int64 End)
{
	rPosition += Speed;

	if (rPosition >= End)
		rFlags &= ~F_VOICEFLAG_PLAYING;
}

// ----------------------------------------------------------------
// Function:	StepLoopForward
// Description: N/A
// ----------------------------------------------------------------
F_FORCEINLINE void StepLoopForward(int64& rPosition, const int64 Speed, const int64& LoopStart, const int64& LoopEnd)
{
	rPosition += Speed;

	while (rPosition >= LoopEnd)
		rPosition -= LoopEnd - LoopStart;
}

// ----------------------------------------------------------------
// Function:	StepLoopPingPong
// Description: N/A
// ----------------------------------------------------------------
F_FORCEINLINE void StepLoopPingPong(int64& rPosition, uint8& rFlags, const int64 Speed, const int64& LoopStart, const int64& LoopEnd)
{
	// Ping-pong looped playback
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
										{ \
											Sample = SampleMonoWaveform(pWaveformData, Position);
#define F_MIX_RAMP_VOLUME					RampVolume(CurrentVolumeL, TargetVolumeL, F_MIXER_VOLUME_RAMP_SPEED); \
											RampVolume(CurrentVolumeR, TargetVolumeR, F_MIXER_VOLUME_RAMP_SPEED);
#define F_MIX_OUTPUT						*pBuffer++ += Sample * CurrentVolumeL; \
											*pBuffer++ += Sample * CurrentVolumeR;
#define F_MIX_STEP_ONE_SHOT					StepOneShot(Position, Flags, Speed, End);
#define F_MIX_STEP_LOOP_FORWARD				StepLoopForward(Position, Speed, LoopStart, LoopEnd);
#define F_MIX_STEP_LOOP_PING_PONG			StepLoopPingPong(Position, Flags, Speed, LoopStart, LoopEnd);
#define F_MIX_END						}

#define F_MIX_ONE_SHOT					F_MIX_BEGIN \
										F_MIX_OUTPUT \
										F_MIX_STEP_ONE_SHOT \
										F_MIX_END

#define F_MIX_LOOP_FORWARD				F_MIX_BEGIN \
										F_MIX_OUTPUT \
										F_MIX_STEP_LOOP_FORWARD \
										F_MIX_END

#define F_MIX_LOOP_PING_PONG			F_MIX_BEGIN \
										F_MIX_OUTPUT \
										F_MIX_STEP_LOOP_PING_PONG \
										F_MIX_END

#define F_MIX_ONE_SHOT_RAMP				F_MIX_BEGIN \
										F_MIX_RAMP_VOLUME \
										F_MIX_OUTPUT \
										F_MIX_STEP_ONE_SHOT \
										F_MIX_END

#define F_MIX_LOOP_FORWARD_RAMP			F_MIX_BEGIN \
										F_MIX_RAMP_VOLUME \
										F_MIX_OUTPUT \
										F_MIX_STEP_LOOP_FORWARD \
										F_MIX_END

#define F_MIX_LOOP_PING_PONG_RAMP		F_MIX_BEGIN \
										F_MIX_RAMP_VOLUME \
										F_MIX_OUTPUT \
										F_MIX_STEP_LOOP_PING_PONG \
										F_MIX_END

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	FVoice
// Description: N/A
// ----------------------------------------------------------------
FVoice::FVoice(FSubmixVoice* pSend, int MixingSampleRate)
{
	F_ASSERT(pSend != nullptr);

	m_pSend = pSend;
	m_pWaveform = nullptr;
	m_MixingSampleRateRcp = (uint64(1) << (F_MIXER_FRACTION_BITS + F_MIXER_SAMPLE_RATE_RCP_BITS)) / MixingSampleRate;
	m_Position = 0;
	m_ResumePosition = -1;
	m_Speed = 0;
	m_SampleRate = 0;
	m_Flags = 0;

	m_VolumeL = 0.0f;
	m_VolumeR = 0.0f;
	m_CurrentVolumeL = 0.0f;
	m_CurrentVolumeR = 0.0f;

	m_ScaledDataLength = 0;
	m_ScaledLoopStart = 0;
	m_ScaledLoopEnd = 0;

	pSend->Add(this);
}

// ----------------------------------------------------------------
// Function:	~FVoice
// Description: N/A
// ----------------------------------------------------------------
FVoice::~FVoice()
{
	m_pSend->Remove(this);
}

// ----------------------------------------------------------------
// Function:	Start
// Description: N/A
// ----------------------------------------------------------------
bool FVoice::Start(uint SampleOffset)
{
	if (!m_pWaveform || SampleOffset >= m_pWaveform->GetNumSamples())
		return false;

	m_Position = int64(SampleOffset) << F_MIXER_FRACTION_BITS;
	m_Flags = F_VOICEFLAG_PLAYING;

	if (SampleOffset == 0)
	{
		// Start with full volume
		m_CurrentVolumeL = m_VolumeL;
		m_CurrentVolumeR = m_VolumeR;
	}
	else
	{
		// Start with volume ramping
		m_CurrentVolumeL = 0.0f;
		m_CurrentVolumeR = 0.0f;
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	Stop
// Description: N/A
// ----------------------------------------------------------------
bool FVoice::Stop()
{
	if (m_Flags & F_VOICEFLAG_PLAYING)
	{
		if (m_CurrentVolumeL < F_MIXER_VOLUME_SILENCE && m_CurrentVolumeR < F_MIXER_VOLUME_SILENCE)
			m_Flags &= ~(F_VOICEFLAG_PLAYING | F_VOICEFLAG_STOPPING);
		else
			m_Flags |= F_VOICEFLAG_STOPPING;

		m_Flags |= F_VOICEFLAG_CAN_RESUME;
		m_ResumePosition = m_Position;

		return true;
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	Resume
// Description: N/A
// ----------------------------------------------------------------
bool FVoice::Resume()
{
	if (m_Flags & F_VOICEFLAG_CAN_RESUME)
	{
		F_ASSERT(m_ResumePosition != - 1);

		m_Flags |= F_VOICEFLAG_PLAYING;
		m_Flags &= ~F_VOICEFLAG_CAN_RESUME;
		m_Position = m_ResumePosition;
		m_ResumePosition = -1;

		return true;
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	SetVolume
// Description: N/A
// ----------------------------------------------------------------
void FVoice::SetVolume(fp32 Left, fp32 Right)
{
	m_VolumeL = Left;
	m_VolumeR = Right;
}

// ----------------------------------------------------------------
// Function:	SetSampleRate
// Description: N/A
// ----------------------------------------------------------------
void FVoice::SetSampleRate(uint SampleRate)
{
	if (SampleRate != m_SampleRate)
	{
		m_SampleRate = SampleRate;
		m_Speed = int32(SampleRate * m_MixingSampleRateRcp >> F_MIXER_SAMPLE_RATE_RCP_BITS);
	}
}

// ----------------------------------------------------------------
// Function:	SetWaveform
// Description: N/A
// ----------------------------------------------------------------
void FVoice::SetWaveform(const FWaveform* pWaveform)
{
	m_pWaveform = pWaveform;
	m_ScaledLoopStart = int64(pWaveform->GetLoopStart()) << F_MIXER_FRACTION_BITS;
	m_ScaledLoopEnd = int64(pWaveform->GetLoopEnd()) << F_MIXER_FRACTION_BITS;
	m_ScaledDataLength = int64(pWaveform->GetNumSamples()) << F_MIXER_FRACTION_BITS;
}

// ----------------------------------------------------------------
// Function:	IsPlaying
// Description: N/A
// ----------------------------------------------------------------
bool FVoice::IsPlaying() const
{
	return (m_Flags & F_VOICEFLAG_PLAYING) != 0;
}

// ----------------------------------------------------------------
// Function:	Mix
// Description: N/A
// ----------------------------------------------------------------
void FVoice::Mix(fp32* pBuffer, int nFrames, int nSamples, int nChannels)
{
	F_ASSERT(nChannels == 2);

	if ((m_Flags & F_VOICEFLAG_PLAYING) == 0)
		return;

	const bool bStopping = (m_Flags & F_VOICEFLAG_STOPPING) != 0;
	auto CurrentVolumeL = m_CurrentVolumeL;
	auto CurrentVolumeR = m_CurrentVolumeR;

	if (bStopping && CurrentVolumeL < F_MIXER_VOLUME_SILENCE && CurrentVolumeR < F_MIXER_VOLUME_SILENCE)
	{
		m_Flags &= ~(F_VOICEFLAG_PLAYING | F_VOICEFLAG_STOPPING);
		return;
	}

	const auto* pWaveformData = m_pWaveform->GetPCM();
	const auto TargetVolumeL = bStopping ? 0.0f : m_VolumeL;
	const auto TargetVolumeR = bStopping ? 0.0f : m_VolumeR;
	const bool bRamping = CurrentVolumeL != TargetVolumeL || CurrentVolumeR != TargetVolumeR;
	const auto LoopStart = m_ScaledLoopStart;
	const auto LoopEnd = m_ScaledLoopEnd;
	const auto Speed = m_Speed;
	const auto End = m_ScaledDataLength;
	auto Position = m_Position;
	auto Flags = m_Flags;

	fp32 Sample;

	switch (m_pWaveform->GetPlayMode())
	{
	case FWaveform::PLAYMODE_ONE_SHOT:		if (bRamping) { F_MIX_ONE_SHOT_RAMP } else { F_MIX_ONE_SHOT } break;
	case FWaveform::PLAYMODE_LOOP_FORWARD:	if (bRamping) { F_MIX_LOOP_FORWARD_RAMP } else { F_MIX_LOOP_FORWARD } break;
	case FWaveform::PLAYMODE_LOOP_PINGPONG:	if (bRamping) { F_MIX_LOOP_PING_PONG_RAMP } else { F_MIX_LOOP_PING_PONG } break;
	}

	m_CurrentVolumeL = CurrentVolumeL;
	m_CurrentVolumeR = CurrentVolumeR;
	m_Position = Position;
	m_Flags = Flags;
}
