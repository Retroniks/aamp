// ----------------------------------------------------------------
// File: dsp_fdn_reverb.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/audio/base/mixer/mixer.h>
#include "dsp_fdn_reverb.h"

// Hadamard normalization factor: 1/sqrt(4) = 0.5
static constexpr float32 F_FDN_HADAMARD_NORM = 0.5f;
static constexpr float32 F_FDN_REFERENCE_RATE = 48000.0f;
static constexpr float32 F_FDN_MAX_PREDELAY_MS = 100.0f;

// Presets																			Decay  Room   Damp   PreDly Early  Late   Dry    Width
const FMixerDSP_FDNReverb::LParameters FMixerDSP_FDNReverb::ms_PresetSmallRoom	= { 0.4f,  0.2f,  0.7f,  5.0f,  0.6f,  0.3f,  1.0f,  0.6f };
const FMixerDSP_FDNReverb::LParameters FMixerDSP_FDNReverb::ms_PresetMediumRoom	= { 1.2f,  0.5f,  0.5f,  10.0f, 0.5f,  0.5f,  1.0f,  0.8f };
const FMixerDSP_FDNReverb::LParameters FMixerDSP_FDNReverb::ms_PresetLargeHall	= { 2.5f,  0.8f,  0.3f,  20.0f, 0.4f,  0.6f,  1.0f,  1.0f };
const FMixerDSP_FDNReverb::LParameters FMixerDSP_FDNReverb::ms_PresetCathedral	= { 5.0f,  0.95f, 0.15f, 30.0f, 0.3f,  0.7f,  0.8f,  1.0f };
const FMixerDSP_FDNReverb::LParameters FMixerDSP_FDNReverb::ms_PresetPlate		= { 1.5f,  0.4f,  0.6f,  0.0f,  0.2f,  0.7f,  1.0f,  0.5f };

// ----------------------------------------------------------------
// Function:	FMixerDSP_FDNReverb
// Description: N/A
// ----------------------------------------------------------------
FMixerDSP_FDNReverb::FMixerDSP_FDNReverb()
	: m_DampState(v128::Zero())
	, m_DampCoeff(v128::Zero())
	, m_DampCoeffInv(v128::Zero())
	, m_Feedback(v128::Zero())
	, m_InputGains(v128::Scalar(0.5f))
	, m_pPreDelayBuffer(nullptr)
	, m_nPreDelayLength(0)
	, m_iPreDelayWrite(0)
	, m_nPreDelaySamples(0)
	, m_pEarlyBuffer(nullptr)
	, m_nEarlyLength(0)
	, m_iEarlyWrite(0)
	, m_Wet1(0.0f)
	, m_Wet2(0.0f)
	, m_SampleRate(0)
	, m_Parameters{ 1.5f, 0.5f, 0.5f, 10.0f, 0.5f, 0.5f, 1.0f, 1.0f }
{
	FMemory::Zero(m_aDelayLines);
	FMemory::Zero(m_aEarlyTapOffsets);

	RecalculateCoefficients();
}

// ----------------------------------------------------------------
// Function:	~FMixerDSP_FDNReverb
// Description: N/A
// ----------------------------------------------------------------
FMixerDSP_FDNReverb::~FMixerDSP_FDNReverb()
{
	FreeBuffers();
}

