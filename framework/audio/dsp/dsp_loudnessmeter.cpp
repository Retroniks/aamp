// ----------------------------------------------------------------
// File: dsp_loudnessmeter.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/math/math.h>
#include <framework/audio/base/mixer/mixer.h>
#include "dsp_loudnessmeter.h"

// BS.1770 channel weights: L R C LFE RL RR SL SR (LFE excluded)
static constexpr float32 CHANNEL_WEIGHTS[F_AUDIO_MAX_CHANNELS] = { 1.0f, 1.0f, 1.0f, 0.0f, 1.5f, 1.5f, 1.5f, 1.5f };
// LUFS = LUFS_OFFSET + 10*log10(z)  (per ITU-R BS.1770)
static constexpr float32 LUFS_OFFSET = -0.691f;
// Absolute gate threshold in LUFS (EBU R128)
static constexpr float32 ABSOLUTE_GATE_LUFS = -70.0f;
// Relative gate offset in LU below ungated mean (EBU R128)
static constexpr float32 RELATIVE_GATE_OFFSET = -10.0f;

// ----------------------------------------------------------------
// Function:	FMixerDSP_LoudnessMeter
// Description: N/A
// ----------------------------------------------------------------
FMixerDSP_LoudnessMeter::FMixerDSP_LoudnessMeter()
{
	const float32 NegInf = FNumericLimits<fp32>::GetNegInf();
	m_MomentaryLUFS.store(NegInf, std::memory_order_relaxed);
	m_ShortTermLUFS.store(NegInf, std::memory_order_relaxed);
	m_IntegratedLUFS.store(NegInf, std::memory_order_relaxed);
}

// ----------------------------------------------------------------
// Function:	Reset
// Description: N/A
// ----------------------------------------------------------------
void FMixerDSP_LoudnessMeter::Reset(const FAudioMixInfo& Context)
{
	CalculateKWeightingCoeffs(Context.m_SampleRate);

	for (int i = 0; i < F_AUDIO_MAX_CHANNELS; i++)
	{
		m_aStage1[i] = {};
		m_aStage2[i] = {};
	}

	m_nBlockSizeInSamples = int(Context.m_SampleRate) / 10;

	ResetIntegrated();
}

// ----------------------------------------------------------------
// Function:	ResetIntegrated
// Description: N/A
// ----------------------------------------------------------------
void FMixerDSP_LoudnessMeter::ResetIntegrated()
{
	for (int i = 0; i < F_AUDIO_MAX_CHANNELS; i++)
		m_aBlockEnergy[i] = 0.0f;

	m_nBlockSamplesAccumulated = 0;

	for (int i = 0; i < RING_SIZE; i++)
		m_aRingBuffer[i] = 0.0f;
	m_iRingHead = 0;
	m_nRingCount = 0;

	for (int i = 0; i < MAX_INTEGRATED_BLOCKS; i++)
		m_aIntegratedBlocks[i] = 0.0f;
	m_nIntegratedBlockCount = 0;

	const float32 NegInf = FNumericLimits<fp32>::GetNegInf();
	m_MomentaryLUFS.store(NegInf, std::memory_order_relaxed);
	m_ShortTermLUFS.store(NegInf, std::memory_order_relaxed);
	m_IntegratedLUFS.store(NegInf, std::memory_order_relaxed);
}

// ----------------------------------------------------------------
// Function:	Process
// Description: N/A
// ----------------------------------------------------------------
void FMixerDSP_LoudnessMeter::Process(const FAudioMixInfo& Context)
{
	if (m_nBlockSizeInSamples == 0)
		return;

	const fp32* pBuffer = Context.m_pBuffer;
	const int nChannels = int(Context.m_nChannels);
	const int nFrames = int(Context.m_nFrames);

	for (int Frame = 0; Frame < nFrames; Frame++)
	{
		for (int Ch = 0; Ch < nChannels; Ch++)
		{
			const float32 X = pBuffer[Frame * nChannels + Ch];
			const float32 Y = RunBiquad(m_aStage2[Ch], m_Stage2Coeffs,
			                  RunBiquad(m_aStage1[Ch], m_Stage1Coeffs, X));
			m_aBlockEnergy[Ch] += Y * Y;
		}

		m_nBlockSamplesAccumulated++;
		if (m_nBlockSamplesAccumulated == m_nBlockSizeInSamples)
			OnBlockComplete(uint32(nChannels));
	}
}

