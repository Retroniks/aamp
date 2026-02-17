// ----------------------------------------------------------------
// File: dsp_limiter.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/audio/base/audioutil.h>
#include <framework/audio/base/mixer/mixer.h>
#include "dsp_limiter.h"

// ----------------------------------------------------------------
// Function:	FMixerDSP_Limiter
// Description: N/A
// ----------------------------------------------------------------
FMixerDSP_Limiter::FMixerDSP_Limiter(float32 ThresholddB, float32 ReleaseTime)
{
	m_Threshold = FAudioUtil::ConvertdB2Linear(ThresholddB);
	m_ReleaseTime = ReleaseTime;
	m_EnvelopeState = m_Threshold;
}

// ----------------------------------------------------------------
// Function:	Reset
// Description: N/A
// ----------------------------------------------------------------
void FMixerDSP_Limiter::Reset(const FAudioMixInfo& Context)
{
	m_ReleaseEnvelope.Initialize(Context.m_SampleRate, m_ReleaseTime);
}

// ----------------------------------------------------------------
// Function:	Process
// Description:	Dispatches to channel-count specializations.
// ----------------------------------------------------------------
void FMixerDSP_Limiter::Process(const FAudioMixInfo& Context)
{
	if (Context.m_nChannels == 2)
		ProcessStereo(Context.m_pBuffer, Context.m_nSamples);
	else if (Context.m_nChannels == 6)
		Process6(Context.m_pBuffer, Context.m_nSamples);
	else if (Context.m_nChannels == 8)
		Process8(Context.m_pBuffer, Context.m_nSamples);
	else
		ProcessAny(Context.m_pBuffer, Context.m_nSamples, Context.m_nChannels);
}

// ----------------------------------------------------------------
// Function:	ProcessAny
// Description:	Generic scalar path for any channel count.
// ----------------------------------------------------------------
void FMixerDSP_Limiter::ProcessAny(float32* pBuffer, int nSamples, int nChannels)
{
	float32 LinkedLevel = 0.0f;
	float32 GainReduction = 1.0f;

	for (int i = 0; i < nSamples; i += nChannels)
	{
		LinkedLevel = 0.0f;

		for (int c = 0; c < nChannels; c++)
			LinkedLevel = FMax(LinkedLevel, FMath::Abs(pBuffer[i + c]));

		GainReduction = RunEnvelopes(LinkedLevel);

		if (GainReduction < 1.0f)
		{
			for (int c = 0; c < nChannels; c++)
				pBuffer[i + c] *= GainReduction;
		}
	}

	m_LastLevel = LinkedLevel;
	m_LastGainReduction = GainReduction;
}

// ----------------------------------------------------------------
// Function:	ProcessStereo
// Description:	SIMD-optimized path for stereo (2.0). Processes
//				4 frames (8 samples) at a time. Each v128 load
//				gives 2 frames of LR pairs.
// ----------------------------------------------------------------
void FMixerDSP_Limiter::ProcessStereo(float32* pBuffer, int nSamples)
{
	v128 vEnvelopeState = v128::Scalar(m_EnvelopeState);
	v128 vGainReduction = v128::Scalar(1.0f);
	v128 vLinkedLevel = v128::Zero();

	// Process 4 frames (8 samples) per iteration
	int i = 0;
	for (; i <= nSamples - 8; i += 8)
	{
		// Load 4 stereo frames: [L0 R0 L1 R1] [L2 R2 L3 R3]
		const v128 vIn0 = v128::Load(pBuffer + i);
		const v128 vIn1 = v128::Load(pBuffer + i + 4);

		// Absolute values
		const v128 vAbs0 = v128::Abs(vIn0);	// [|L0| |R0| |L1| |R1|]
		const v128 vAbs1 = v128::Abs(vIn1);	// [|L2| |R2| |L3| |R3|]

		// Max of L,R per frame: shuffle to align channels then max
		// Swap L<->R within each pair, then max with original
		const v128 vSwap0 = v128::Shuffle1<1, 0, 3, 2>(vAbs0);	// [|R0| |L0| |R1| |L1|]
		const v128 vSwap1 = v128::Shuffle1<1, 0, 3, 2>(vAbs1);	// [|R2| |L2| |R3| |L3|]
		const v128 vMax0 = v128::Max(vAbs0, vSwap0);			// [max0 max0 max1 max1]
		const v128 vMax1 = v128::Max(vAbs1, vSwap1);			// [max2 max2 max3 max3]

		// Pack per-frame peaks into one vector: [max0 max1 max2 max3]
		// Take elements 0,2 from each
		const v128 vPeaks02 = v128::Shuffle1<0, 2, 0, 2>(vMax0);	// [max0 max1 max0 max1]
		const v128 vPeaks23 = v128::Shuffle1<0, 2, 0, 2>(vMax1);	// [max2 max3 max2 max3]
		vLinkedLevel = v128::Select<0, 0, 1, 1>(vPeaks02, vPeaks23);	// [max0 max1 max2 max3]

		// Run envelope follower on 4 frames
		vGainReduction = RunEnvelopes4(vLinkedLevel, vEnvelopeState);

		// Expand gain reduction to match stereo layout: [g0 g0 g1 g1] [g2 g2 g3 g3]
		const v128 vGR0 = v128::Shuffle1<0, 0, 1, 1>(vGainReduction);
		const v128 vGR1 = v128::Shuffle1<2, 2, 3, 3>(vGainReduction);

		v128::Store(v128::Mul(vIn0, vGR0), pBuffer + i);
		v128::Store(v128::Mul(vIn1, vGR1), pBuffer + i + 4);
	}

	// Store envelope state back
	m_EnvelopeState = v128::Extract<0>(vEnvelopeState);

	// Scalar tail
	float32 LinkedLevel = 0.0f;
	float32 GainReduction = 1.0f;

	for (; i < nSamples; i += 2)
	{
		LinkedLevel = FMax(FMath::Abs(pBuffer[i]), FMath::Abs(pBuffer[i + 1]));
		GainReduction = RunEnvelopes(LinkedLevel);

		if (GainReduction < 1.0f)
		{
			pBuffer[i] *= GainReduction;
			pBuffer[i + 1] *= GainReduction;
		}
	}

	m_LastLevel = LinkedLevel;
	m_LastGainReduction = GainReduction;
}

