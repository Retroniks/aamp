// ----------------------------------------------------------------
// File: mod_voice.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/audio/base/audiodrv.h>
#include <framework/audio/base/audioutil.h>
#include <framework/audio/base/mixer/mixer.h>
#include <framework/audio/base/mixer/submixvoice.h>
#include "mod_voice.h"

// Voice flags
enum FVoiceFlags
{
	F_VOICEFLAG_PLAYING		= F_BIT(0), // Currently playing
	F_VOICEFLAG_STOPPING	= F_BIT(1),	// Pending stop (fading out)
	F_VOICEFLAG_REVERSE		= F_BIT(2), // Is playing in reverse
	F_VOICEFLAG_CAN_RESUME	= F_BIT(3), // Was stopped and can be resumed
	F_VOICEFLAG_LOOPED		= F_BIT(4), // Has passed the loop end at least once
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
// Function:	InterpolateCubic
// Description:	Interpolate between s1 and s2 with a Hermite polynomial
// ----------------------------------------------------------------
F_INLINE float32 InterpolateCubic(const int s0, const int s1, const int s2, const int s3, const float32 Fraction)
{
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
// Function:	SampleMonoWaveformCubic
// Description:	Sample a mono waveform with cubic interpolation
// ----------------------------------------------------------------
F_INLINE float32 SampleMonoWaveformCubic(const int16* pData, const int64 Position)
{
	const int iSample = int(Position >> F_AUDIO_MIXER_FRACTION_BITS);
	const float32 Fraction = float32(Position & F_MIXER_FRACTION_MASK) * F_MIXER_FRACTION_RCP;

	return InterpolateCubic(pData[FMax(0, iSample - 1)], pData[iSample], pData[iSample + 1], pData[iSample + 2], Fraction);
}

// ----------------------------------------------------------------
// Function:	GetLoopTap
// Description:	Returns the waveform index of an interpolation tap, reading the taps past the loop from inside it
// ----------------------------------------------------------------
F_INLINE int GetLoopTap(const int iTap, const uint8 Flags, const int LoopStart, const int LoopEnd, const bool bBidirectional)
{
	// Taps before the loop start are only inside the loop once the voice has looped
	if (iTap < LoopEnd && (iTap >= LoopStart || (Flags & F_VOICEFLAG_LOOPED) == 0))
		return FMax(0, iTap);

	// A ping-pong loop plays every other pass mirrored, which repeats the sample at each turn
	const int LoopLength = LoopEnd - LoopStart;
	const int Period = bBidirectional ? LoopLength * 2 : LoopLength;
	const int Offset = (iTap - LoopStart + Period) % Period;

	return Offset < LoopLength ? LoopStart + Offset : LoopStart + Period - 1 - Offset;
}

// ----------------------------------------------------------------
// Function:	SampleMonoWaveformCubicLoop
// Description:	Sample a looped mono waveform with cubic interpolation
// ----------------------------------------------------------------
F_INLINE float32 SampleMonoWaveformCubicLoop(const int16* pData, const int64 Position, const uint8 Flags, const int LoopStart, const int LoopEnd, const bool bBidirectional)
{
	const int iSample = int(Position >> F_AUDIO_MIXER_FRACTION_BITS);

	if (bBidirectional && (Flags & F_VOICEFLAG_REVERSE))
	{
		// A reverse position plays the mirrored pass at 2 * LoopEnd - 1 - Position in fraction units, which mirrors the taps and the fraction
		const float32 Fraction = float32(~Position & F_MIXER_FRACTION_MASK) * F_MIXER_FRACTION_RCP;

		if (iSample - 2 >= LoopStart && iSample + 1 < LoopEnd)
			return InterpolateCubic(pData[iSample + 1], pData[iSample], pData[iSample - 1], pData[iSample - 2], Fraction);

		const int s0 = pData[GetLoopTap(iSample + 1, Flags, LoopStart, LoopEnd, true)];
		const int s1 = pData[GetLoopTap(iSample, Flags, LoopStart, LoopEnd, true)];
		const int s2 = pData[GetLoopTap(iSample - 1, Flags, LoopStart, LoopEnd, true)];
		const int s3 = pData[GetLoopTap(iSample - 2, Flags, LoopStart, LoopEnd, true)];

		return InterpolateCubic(s0, s1, s2, s3, Fraction);
	}

	const float32 Fraction = float32(Position & F_MIXER_FRACTION_MASK) * F_MIXER_FRACTION_RCP;

	if (iSample > LoopStart && iSample + 2 < LoopEnd)
		return InterpolateCubic(pData[iSample - 1], pData[iSample], pData[iSample + 1], pData[iSample + 2], Fraction);

	const int s0 = pData[GetLoopTap(iSample - 1, Flags, LoopStart, LoopEnd, bBidirectional)];
	const int s1 = pData[GetLoopTap(iSample, Flags, LoopStart, LoopEnd, bBidirectional)];
	const int s2 = pData[GetLoopTap(iSample + 1, Flags, LoopStart, LoopEnd, bBidirectional)];
	const int s3 = pData[GetLoopTap(iSample + 2, Flags, LoopStart, LoopEnd, bBidirectional)];

	return InterpolateCubic(s0, s1, s2, s3, Fraction);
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
F_INLINE void StepLoopForward(int64& rPosition, uint8& rFlags, const int64 Speed, const int64& LoopStart, const int64& LoopEnd)
{
	rPosition += Speed;

	if (rPosition >= LoopEnd)
	{
		rPosition = LoopStart + (rPosition - LoopStart) % (LoopEnd - LoopStart);
		rFlags |= F_VOICEFLAG_LOOPED;
	}
}

// ----------------------------------------------------------------
// Function:	StepLoopBidirectional
// Description:	N/A
// ----------------------------------------------------------------
F_INLINE void StepLoopBidirectional(int64& rPosition, uint8& rFlags, const int64 Speed, const int64& LoopStart, const int64& LoopEnd)
{
	// The loop plays unrolled with every other pass mirrored, where a reverse position is 2 * LoopEnd - 1 - Position in fraction units
	int64 Unrolled;
	if (rFlags & F_VOICEFLAG_REVERSE)
	{
		rPosition -= Speed;
		if (rPosition >= LoopStart)
			return;

		Unrolled = 2 * LoopEnd - 1 - rPosition;
	}
	else
	{
		rPosition += Speed;
		if (rPosition < LoopEnd)
			return;

		Unrolled = rPosition;
	}

	const int64 LoopLength = LoopEnd - LoopStart;
	const int64 Offset = (Unrolled - LoopStart) % (2 * LoopLength);
	rFlags |= F_VOICEFLAG_LOOPED;

	if (Offset < LoopLength)
	{
		rPosition = LoopStart + Offset;
		rFlags &= ~F_VOICEFLAG_REVERSE;
	}
	else
	{
		rPosition = 2 * LoopEnd - 1 - (LoopStart + Offset);
		rFlags |= F_VOICEFLAG_REVERSE;
	}
}

// ----------------------------------------------------------------
// Function:	GetReleasedLoopFlags
// Description:	Returns the flags of a voice at a position that has left the sustain loop for the specified loop
// ----------------------------------------------------------------
F_INLINE uint8 GetReleasedLoopFlags(uint8 Flags, const int64 Position, const FModuleWaveform::LLoopMode LoopMode, const int64 LoopStart)
{
	// The voice keeps its direction as in IT, where only a ping-pong loop plays in reverse
	if (LoopMode != FModuleWaveform::LOOP_BIDIRECTIONAL)
		Flags &= ~F_VOICEFLAG_REVERSE;
	// A voice before the loop start has not looped the new loop yet
	if (Position < LoopStart)
		Flags &= ~F_VOICEFLAG_LOOPED;

	return Flags;
}

// ----------------------------------------------------------------
// Function:	ComputeResonantFilter
// Description:	Compute the coefficients of the IT resonant filter
// ----------------------------------------------------------------
F_INLINE void ComputeResonantFilter(const int Cutoff, const int Resonance, const uint32 SampleRate, float32& rGain, float32& rFeedback0, float32& rFeedback1)
{
	// Cutoff is the IT cutoff (0 - 127) scaled by the filter envelope (0 - 255)
	// Clamp to SampleRate / PI to keep r >= 0.5 so the filter stays stable at any resonance, which only differs from a Nyquist clamp at mix rates below 16 kHz
	const float32 Frequency = FMin(110.0f * FMath::Exp2(0.25f + float32(Cutoff) * (1.0f / (24.0f * 256.0f))), float32(SampleRate) / FMath::Numbers<float32>::PI);
	const float32 Damping = FMath::Pow(10.0f, float32(Resonance) * (-24.0f / (128.0f * 20.0f)));
	const float32 r = float32(SampleRate) / (2.0f * FMath::Numbers<float32>::PI * Frequency);
	const float32 d = Damping * r + Damping - 1.0f;
	const float32 e = r * r;
	const float32 Rcp = 1.0f / (1.0f + d + e);

	rGain = Rcp;
	rFeedback0 = (d + e + e) * Rcp;
	rFeedback1 = 1.0f - Rcp - rFeedback0;
}

// ----------------------------------------------------------------
// Function:	CompressFilterOutput
// Description:	Compress a filter output past full scale logarithmically like IT
// ----------------------------------------------------------------
F_INLINE float32 CompressFilterOutput(const float32 Sample)
{
	// IT2 outputs 32768 + 22713 * log2(|x| / 32768), which is 1 + ln(|x|) at full scale 1
	if (Sample > 1.0f)
		return 1.0f + FMath::Log(Sample);
	if (Sample < -1.0f)
		return -1.0f - FMath::Log(-Sample);

	return Sample;
}

// Mix macros
#define F_MIX_BEGIN									while ((Flags & F_VOICEFLAG_PLAYING) && nFrames--) \
													{
#define F_MIX_SAMPLE_MONO_LOOP_NONE						Sample = SampleMonoWaveform(pWaveformData, Position);
#define F_MIX_SAMPLE_MONO_LOOP_FORWARD					F_MIX_SAMPLE_MONO_LOOP_NONE
#define F_MIX_SAMPLE_MONO_LOOP_BIDIRECTIONAL			F_MIX_SAMPLE_MONO_LOOP_NONE
#define F_MIX_SAMPLE_MONO_CUBIC_LOOP_NONE				Sample = SampleMonoWaveformCubic(pWaveformData, Position);
#define F_MIX_SAMPLE_MONO_CUBIC_LOOP_FORWARD			Sample = SampleMonoWaveformCubicLoop(pWaveformData, Position, Flags, iLoopStart, iLoopEnd, false);
#define F_MIX_SAMPLE_MONO_CUBIC_LOOP_BIDIRECTIONAL		Sample = SampleMonoWaveformCubicLoop(pWaveformData, Position, Flags, iLoopStart, iLoopEnd, true);
#define F_MIX_SAMPLE_STEREO_LOOP_NONE					F_MIX_SAMPLE_MONO_LOOP_NONE \
														SampleR = SampleMonoWaveform(pWaveformDataR, Position);
#define F_MIX_SAMPLE_STEREO_LOOP_FORWARD				F_MIX_SAMPLE_STEREO_LOOP_NONE
#define F_MIX_SAMPLE_STEREO_LOOP_BIDIRECTIONAL			F_MIX_SAMPLE_STEREO_LOOP_NONE
#define F_MIX_SAMPLE_STEREO_CUBIC_LOOP_NONE				F_MIX_SAMPLE_MONO_CUBIC_LOOP_NONE \
														SampleR = SampleMonoWaveformCubic(pWaveformDataR, Position);
#define F_MIX_SAMPLE_STEREO_CUBIC_LOOP_FORWARD			F_MIX_SAMPLE_MONO_CUBIC_LOOP_FORWARD \
														SampleR = SampleMonoWaveformCubicLoop(pWaveformDataR, Position, Flags, iLoopStart, iLoopEnd, false);
#define F_MIX_SAMPLE_STEREO_CUBIC_LOOP_BIDIRECTIONAL	F_MIX_SAMPLE_MONO_CUBIC_LOOP_BIDIRECTIONAL \
														SampleR = SampleMonoWaveformCubicLoop(pWaveformDataR, Position, Flags, iLoopStart, iLoopEnd, true);
#define F_MIX_FILTER_ON_MONO							Sample = Sample * FilterGain + FilterHistory0 * FilterFeedback0 + FilterHistory1 * FilterFeedback1; \
														FilterHistory1 = FilterHistory0; \
														FilterHistory0 = Sample; \
														Sample = CompressFilterOutput(Sample);
#define F_MIX_FILTER_ON_STEREO							F_MIX_FILTER_ON_MONO \
														SampleR = SampleR * FilterGain + FilterHistory2 * FilterFeedback0 + FilterHistory3 * FilterFeedback1; \
														FilterHistory3 = FilterHistory2; \
														FilterHistory2 = SampleR; \
														SampleR = CompressFilterOutput(SampleR);
#define F_MIX_FILTER_OFF_MONO
#define F_MIX_FILTER_OFF_STEREO
#define F_MIX_RUN_ENVELOPE_MONO							MixInfo.m_MeanSquareFollower.Run(Sample*Sample, MeanSquareEnvelope);
#define F_MIX_RUN_ENVELOPE_STEREO						MixInfo.m_MeanSquareFollower.Run((Sample*Sample + SampleR*SampleR) * 0.5f, MeanSquareEnvelope);
#define F_MIX_RAMP_ON									RampVolume(CurrentVolumeL, TargetVolumeL, RampSpeed); \
														RampVolume(CurrentVolumeR, TargetVolumeR, RampSpeed);
#define F_MIX_RAMP_OFF
#define F_MIX_OUTPUT_MONO								*pBuffer++ += Sample * CurrentVolumeL * OuterVolume; \
														*pBuffer++ += Sample * CurrentVolumeR * OuterVolume;
#define F_MIX_OUTPUT_STEREO								*pBuffer++ += (Sample * StereoDirect + SampleR * StereoCross) * CurrentVolumeL * OuterVolume; \
														*pBuffer++ += (SampleR * StereoDirect + Sample * StereoCross) * CurrentVolumeR * OuterVolume;
#define F_MIX_STEP_LOOP_NONE							StepLoopNone(Position, Flags, Speed, WaveformEnd);
#define F_MIX_STEP_LOOP_FORWARD							StepLoopForward(Position, Flags, Speed, LoopStart, LoopEnd);
#define F_MIX_STEP_LOOP_BIDIRECTIONAL					StepLoopBidirectional(Position, Flags, Speed, LoopStart, LoopEnd);
#define F_MIX_END									}

#define F_MIX(CHANNELS, FUNCTION, LOOP, RAMP, FILTER)	F_MIX_BEGIN \
														F_MIX_SAMPLE_##FUNCTION##_##LOOP \
														F_MIX_##FILTER##_##CHANNELS \
														F_MIX_RUN_ENVELOPE_##CHANNELS \
														F_MIX_##RAMP \
														F_MIX_OUTPUT_##CHANNELS \
														F_MIX_STEP_##LOOP \
														F_MIX_END

#define F_MIX_SELECT_RAMP(CHANNELS, FUNCTION, LOOP, FILTER)	if (bRamping) { F_MIX(CHANNELS, FUNCTION, LOOP, RAMP_ON, FILTER); } else { F_MIX(CHANNELS, FUNCTION, LOOP, RAMP_OFF, FILTER); }

#define F_MIX_SELECT_LOOP(CHANNELS, FUNCTION, FILTER)	switch (m_LoopMode) \
														{ \
															case FModuleWaveform::LOOP_NONE:			F_MIX_SELECT_RAMP(CHANNELS, FUNCTION, LOOP_NONE, FILTER) break; \
															case FModuleWaveform::LOOP_FORWARD:			F_MIX_SELECT_RAMP(CHANNELS, FUNCTION, LOOP_FORWARD, FILTER) break; \
															case FModuleWaveform::LOOP_BIDIRECTIONAL:	F_MIX_SELECT_RAMP(CHANNELS, FUNCTION, LOOP_BIDIRECTIONAL, FILTER) break; \
														}

#define F_MIX_SELECT_FILTER(CHANNELS, FUNCTION)			if (bFilter) { F_MIX_SELECT_LOOP(CHANNELS, FUNCTION, FILTER_ON) } else { F_MIX_SELECT_LOOP(CHANNELS, FUNCTION, FILTER_OFF) }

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
	FMemory::Zero(m_aFilterHistory);
	SetStartLoop();

	bool bVolumeRamp = SampleOffset > 0 || FMath::Abs(m_pWaveform->GetPCM(0)[SampleOffset]) > F_MIXER_RAMP_SENSITIVITY;
	if (m_pWaveform->IsStereo())
		bVolumeRamp = bVolumeRamp || FMath::Abs(m_pWaveform->GetPCM(1)[SampleOffset]) > F_MIXER_RAMP_SENSITIVITY;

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
// Function:	ReleaseSustainLoop
// Description:	N/A
// ----------------------------------------------------------------
void FModuleVoice::ReleaseSustainLoop()
{
	if (m_pWaveform == nullptr || m_pWaveform->GetSustainLoopMode() == FModuleWaveform::LOOP_NONE)
		return;

	// The voice keeps its position as in IT and a stopped voice resumes on the new loop
	SetLoop(m_pWaveform->GetLoopMode(), m_pWaveform->GetLoopStart(), m_pWaveform->GetLoopEnd());
	m_Flags = GetReleasedLoopFlags(m_Flags, m_Position, m_LoopMode, m_LoopStart);
	m_ResumeFlags = GetReleasedLoopFlags(m_ResumeFlags, m_ResumePosition, m_LoopMode, m_LoopStart);
}

// ----------------------------------------------------------------
// Function:	SetWaveform
// Description:	N/A
// ----------------------------------------------------------------
void FModuleVoice::SetWaveform(const FModuleWaveform* pWaveform)
{
	m_Flags = 0;
	m_pWaveform = pWaveform;
	m_WaveformEnd = int64(pWaveform->GetNumSamples()) << F_AUDIO_MIXER_FRACTION_BITS;
	SetStartLoop();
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

	m_Speed = int32(m_SampleRate * MixInfo.m_SampleRateRcpI64 >> F_AUDIO_MIXER_SAMPLE_RATE_RCP_BITS);

	if (m_bMute)
		OuterVolume = 0.0f;

	const auto* pWaveformData = m_pWaveform->GetPCM(0);
	const auto* pWaveformDataR = m_pWaveform->GetPCM(1);
	const auto TargetVolumeL = bStopping ? 0.0f : m_aVolume[0];
	const auto TargetVolumeR = bStopping ? 0.0f : m_aVolume[1];
	const auto WaveformEnd = m_WaveformEnd;
	const auto LoopStart = m_LoopStart;
	const auto LoopEnd = m_LoopEnd;
	const int iLoopStart = int(m_LoopStart >> F_AUDIO_MIXER_FRACTION_BITS);
	const int iLoopEnd = int(m_LoopEnd >> F_AUDIO_MIXER_FRACTION_BITS);
	const auto Speed = m_Speed;
	const auto RampSpeed = F_MIXER_RAMP_DURATION * MixInfo.m_SampleRateRcp;
	const bool bRamping = CurrentVolumeL != TargetVolumeL || CurrentVolumeR != TargetVolumeR;
	const bool bFilter = m_FilterCutoff >= 0;
	auto Position = m_Position;
	auto Flags = m_Flags;
	auto FilterHistory0 = m_aFilterHistory[0];
	auto FilterHistory1 = m_aFilterHistory[1];
	auto FilterHistory2 = m_aFilterHistory[2];
	auto FilterHistory3 = m_aFilterHistory[3];
	float32 FilterGain = 1.0f;
	float32 FilterFeedback0 = 0.0f;
	float32 FilterFeedback1 = 0.0f;
	float32 Sample;
	float32 SampleR;

	// A downmixed stereo waveform plays the average of its channels on both sides
	const float32 StereoDirect = m_bDownmix ? 0.5f : 1.0f;
	const float32 StereoCross = m_bDownmix ? 0.5f : 0.0f;

	if (bFilter)
		ComputeResonantFilter(m_FilterCutoff, m_FilterResonance, MixInfo.m_SampleRate, FilterGain, FilterFeedback0, FilterFeedback1);

	const bool bInterpolation = m_bInterpolation.load(std::memory_order_relaxed);

	if (pWaveformDataR != nullptr)
	{
		if (bInterpolation)
		{
			F_MIX_SELECT_FILTER(STEREO, STEREO_CUBIC);
		}
		else
		{
			F_MIX_SELECT_FILTER(STEREO, STEREO);
		}
	}
	else
	{
		if (bInterpolation)
		{
			F_MIX_SELECT_FILTER(MONO, MONO_CUBIC);
		}
		else
		{
			F_MIX_SELECT_FILTER(MONO, MONO);
		}
	}

	m_MeanSquareEnvelope = MeanSquareEnvelope;
	m_aCurrentVolume[0] = CurrentVolumeL;
	m_aCurrentVolume[1] = CurrentVolumeR;
	m_aFilterHistory[0] = FilterHistory0;
	m_aFilterHistory[1] = FilterHistory1;
	m_aFilterHistory[2] = FilterHistory2;
	m_aFilterHistory[3] = FilterHistory3;
	m_Position = Position;
	m_Flags = Flags;
}

// ----------------------------------------------------------------
// Function:	SetStartLoop
// Description:	A new note starts on the sustain loop if the waveform has one
// ----------------------------------------------------------------
void FModuleVoice::SetStartLoop()
{
	if (m_pWaveform->GetSustainLoopMode() != FModuleWaveform::LOOP_NONE)
		SetLoop(m_pWaveform->GetSustainLoopMode(), m_pWaveform->GetSustainLoopStart(), m_pWaveform->GetSustainLoopEnd());
	else
		SetLoop(m_pWaveform->GetLoopMode(), m_pWaveform->GetLoopStart(), m_pWaveform->GetLoopEnd());
}

// ----------------------------------------------------------------
// Function:	SetLoop
// Description:	N/A
// ----------------------------------------------------------------
void FModuleVoice::SetLoop(FModuleWaveform::LLoopMode LoopMode, uint LoopStart, uint LoopEnd)
{
	m_LoopStart = int64(LoopStart) << F_AUDIO_MIXER_FRACTION_BITS;
	m_LoopEnd = int64(LoopEnd) << F_AUDIO_MIXER_FRACTION_BITS;
	m_LoopMode = LoopMode;
}