// ----------------------------------------------------------------
// Function:	ApplyParameters
// Description:	Apply all parameters from a parameters struct.
//				Note: RoomSize changes require buffer reallocation
//				which is handled internally.
// ----------------------------------------------------------------
void FMixerDSP_FDNReverb::ApplyParameters(const LParameters& Parameters)
{
	m_Parameters.m_DecayTime = FClamp(Parameters.m_DecayTime, 0.1f, 30.0f);
	m_Parameters.m_Damping = FClamp01(Parameters.m_Damping);
	m_Parameters.m_PreDelayMs = FClamp(Parameters.m_PreDelayMs, 0.0f, F_FDN_MAX_PREDELAY_MS);
	m_Parameters.m_EarlyLevel = FClamp01(Parameters.m_EarlyLevel);
	m_Parameters.m_LateLevel = FClamp01(Parameters.m_LateLevel);
	m_Parameters.m_Dry = FClamp01(Parameters.m_Dry);
	m_Parameters.m_Width = FClamp01(Parameters.m_Width);

	// Room size changes delay lengths, requires reallocation
	const float32 NewRoomSize = FClamp01(Parameters.m_RoomSize);
	if (NewRoomSize != m_Parameters.m_RoomSize && m_SampleRate > 0)
	{
		m_Parameters.m_RoomSize = NewRoomSize;
		FreeBuffers();
		AllocateBuffers();
		ClearBuffers();
	}
	else
	{
		m_Parameters.m_RoomSize = NewRoomSize;
	}

	if (m_SampleRate > 0)
		m_nPreDelaySamples = FMin((int)(m_Parameters.m_PreDelayMs * 0.001f * m_SampleRate), m_nPreDelayLength - 1);

	RecalculateCoefficients();
}

// ----------------------------------------------------------------
// Function:	RecalculateCoefficients
// Description:	Compute feedback gains from decay time and delay
//				lengths, damping coefficients, and stereo width gains.
// ----------------------------------------------------------------
void FMixerDSP_FDNReverb::RecalculateCoefficients()
{
	if (m_SampleRate == 0)
		return;

	// Feedback gain per delay line: g = 10^(-3 * delay / (decayTime * sampleRate))
	// This gives -60dB decay in decayTime seconds
	alignas(16) float32 aFeedback[4];
	for (int i = 0; i < ms_nDelayLines; i++)
	{
		const float32 DelaySamples = float32(m_aDelayLines[i].m_Length);
		const float32 Exponent = -3.0f * DelaySamples / (m_Parameters.m_DecayTime * m_SampleRate);
		aFeedback[i] = FMath::Pow(10.0f, Exponent);
	}
	m_Feedback = v128::Load(aFeedback);

	// Damping: one-pole lowpass coefficient
	// Higher damping = more HF absorption
	const float32 DampCoeff = m_Parameters.m_Damping * 0.7f;
	m_DampCoeff = v128::Scalar(DampCoeff);
	m_DampCoeffInv = v128::Scalar(1.0f - DampCoeff);

	// Stereo width
	m_Wet1 = 0.5f + m_Parameters.m_Width * 0.5f;
	m_Wet2 = (1.0f - m_Parameters.m_Width) * 0.5f;
}

// ----------------------------------------------------------------
// Function:	Reset
// Description: N/A
// ----------------------------------------------------------------
void FMixerDSP_FDNReverb::Reset(const FAudioMixInfo& Context)
{
	m_SampleRate = Context.m_SampleRate;

	FreeBuffers();
	AllocateBuffers();
	ClearBuffers();
	RecalculateCoefficients();
}