// ----------------------------------------------------------------
// Function:	Process6
// Description:	SIMD-optimized path for 5.1 (6 channels).
//				Processes 4 frames (24 samples) at a time.
//				Each frame spans 1.5 v128 registers, so 4 frames
//				map to 6 v128 loads. Registers are named by which
//				frames they contain: 0000 = pure frame 0 (4 ch),
//				0011 = boundary (2 ch frame 0, 2 ch frame 1), etc.
// ----------------------------------------------------------------
void FMixerDSP_Limiter::Process6(float32* pBuffer, int nSamples)
{
	v128 vEnvelopeState = v128::Scalar(m_EnvelopeState);
	v128 vGainReduction = v128::Scalar(1.0f);
	v128 vLinkedLevel = v128::Zero();

	// Process 4 frames (24 samples) per iteration
	int i = 0;
	for (; i <= nSamples - 24; i += 24)
	{
		const v128 vIn0 = v128::Load(pBuffer + i);
		const v128 vIn1 = v128::Load(pBuffer + i + 4);
		const v128 vIn2 = v128::Load(pBuffer + i + 8);
		const v128 vIn3 = v128::Load(pBuffer + i + 12);
		const v128 vIn4 = v128::Load(pBuffer + i + 16);
		const v128 vIn5 = v128::Load(pBuffer + i + 20);

		// Abs — named by frame content
		const v128 vFrame0000 = v128::Abs(vIn0);	// frame 0: 4 of 6 channels
		const v128 vFrame0011 = v128::Abs(vIn1);	// boundary: 2 ch frame 0, 2 ch frame 1
		const v128 vFrame1111 = v128::Abs(vIn2);	// frame 1: 4 of 6 channels
		const v128 vFrame2222 = v128::Abs(vIn3);	// frame 2: 4 of 6 channels
		const v128 vFrame2233 = v128::Abs(vIn4);	// boundary: 2 ch frame 2, 2 ch frame 3
		const v128 vFrame3333 = v128::Abs(vIn5);	// frame 3: 4 of 6 channels

		// Reduce the pure 4-channel registers: swap halves and max
		v128 vTemp0 = v128::Max(vFrame0000, v128::Shuffle1<2, 3, 0, 1>(vFrame0000));
		v128 vTemp1 = v128::Max(vFrame1111, v128::Shuffle1<2, 3, 0, 1>(vFrame1111));
		v128 vTemp2 = v128::Max(vFrame2222, v128::Shuffle1<2, 3, 0, 1>(vFrame2222));
		v128 vTemp3 = v128::Max(vFrame3333, v128::Shuffle1<2, 3, 0, 1>(vFrame3333));

		// Merge pairs, max with boundary registers, then final reduce
		vTemp0 = v128::Shuffle2<0, 1, 0, 1>(vTemp0, vTemp1);			// [p0a p0b p1a p1b]
		vTemp2 = v128::Shuffle2<0, 1, 0, 1>(vTemp2, vTemp3);			// [p2a p2b p3a p3b]
		vTemp0 = v128::Max(vTemp0, vFrame0011);							// include boundary channels
		vTemp2 = v128::Max(vTemp2, vFrame2233);
		vTemp0 = v128::Max(vTemp0, v128::Shuffle1<1, 0, 3, 2>(vTemp0));	// final pair-swap reduce
		vTemp2 = v128::Max(vTemp2, v128::Shuffle1<1, 0, 3, 2>(vTemp2));

		// Pack peaks: [peak0 peak1 peak2 peak3]
		vLinkedLevel = v128::Shuffle2<0, 1, 0, 1>(
			v128::Shuffle1<0, 2, 0, 2>(vTemp0),
			v128::Shuffle1<0, 2, 0, 2>(vTemp2));

		// Run envelope follower on 4 frames
		vGainReduction = RunEnvelopes4(vLinkedLevel, vEnvelopeState);

		// Expand and apply gain reduction per frame
		const v128 vGR0 = v128::Splat<0>(vGainReduction);
		const v128 vGR1 = v128::Splat<1>(vGainReduction);
		const v128 vGR2 = v128::Splat<2>(vGainReduction);
		const v128 vGR3 = v128::Splat<3>(vGainReduction);
		const v128 vGR01 = v128::Select<0, 0, 1, 1>(vGR0, vGR1);	// [g0 g0 g1 g1]
		const v128 vGR23 = v128::Select<0, 0, 1, 1>(vGR2, vGR3);	// [g2 g2 g3 g3]

		v128::Store(v128::Mul(vIn0, vGR0), pBuffer + i);
		v128::Store(v128::Mul(vIn1, vGR01), pBuffer + i + 4);
		v128::Store(v128::Mul(vIn2, vGR1), pBuffer + i + 8);
		v128::Store(v128::Mul(vIn3, vGR2), pBuffer + i + 12);
		v128::Store(v128::Mul(vIn4, vGR23), pBuffer + i + 16);
		v128::Store(v128::Mul(vIn5, vGR3), pBuffer + i + 20);
	}

	// Store envelope state back
	m_EnvelopeState = v128::Extract<0>(vEnvelopeState);

	// Scalar tail
	float32 LinkedLevel = 0.0f;
	float32 GainReduction = 1.0f;

	for (; i < nSamples; i += 6)
	{
		LinkedLevel = 0.0f;
		for (int c = 0; c < 6; c++)
			LinkedLevel = FMax(LinkedLevel, FMath::Abs(pBuffer[i + c]));

		GainReduction = RunEnvelopes(LinkedLevel);

		if (GainReduction < 1.0f)
		{
			for (int c = 0; c < 6; c++)
				pBuffer[i + c] *= GainReduction;
		}
	}

	m_LastLevel = LinkedLevel;
	m_LastGainReduction = GainReduction;
}