// ----------------------------------------------------------------
// Function:	RunBiquad
// Description: N/A
// ----------------------------------------------------------------
float32 FMixerDSP_LoudnessMeter::RunBiquad(LBiquadState& rState, const LBiquadCoeffs& Coeffs, float32 X)
{
	const float32 Y = Coeffs.b[0] * X + Coeffs.b[1] * rState.x[0] + Coeffs.b[2] * rState.x[1]
	                                   - Coeffs.a[0] * rState.y[0] - Coeffs.a[1] * rState.y[1];
	rState.x[1] = rState.x[0]; rState.x[0] = X;
	rState.y[1] = rState.y[0]; rState.y[0] = Y;
	return Y;
}

// ----------------------------------------------------------------
// Function:	OnBlockComplete
// Description: N/A
// ----------------------------------------------------------------
void FMixerDSP_LoudnessMeter::OnBlockComplete(uint32 nChannels)
{
	const float32 N = float32(m_nBlockSamplesAccumulated);

	// Compute weighted mean-square power for this block (BS.1770 eq. 1)
	float32 Z = 0.0f;
	for (uint32 Ch = 0; Ch < nChannels; Ch++)
		Z += CHANNEL_WEIGHTS[Ch] * (m_aBlockEnergy[Ch] / N);

	// Reset accumulators
	for (int Ch = 0; Ch < F_AUDIO_MAX_CHANNELS; Ch++)
		m_aBlockEnergy[Ch] = 0.0f;
	m_nBlockSamplesAccumulated = 0;

	// Push to ring buffer
	m_aRingBuffer[m_iRingHead] = Z;
	m_iRingHead = (m_iRingHead + 1) % RING_SIZE;
	if (m_nRingCount < RING_SIZE)
		m_nRingCount++;

	// Push to integrated history
	if (m_nIntegratedBlockCount < MAX_INTEGRATED_BLOCKS)
		m_aIntegratedBlocks[m_nIntegratedBlockCount++] = Z;

	// Momentary: last 4 blocks (400 ms), no gate
	const float32 MomentaryPower = AverageRingPower(4, 0.0f);
	m_MomentaryLUFS.store(PowerToLUFS(MomentaryPower), std::memory_order_relaxed);

	// Short-term: last 30 blocks (3 s), no gate
	const float32 ShortTermPower = AverageRingPower(30, 0.0f);
	m_ShortTermLUFS.store(PowerToLUFS(ShortTermPower), std::memory_order_relaxed);

	// Integrated: full gated pass over history
	m_IntegratedLUFS.store(ComputeIntegratedLUFS(), std::memory_order_relaxed);
}

// ----------------------------------------------------------------
// Function:	AverageRingPower
// Description: N/A
// ----------------------------------------------------------------
float32 FMixerDSP_LoudnessMeter::AverageRingPower(int nBlocks, float32 PowerGate) const
{
	const int nCount = FMin(nBlocks, m_nRingCount);
	if (nCount == 0)
		return 0.0f;

	float32 Sum = 0.0f;
	int nValid = 0;

	for (int i = 0; i < nCount; i++)
	{
		// Walk backwards from the most recently written entry
		const int Idx = (m_iRingHead - 1 - i + RING_SIZE) % RING_SIZE;
		const float32 P = m_aRingBuffer[Idx];
		if (P > PowerGate)
		{
			Sum += P;
			nValid++;
		}
	}

	return nValid > 0 ? Sum / float32(nValid) : 0.0f;
}

// ----------------------------------------------------------------
// Function:	ComputeIntegratedLUFS
// Description: Two-pass gated loudness per EBU R128
// ----------------------------------------------------------------
float32 FMixerDSP_LoudnessMeter::ComputeIntegratedLUFS() const
{
	if (m_nIntegratedBlockCount == 0)
		return FNumericLimits<fp32>::GetNegInf();

	// LUFS = LUFS_OFFSET + 10*log10(p)  =>  p = 10^((LUFS - LUFS_OFFSET)/10)
	const float32 AbsGatePower = FMath::Pow(10.0f, (ABSOLUTE_GATE_LUFS - LUFS_OFFSET) / 10.0f);

	// Pass 1: sum blocks above absolute gate
	float32 Sum1 = 0.0f;
	int nCount1 = 0;
	for (int i = 0; i < m_nIntegratedBlockCount; i++)
	{
		if (m_aIntegratedBlocks[i] > AbsGatePower)
		{
			Sum1 += m_aIntegratedBlocks[i];
			nCount1++;
		}
	}

	if (nCount1 == 0)
		return FNumericLimits<fp32>::GetNegInf();

	// Relative gate: -10 LU below the ungated mean power
	const float32 UngatedMean = Sum1 / float32(nCount1);
	const float32 RelGatePower = FMath::Pow(10.0f, (PowerToLUFS(UngatedMean) + RELATIVE_GATE_OFFSET - LUFS_OFFSET) / 10.0f);
	const float32 CombinedGatePower = FMax(AbsGatePower, RelGatePower);

	// Pass 2: sum blocks above combined gate
	float32 Sum2 = 0.0f;
	int nCount2 = 0;
	for (int i = 0; i < m_nIntegratedBlockCount; i++)
	{
		if (m_aIntegratedBlocks[i] > CombinedGatePower)
		{
			Sum2 += m_aIntegratedBlocks[i];
			nCount2++;
		}
	}

	if (nCount2 == 0)
		return FNumericLimits<fp32>::GetNegInf();

	return PowerToLUFS(Sum2 / float32(nCount2));
}