// ----------------------------------------------------------------
// Function:	AllocateBuffers
// Description: N/A
// ----------------------------------------------------------------
void FMixerDSP_FDNReverb::AllocateBuffers()
{
	F_ASSERT(m_SampleRate > 0);

	const float32 RateScale = float32(m_SampleRate) / F_FDN_REFERENCE_RATE;

	// Scale delay lengths by room size: small rooms use shorter delays
	const float32 RoomScale = 0.3f + m_Parameters.m_RoomSize * 0.7f;

	// Allocate FDN delay lines
	for (int i = 0; i < ms_nDelayLines; i++)
	{
		const int Length = FMax(1, (int)(ms_aBaseDelays[i] * RateScale * RoomScale));
		m_aDelayLines[i].m_Length = Length;
		m_aDelayLines[i].m_iWrite = 0;
		m_aDelayLines[i].m_pBuffer = (float32*)FMemory::AllocAligned(Length * sizeof(float32), 16);
	}

	// Allocate pre-delay buffer (max 100ms)
	m_nPreDelayLength = FMax(1, (int)(F_FDN_MAX_PREDELAY_MS * 0.001f * m_SampleRate) + 1);
	m_pPreDelayBuffer = (float32*)FMemory::AllocAligned(m_nPreDelayLength * sizeof(float32), 16);
	m_iPreDelayWrite = 0;
	m_nPreDelaySamples = FMin((int)(m_Parameters.m_PreDelayMs * 0.001f * m_SampleRate), m_nPreDelayLength - 1);

	// Allocate early reflections buffer
	const int MaxEarlyDelay = (int)(ms_aEarlyTapDelays[ms_nEarlyTaps - 1] * RateScale) + 1;
	m_nEarlyLength = FMax(1, MaxEarlyDelay + 1);
	m_pEarlyBuffer = (float32*)FMemory::AllocAligned(m_nEarlyLength * sizeof(float32), 16);
	m_iEarlyWrite = 0;

	// Calculate early tap offsets scaled to sample rate
	for (int i = 0; i < ms_nEarlyTaps; i++)
		m_aEarlyTapOffsets[i] = FMax(1, (int)(ms_aEarlyTapDelays[i] * RateScale));
}

// ----------------------------------------------------------------
// Function:	FreeBuffers
// Description: N/A
// ----------------------------------------------------------------
void FMixerDSP_FDNReverb::FreeBuffers()
{
	for (int i = 0; i < ms_nDelayLines; i++)
	{
		if (m_aDelayLines[i].m_pBuffer)
		{
			FMemory::FreeAligned(m_aDelayLines[i].m_pBuffer);
			m_aDelayLines[i].m_pBuffer = nullptr;
		}
	}

	if (m_pPreDelayBuffer)
	{
		FMemory::FreeAligned(m_pPreDelayBuffer);
		m_pPreDelayBuffer = nullptr;
	}

	if (m_pEarlyBuffer)
	{
		FMemory::FreeAligned(m_pEarlyBuffer);
		m_pEarlyBuffer = nullptr;
	}
}

// ----------------------------------------------------------------
// Function:	ClearBuffers
// Description: N/A
// ----------------------------------------------------------------
void FMixerDSP_FDNReverb::ClearBuffers()
{
	for (int i = 0; i < ms_nDelayLines; i++)
		FMemory::Zero(m_aDelayLines[i].m_pBuffer, m_aDelayLines[i].m_Length * sizeof(float32));

	FMemory::Zero(m_pPreDelayBuffer, m_nPreDelayLength * sizeof(float32));
	FMemory::Zero(m_pEarlyBuffer, m_nEarlyLength * sizeof(float32));

	m_DampState = v128::Zero();
}

// ----------------------------------------------------------------
// Function:	HadamardMix
// Description:	4x4 Hadamard matrix multiply using only v128 adds
//				and subs (no multiplies). The Hadamard matrix H4 is:
//				  [+1 +1 +1 +1]
//				  [+1 -1 +1 -1]   * 0.5
//				  [+1 +1 -1 -1]
//				  [+1 -1 -1 +1]
//				Implemented via two butterfly stages of adds/subs,
//				followed by a normalization multiply.
// ----------------------------------------------------------------
static F_INLINE v128 HadamardMix(v128 v)
{
	// Stage 1: butterfly on adjacent pairs (0,1) and (2,3)
	//   [x+y, x-y, z+w, z-w]
	const v128 vEven = v128::Shuffle1<0, 0, 2, 2>(v);	// [x, x, z, z]
	const v128 vOdd  = v128::Shuffle1<1, 1, 3, 3>(v);	// [y, y, w, w]
	const v128 vAdd1 = v128::Add(vEven, vOdd);			// [x+y, x+y, z+w, z+w]
	const v128 vSub1 = v128::Sub(vEven, vOdd);			// [x-y, x-y, z-w, z-w]
	// Interleave: [x+y, x-y, z+w, z-w] = [a, b, c, d]
	const v128 vS1 = v128::Select<0, 1, 0, 1>(vAdd1, vSub1);

	// Stage 2: butterfly across halves (0,2) and (1,3)
	//   [a+c, b+d, a-c, b-d]
	const v128 vLo = v128::Shuffle1<0, 1, 0, 1>(vS1);	// [a, b, a, b]
	const v128 vHi = v128::Shuffle1<2, 3, 2, 3>(vS1);	// [c, d, c, d]
	const v128 vAdd2 = v128::Add(vLo, vHi);			// [a+c, b+d, ...]
	const v128 vSub2 = v128::Sub(vLo, vHi);			// [a-c, b-d, ...]
	const v128 vResult = v128::Select<0, 0, 1, 1>(vAdd2, vSub2);

	// Normalize by 1/sqrt(4) = 0.5
	return v128::Mul(vResult, v128::Scalar(F_FDN_HADAMARD_NORM));
}