// ----------------------------------------------------------------
// Function:	Process8
// Description:	SIMD-optimized path for 7.1 (8 channels).
//				Processes 4 frames (32 samples) at a time.
//				Each frame is exactly 2 v128 registers, making
//				the layout very clean.
// ----------------------------------------------------------------
void FMixerDSP_Limiter::Process8(float32* pBuffer, int nSamples)
{
	v128 vEnvelopeState = v128::Scalar(m_EnvelopeState);
	v128 vGainReduction = v128::Scalar(1.0f);
	v128 vLinkedLevel = v128::Zero();

	// Process 4 frames (32 samples) per iteration
	int i = 0;
	for (; i <= nSamples - 32; i += 32)
	{
		// Load 4 frames, each frame = 2 v128 (8 channels)
		const v128 vIn0 = v128::Load(pBuffer + i);		// frame 0, ch 0-3
		const v128 vIn1 = v128::Load(pBuffer + i + 4);	// frame 0, ch 4-7
		const v128 vIn2 = v128::Load(pBuffer + i + 8);	// frame 1, ch 0-3
		const v128 vIn3 = v128::Load(pBuffer + i + 12);	// frame 1, ch 4-7
		const v128 vIn4 = v128::Load(pBuffer + i + 16);	// frame 2, ch 0-3
		const v128 vIn5 = v128::Load(pBuffer + i + 20);	// frame 2, ch 4-7
		const v128 vIn6 = v128::Load(pBuffer + i + 24);	// frame 3, ch 0-3
		const v128 vIn7 = v128::Load(pBuffer + i + 28);	// frame 3, ch 4-7

		// Peak per frame: max the two halves, then reduce to scalar
		v128 vPeak0 = v128::Max(v128::Abs(vIn0), v128::Abs(vIn1));
		v128 vPeak1 = v128::Max(v128::Abs(vIn2), v128::Abs(vIn3));
		v128 vPeak2 = v128::Max(v128::Abs(vIn4), v128::Abs(vIn5));
		v128 vPeak3 = v128::Max(v128::Abs(vIn6), v128::Abs(vIn7));

		// Horizontal max reduce each: swap halves and max
		vPeak0 = v128::Max(vPeak0, v128::Shuffle1<2, 3, 0, 1>(vPeak0));
		vPeak1 = v128::Max(vPeak1, v128::Shuffle1<2, 3, 0, 1>(vPeak1));
		vPeak2 = v128::Max(vPeak2, v128::Shuffle1<2, 3, 0, 1>(vPeak2));
		vPeak3 = v128::Max(vPeak3, v128::Shuffle1<2, 3, 0, 1>(vPeak3));

		vPeak0 = v128::Max(vPeak0, v128::Shuffle1<1, 0, 3, 2>(vPeak0));
		vPeak1 = v128::Max(vPeak1, v128::Shuffle1<1, 0, 3, 2>(vPeak1));
		vPeak2 = v128::Max(vPeak2, v128::Shuffle1<1, 0, 3, 2>(vPeak2));
		vPeak3 = v128::Max(vPeak3, v128::Shuffle1<1, 0, 3, 2>(vPeak3));

		// Pack: [peak0, peak1, peak2, peak3]
		const v128 v01 = v128::Shuffle2<0, 1, 0, 1>(vPeak0, vPeak1);
		const v128 v23 = v128::Shuffle2<0, 1, 0, 1>(vPeak2, vPeak3);
		vLinkedLevel = v128::Shuffle2<0, 1, 0, 1>(v01, v23);

		// Run envelope follower on 4 frames
		vGainReduction = RunEnvelopes4(vLinkedLevel, vEnvelopeState);

		// Apply: each frame gets the same gain across all 8 channels
		const v128 vGR0 = v128::Splat<0>(vGainReduction);
		const v128 vGR1 = v128::Splat<1>(vGainReduction);
		const v128 vGR2 = v128::Splat<2>(vGainReduction);
		const v128 vGR3 = v128::Splat<3>(vGainReduction);

		v128::Store(v128::Mul(vIn0, vGR0), pBuffer + i);
		v128::Store(v128::Mul(vIn1, vGR0), pBuffer + i + 4);
		v128::Store(v128::Mul(vIn2, vGR1), pBuffer + i + 8);
		v128::Store(v128::Mul(vIn3, vGR1), pBuffer + i + 12);
		v128::Store(v128::Mul(vIn4, vGR2), pBuffer + i + 16);
		v128::Store(v128::Mul(vIn5, vGR2), pBuffer + i + 20);
		v128::Store(v128::Mul(vIn6, vGR3), pBuffer + i + 24);
		v128::Store(v128::Mul(vIn7, vGR3), pBuffer + i + 28);
	}

	// Store envelope state back
	m_EnvelopeState = v128::Extract<0>(vEnvelopeState);

	// Scalar tail
	float32 LinkedLevel = 0.0f;
	float32 GainReduction = 1.0f;

	for (; i < nSamples; i += 8)
	{
		LinkedLevel = 0.0f;
		for (int c = 0; c < 8; c++)
			LinkedLevel = FMax(LinkedLevel, FMath::Abs(pBuffer[i + c]));

		GainReduction = RunEnvelopes(LinkedLevel);

		if (GainReduction < 1.0f)
		{
			for (int c = 0; c < 8; c++)
				pBuffer[i + c] *= GainReduction;
		}
	}

	m_LastLevel = LinkedLevel;
	m_LastGainReduction = GainReduction;
}