// ----------------------------------------------------------------
// Function:	PowerToLUFS
// Description: N/A
// ----------------------------------------------------------------
float32 FMixerDSP_LoudnessMeter::PowerToLUFS(float32 Power)
{
	if (Power <= 0.0f)
		return FNumericLimits<fp32>::GetNegInf();

	return LUFS_OFFSET + 10.0f * FMath::Log10(Power);
}

// ----------------------------------------------------------------
// Function:	CalculateKWeightingCoeffs
// Description: Computes K-weighting biquad coefficients per ITU-R BS.1770-4
// ----------------------------------------------------------------
void FMixerDSP_LoudnessMeter::CalculateKWeightingCoeffs(uint32 SampleRate)
{
	// Hardcoded coefficients validated against EBU Tech 3341 test vectors.
	// Floating-point coefficients from the ITU-R BS.1770-4 reference implementation.
	if (SampleRate == 48000)
	{
		// Pre-filter (high-shelf)
		m_Stage1Coeffs = { { 1.53512485958697f, -2.69169618940638f, 1.19839281085285f }, { -1.69065929318241f, 0.73248077421585f } };
		// RLB high-pass
		m_Stage2Coeffs = { { 1.0f, -2.0f, 1.0f }, { -1.99004745483398f, 0.99007225036621f } };
	}
	else if (SampleRate == 44100)
	{
		// Pre-filter (high-shelf)
		m_Stage1Coeffs = { { 1.53090959939878f, -2.64986487966517f, 1.16008625989551f }, { -1.66186803898131f, 0.70322980885150f } };
		// RLB high-pass
		m_Stage2Coeffs = { { 1.0f, -2.0f, 1.0f }, { -1.98917227768738f, 0.98922605170344f } };
	}
	else
	{
		const float32 Sqrt2 = 1.41421356237f; // sqrt(2)

		// Generic bilinear-transform derivation for arbitrary sample rates.
		//
		// Stage 1: High-shelf bilinear transform
		//   Analog: f0 = 1681.97 Hz, +4 dB shelf gain
		//   (Matches the standard's "head acoustic" compensation filter)
		{
			const float32 Vh = 1.58489319246f; // 10^(4/20), +4 dB linear gain
			const float32 Vb = 1.25892541179f; // sqrt(Vh)
			const float32 F0 = 1681.97f;
			const float32 K = FMath::Tan(FMath::Numbers<float32>::PI * F0 / float32(SampleRate));
			const float32 K2 = K * K;
			const float32 D = 1.0f + Sqrt2 * K + K2;

			m_Stage1Coeffs.b[0] = (Vh + Vb * Sqrt2 * K + K2) / D;
			m_Stage1Coeffs.b[1] = 2.0f * (K2 - Vh) / D;
			m_Stage1Coeffs.b[2] = (Vh - Vb * Sqrt2 * K + K2) / D;
			m_Stage1Coeffs.a[0] = 2.0f * (K2 - 1.0f) / D;
			m_Stage1Coeffs.a[1] = (1.0f - Sqrt2 * K + K2) / D;
		}

		// Stage 2: 2nd-order Butterworth high-pass at 38.135 Hz
		{
			const float32 Fc = 38.135f;
			const float32 K = FMath::Tan(FMath::Numbers<float32>::PI * Fc / float32(SampleRate));
			const float32 K2 = K * K;
			const float32 D = K2 + Sqrt2 * K + 1.0f;

			m_Stage2Coeffs.b[0] = 1.0f / D;
			m_Stage2Coeffs.b[1] = -2.0f / D;
			m_Stage2Coeffs.b[2] = 1.0f / D;
			m_Stage2Coeffs.a[0] = 2.0f * (K2 - 1.0f) / D;
			m_Stage2Coeffs.a[1] = (K2 - Sqrt2 * K + 1.0f) / D;
		}
	}
}