// ----------------------------------------------------------------
// Function:	Process
// Description:	Process interleaved audio buffer through the FDN
//				reverb. Pipeline: input -> pre-delay -> early
//				reflections + late FDN reverb -> stereo output mix.
// ----------------------------------------------------------------
void FMixerDSP_FDNReverb::Process(const FAudioMixInfo& Context)
{
	float32* pBuffer = Context.m_pBuffer;
	const int nFrames = Context.m_nFrames;
	const int nChannels = Context.m_nChannels;
	const float32 Dry = m_Parameters.m_Dry;
	const float32 EarlyLevel = m_Parameters.m_EarlyLevel;
	const float32 LateLevel = m_Parameters.m_LateLevel;
	const float32 Wet1 = m_Wet1;
	const float32 Wet2 = m_Wet2;
	const v128 vInputGains = m_InputGains;
	const v128 vFeedback = m_Feedback;
	const v128 vDampCoeff = m_DampCoeff;
	const v128 vDampCoeffInv = m_DampCoeffInv;

	v128 vDampState = m_DampState;

	// Number of channels that contribute to the mono reverb input (excludes LFE)
	const int nMixChannels = nChannels > F_AUDIO_CHANNEL_LFE ? nChannels - 1 : nChannels;
	const float32 InputRcp = 1.0f / float32(nMixChannels);

	for (int iFrame = 0; iFrame < nFrames; iFrame++)
	{
		const int iSample = iFrame * nChannels;

		// Sum input to mono. LFE is excluded because it carries directed
		// low-frequency content that should not feed the reverb.
		float32 MonoInput = 0.0f;
		for (int c = 0; c < nChannels; c++)
		{
			if (c == F_AUDIO_CHANNEL_LFE)
				continue;
			MonoInput += pBuffer[iSample + c];
		}
		MonoInput *= InputRcp;

		// --- Pre-delay ---
		m_pPreDelayBuffer[m_iPreDelayWrite] = MonoInput;
		int iPreDelayRead = m_iPreDelayWrite - m_nPreDelaySamples;
		if (iPreDelayRead < 0)
			iPreDelayRead += m_nPreDelayLength;
		const float32 PreDelayed = m_pPreDelayBuffer[iPreDelayRead];
		m_iPreDelayWrite++;
		if (m_iPreDelayWrite >= m_nPreDelayLength)
			m_iPreDelayWrite = 0;

		// --- Early reflections (tapped delay line) ---
		float32 EarlyOut = 0.0f;
		m_pEarlyBuffer[m_iEarlyWrite] = PreDelayed;
		for (int t = 0; t < ms_nEarlyTaps; t++)
		{
			int iTap = m_iEarlyWrite - m_aEarlyTapOffsets[t];
			if (iTap < 0)
				iTap += m_nEarlyLength;
			EarlyOut += m_pEarlyBuffer[iTap] * ms_aEarlyTapGains[t];
		}
		m_iEarlyWrite++;
		if (m_iEarlyWrite >= m_nEarlyLength)
			m_iEarlyWrite = 0;

		// --- FDN late reverb (fully SIMD) ---

		// Read oldest sample from each delay line (gather)
		// In a circular buffer the write position holds the oldest sample
		alignas(16) float32 aDelayOut[4];
		for (int i = 0; i < ms_nDelayLines; i++)
			aDelayOut[i] = m_aDelayLines[i].m_pBuffer[m_aDelayLines[i].m_iWrite];
		const v128 vDelayOut = v128::Load(aDelayOut);

		// Apply damping filter: state = out * (1-damp) + state * damp
		vDampState = v128::MulAdd(vDampState, vDampCoeff, v128::Mul(vDelayOut, vDampCoeffInv));

		// Apply feedback gain
		const v128 vFeedbackOut = v128::Mul(vDampState, vFeedback);

		// Hadamard mixing matrix
		const v128 vMixed = HadamardMix(vFeedbackOut);

		// Add input to each delay line
		const v128 vInput = v128::Mul(v128::Scalar(PreDelayed), vInputGains);
		const v128 vWrite = v128::Add(vMixed, vInput);

		// Write back to delay lines (scatter) and advance indices
		alignas(16) float32 aWriteValues[4];
		v128::Store(vWrite, aWriteValues);
		for (int i = 0; i < ms_nDelayLines; i++)
		{
			LDelayLine& rDL = m_aDelayLines[i];
			rDL.m_pBuffer[rDL.m_iWrite] = aWriteValues[i];
			rDL.m_iWrite++;
			if (rDL.m_iWrite >= rDL.m_Length)
				rDL.m_iWrite = 0;
		}

		// --- Output mixing ---
		// Late reverb output: sum of delay line outputs, split for stereo
		// Left = line0 + line2, Right = line1 + line3 (decorrelated pairs)
		const float32 LateL = (aDelayOut[0] + aDelayOut[2]) * LateLevel;
		const float32 LateR = (aDelayOut[1] + aDelayOut[3]) * LateLevel;

		const float32 EarlyL = EarlyOut * EarlyLevel;
		const float32 EarlyR = EarlyOut * EarlyLevel;

		const float32 WetL = LateL + EarlyL;
		const float32 WetR = LateR + EarlyR;

		// Wet signal goes to front L/R and surround channels (RL, RR, SL, SR).
		// Center and LFE receive dry signal only.
		if (nChannels >= 2)
		{
			// Front left/right with stereo width crossfeed
			const float32 DryL = pBuffer[iSample + F_AUDIO_CHANNEL_L];
			const float32 DryR = pBuffer[iSample + F_AUDIO_CHANNEL_R];
			pBuffer[iSample + F_AUDIO_CHANNEL_L] = DryL * Dry + WetL * Wet1 + WetR * Wet2;
			pBuffer[iSample + F_AUDIO_CHANNEL_R] = DryR * Dry + WetR * Wet1 + WetL * Wet2;

			// Center and LFE: dry only
			for (int c = F_AUDIO_CHANNEL_C; c <= F_AUDIO_CHANNEL_LFE && c < nChannels; c++)
				pBuffer[iSample + c] *= Dry;

			// Rear and side channels: wet with stereo width crossfeed
			for (int c = F_AUDIO_CHANNEL_RL; c < nChannels; c++)
			{
				const float32 DryCh = pBuffer[iSample + c];
				const bool bLeftSide = (c & 1) == 0;
				if (bLeftSide)
					pBuffer[iSample + c] = DryCh * Dry + WetL * Wet1 + WetR * Wet2;
				else
					pBuffer[iSample + c] = DryCh * Dry + WetR * Wet1 + WetL * Wet2;
			}
		}
		else
		{
			pBuffer[iSample] = pBuffer[iSample] * Dry + (WetL + WetR) * 0.5f;
		}
	}

	// Store damping state for next buffer
	m_DampState = vDampState;
}