//////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	FMixerDSP_LimiterApply::Reset
// Description: N/A
// ----------------------------------------------------------------
void FMixerDSP_LimiterApply::Reset(const FAudioMixInfo&)
{
}

// ----------------------------------------------------------------
// Function:	FMixerDSP_LimiterApply::Process
// Description:	Applies the gain reduction from the associated
//				limiter uniformly to the entire buffer. Uses SIMD
//				to process 16 samples at a time.
// ----------------------------------------------------------------
void FMixerDSP_LimiterApply::Process(const FAudioMixInfo& Context)
{
	float32* pBuffer = Context.m_pBuffer;
	const int nSamples = Context.m_nSamples;
	const float32 GainReduction = m_pLimiter->GetGainReduction();

	if (GainReduction >= 1.0f)
		return;

	const v128 vGR = v128::Scalar(GainReduction);

	// SIMD: 16 samples per iteration
	int i = 0;
	for (; i <= nSamples - 16; i += 16)
	{
		v128::Store(v128::Mul(v128::Load(pBuffer + i),      vGR), pBuffer + i);
		v128::Store(v128::Mul(v128::Load(pBuffer + i + 4),  vGR), pBuffer + i + 4);
		v128::Store(v128::Mul(v128::Load(pBuffer + i + 8),  vGR), pBuffer + i + 8);
		v128::Store(v128::Mul(v128::Load(pBuffer + i + 12), vGR), pBuffer + i + 12);
	}

	// Scalar tail
	for (; i < nSamples; i++)
		pBuffer[i] *= GainReduction;
}
