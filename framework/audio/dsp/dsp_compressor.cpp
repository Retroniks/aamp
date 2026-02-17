// ----------------------------------------------------------------
// File: dsp_compressor.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/audio/base/audioutil.h>
#include <framework/audio/base/mixer/mixer.h>
#include "dsp_compressor.h"

// ----------------------------------------------------------------
// Function:	FMixerDSP_Compressor
// Description: N/A
// ----------------------------------------------------------------
FMixerDSP_Compressor::FMixerDSP_Compressor(const FCompressorParams& Params, bool bApply)
{
	m_Params = Params;
	m_ThresholddB = Params.m_ThresholddB;
	m_MakeupGain = Params.m_MakeupGain;
	m_EnvelopeState = DC_OFFSET;
	m_MeanSquare = DC_OFFSET;
	m_bUseRMS = Params.m_bUseRMS;
	m_bApply = bApply;
	m_RatioMinusOne = Params.m_Ratio - 1.0f;
}

// ----------------------------------------------------------------
// Function:	Reset
// Description: N/A
// ----------------------------------------------------------------
void FMixerDSP_Compressor::Reset(const FAudioMixInfo& Context)
{
	m_AttackEnvelope.Initialize(Context.m_SampleRate, m_Params.m_AttackTime);
	m_ReleaseEnvelope.Initialize(Context.m_SampleRate, m_Params.m_ReleaseTime);
	m_MeanSquareEnvelope.Initialize(Context.m_SampleRate, m_Params.m_RMSWindow);
}

// ----------------------------------------------------------------
// Function:	Process
// Description: Dispatches to channel-count and mode specializations.
// ----------------------------------------------------------------
void FMixerDSP_Compressor::Process(const FAudioMixInfo& Context)
{
	if (m_bApply)
	{
		if (m_bUseRMS)
		{
			if (Context.m_nChannels == 2)
				ProcessStereoRMS(Context.m_pBuffer, Context.m_nSamples);
			else if (Context.m_nChannels == 6)
				Process6RMS(Context.m_pBuffer, Context.m_nSamples);
			else if (Context.m_nChannels == 8)
				Process8RMS(Context.m_pBuffer, Context.m_nSamples);
			else
				ProcessAnyRMS(Context.m_pBuffer, Context.m_nSamples, Context.m_nChannels);
		}
		else
		{
			if (Context.m_nChannels == 2)
				ProcessStereoPeak(Context.m_pBuffer, Context.m_nSamples);
			else if (Context.m_nChannels == 6)
				Process6Peak(Context.m_pBuffer, Context.m_nSamples);
			else if (Context.m_nChannels == 8)
				Process8Peak(Context.m_pBuffer, Context.m_nSamples);
			else
				ProcessAnyPeak(Context.m_pBuffer, Context.m_nSamples, Context.m_nChannels);
		}
	}
	else
	{
		if (m_bUseRMS)
		{
			if (Context.m_nChannels == 2)
				ProcessStereoCalcRMS(Context.m_pBuffer, Context.m_nSamples);
			else if (Context.m_nChannels == 6)
				Process6CalcRMS(Context.m_pBuffer, Context.m_nSamples);
			else if (Context.m_nChannels == 8)
				Process8CalcRMS(Context.m_pBuffer, Context.m_nSamples);
			else
				ProcessAnyCalcRMS(Context.m_pBuffer, Context.m_nSamples, Context.m_nChannels);
		}
		else
		{
			if (Context.m_nChannels == 2)
				ProcessStereoCalcPeak(Context.m_pBuffer, Context.m_nSamples);
			else if (Context.m_nChannels == 6)
				Process6CalcPeak(Context.m_pBuffer, Context.m_nSamples);
			else if (Context.m_nChannels == 8)
				Process8CalcPeak(Context.m_pBuffer, Context.m_nSamples);
			else
				ProcessAnyCalcPeak(Context.m_pBuffer, Context.m_nSamples, Context.m_nChannels);
		}
	}
}

// ================================================================
// Scalar (any channel count)
// ================================================================

// ----------------------------------------------------------------
// Function:	ProcessAnyPeak
// Description: Generic scalar path with peak detection, apply.
// ----------------------------------------------------------------
void FMixerDSP_Compressor::ProcessAnyPeak(float32* pBuffer, int nSamples, int nChannels)
{
	float32 LinkedLevel = 0.0f;
	float32 GainReduction = 0.0f;

	for (int i = 0; i < nSamples; i += nChannels)
	{
		LinkedLevel = 0.0f;
		for (int c = 0; c < nChannels; c++)
			LinkedLevel = FMax(LinkedLevel, FMath::Abs(pBuffer[i + c]));

		GainReduction = RunEnvelopes(LinkedLevel);

		for (int c = 0; c < nChannels; c++)
			pBuffer[i + c] *= GainReduction;
	}

	m_LastLevel = LinkedLevel;
	m_LastGainReduction = GainReduction;
}

// ----------------------------------------------------------------
// Function:	ProcessAnyRMS
// Description: Generic scalar path with RMS detection, apply.
// ----------------------------------------------------------------
void FMixerDSP_Compressor::ProcessAnyRMS(float32* pBuffer, int nSamples, int nChannels)
{
	float32 RMS = 0.0f;
	float32 GainReduction = 0.0f;

	for (int i = 0; i < nSamples; i += nChannels)
	{
		float32 SquareSum = 0.0f;
		for (int c = 0; c < nChannels; c++)
			SquareSum += pBuffer[i + c] * pBuffer[i + c];

		m_MeanSquareEnvelope.Run(SquareSum + DC_OFFSET, m_MeanSquare);

		RMS = FMath::Sqrt(m_MeanSquare);
		GainReduction = RunEnvelopes(RMS);

		for (int c = 0; c < nChannels; c++)
			pBuffer[i + c] *= GainReduction;
	}

	m_LastLevel = RMS;
	m_LastGainReduction = GainReduction;
}

// ----------------------------------------------------------------
// Function:	ProcessAnyCalcPeak
// Description: Generic scalar path with peak detection, calc-only.
// ----------------------------------------------------------------
void FMixerDSP_Compressor::ProcessAnyCalcPeak(const float32* pBuffer, int nSamples, int nChannels)
{
	float32 LinkedLevel = 0.0f;
	float32 GainReduction = 0.0f;

	for (int i = 0; i < nSamples; i += nChannels)
	{
		LinkedLevel = 0.0f;
		for (int c = 0; c < nChannels; c++)
			LinkedLevel = FMax(LinkedLevel, FMath::Abs(pBuffer[i + c]));

		GainReduction = RunEnvelopes(LinkedLevel);
	}

	m_LastLevel = LinkedLevel;
	m_LastGainReduction = GainReduction;
}

// ----------------------------------------------------------------
// Function:	ProcessAnyCalcRMS
// Description: Generic scalar path with RMS detection, calc-only.
// ----------------------------------------------------------------
void FMixerDSP_Compressor::ProcessAnyCalcRMS(const float32* pBuffer, int nSamples, int nChannels)
{
	float32 RMS = 0.0f;
	float32 GainReduction = 0.0f;

	for (int i = 0; i < nSamples; i += nChannels)
	{
		float32 SquareSum = 0.0f;
		for (int c = 0; c < nChannels; c++)
			SquareSum += pBuffer[i + c] * pBuffer[i + c];

		m_MeanSquareEnvelope.Run(SquareSum + DC_OFFSET, m_MeanSquare);

		RMS = FMath::Sqrt(m_MeanSquare);
		GainReduction = RunEnvelopes(RMS);
	}

	m_LastLevel = RMS;
	m_LastGainReduction = GainReduction;
}

// ================================================================
// Stereo (2.0) SIMD specializations
// ================================================================

// ----------------------------------------------------------------
// Function:	ProcessStereoPeak
// Description: SIMD stereo path with peak detection, apply.
//				Processes 4 frames (8 samples) at a time.
// ----------------------------------------------------------------
void FMixerDSP_Compressor::ProcessStereoPeak(float32* pBuffer, int nSamples)
{
	v128 vEnvelopeState = v128::Scalar(m_EnvelopeState);
	v128 vGainReduction = v128::Zero();
	v128 vLinkedLevel = v128::Zero();

	int i = 0;
	for (; i <= nSamples - 8; i += 8)
	{
		const v128 vIn0 = v128::Load(pBuffer + i);
		const v128 vIn1 = v128::Load(pBuffer + i + 4);

		// Peak detection: max(|L|, |R|) per frame
		const v128 vAbs0 = v128::Abs(vIn0);
		const v128 vAbs1 = v128::Abs(vIn1);
		const v128 vSwap0 = v128::Shuffle1<1, 0, 3, 2>(vAbs0);
		const v128 vSwap1 = v128::Shuffle1<1, 0, 3, 2>(vAbs1);
		const v128 vMax0 = v128::Max(vAbs0, vSwap0);
		const v128 vMax1 = v128::Max(vAbs1, vSwap1);

		// Pack: [peak0 peak1 peak2 peak3]
		const v128 vPeaks02 = v128::Shuffle1<0, 2, 0, 2>(vMax0);
		const v128 vPeaks23 = v128::Shuffle1<0, 2, 0, 2>(vMax1);
		vLinkedLevel = v128::Select<0, 0, 1, 1>(vPeaks02, vPeaks23);

		vGainReduction = RunEnvelopes4(vLinkedLevel, vEnvelopeState);

		// Expand and apply: [g0 g0 g1 g1] [g2 g2 g3 g3]
		const v128 vGR0 = v128::Shuffle1<0, 0, 1, 1>(vGainReduction);
		const v128 vGR1 = v128::Shuffle1<2, 2, 3, 3>(vGainReduction);

		v128::Store(v128::Mul(vIn0, vGR0), pBuffer + i);
		v128::Store(v128::Mul(vIn1, vGR1), pBuffer + i + 4);
	}

	m_EnvelopeState = v128::Extract<0>(vEnvelopeState);

	// Scalar tail
	float32 LinkedLevel = 0.0f;
	float32 GainReduction = 0.0f;

	for (; i < nSamples; i += 2)
	{
		LinkedLevel = FMax(FMath::Abs(pBuffer[i]), FMath::Abs(pBuffer[i + 1]));
		GainReduction = RunEnvelopes(LinkedLevel);
		pBuffer[i] *= GainReduction;
		pBuffer[i + 1] *= GainReduction;
	}

	m_LastLevel = LinkedLevel;
	m_LastGainReduction = GainReduction;
}

// ----------------------------------------------------------------
// Function:	ProcessStereoRMS
// Description: SIMD stereo path with RMS detection, apply.
//				Processes 4 frames (8 samples) at a time.
// ----------------------------------------------------------------
void FMixerDSP_Compressor::ProcessStereoRMS(float32* pBuffer, int nSamples)
{
	v128 vMeanSquare = v128::Scalar(m_MeanSquare);
	v128 vEnvelopeState = v128::Scalar(m_EnvelopeState);
	v128 vGainReduction = v128::Zero();
	v128 vRMS = v128::Zero();

	int i = 0;
	for (; i <= nSamples - 8; i += 8)
	{
		const v128 vIn0 = v128::Load(pBuffer + i);
		const v128 vIn1 = v128::Load(pBuffer + i + 4);

		// Square sums per frame: sum(ch^2) for each of the 4 frames
		const v128 vSq0 = v128::Mul(vIn0, vIn0);	// [L0^2 R0^2 L1^2 R1^2]
		const v128 vSq1 = v128::Mul(vIn1, vIn1);	// [L2^2 R2^2 L3^2 R3^2]
		const v128 vSwap0 = v128::Shuffle1<1, 0, 3, 2>(vSq0);
		const v128 vSwap1 = v128::Shuffle1<1, 0, 3, 2>(vSq1);
		const v128 vSum0 = v128::Add(vSq0, vSwap0);	// [sum0 sum0 sum1 sum1]
		const v128 vSum1 = v128::Add(vSq1, vSwap1);	// [sum2 sum2 sum3 sum3]

		// Pack: [sum0 sum1 sum2 sum3]
		const v128 vSums02 = v128::Shuffle1<0, 2, 0, 2>(vSum0);
		const v128 vSums23 = v128::Shuffle1<0, 2, 0, 2>(vSum1);
		const v128 vSquareSums = v128::Select<0, 0, 1, 1>(vSums02, vSums23);

		vRMS = v128::Sqrt(m_MeanSquareEnvelope.Run4(vSquareSums, vMeanSquare));
		vGainReduction = RunEnvelopes4(vRMS, vEnvelopeState);

		// Expand and apply
		const v128 vGR0 = v128::Shuffle1<0, 0, 1, 1>(vGainReduction);
		const v128 vGR1 = v128::Shuffle1<2, 2, 3, 3>(vGainReduction);

		v128::Store(v128::Mul(vIn0, vGR0), pBuffer + i);
		v128::Store(v128::Mul(vIn1, vGR1), pBuffer + i + 4);
	}

	m_EnvelopeState = v128::Extract<0>(vEnvelopeState);
	m_MeanSquare = v128::Extract<0>(vMeanSquare);

	// Scalar tail
	float32 RMS = 0.0f;
	float32 GainReduction = 0.0f;

	for (; i < nSamples; i += 2)
	{
		const float32 SquareSum = pBuffer[i] * pBuffer[i] + pBuffer[i + 1] * pBuffer[i + 1];
		m_MeanSquareEnvelope.Run(SquareSum + DC_OFFSET, m_MeanSquare);
		RMS = FMath::Sqrt(m_MeanSquare);
		GainReduction = RunEnvelopes(RMS);
		pBuffer[i] *= GainReduction;
		pBuffer[i + 1] *= GainReduction;
	}

	m_LastLevel = RMS;
	m_LastGainReduction = GainReduction;
}

// ----------------------------------------------------------------
// Function:	ProcessStereoCalcPeak
// Description: SIMD stereo path with peak detection, calc-only.
// ----------------------------------------------------------------
void FMixerDSP_Compressor::ProcessStereoCalcPeak(const float32* pBuffer, int nSamples)
{
	v128 vEnvelopeState = v128::Scalar(m_EnvelopeState);
	v128 vGainReduction = v128::Zero();
	v128 vLinkedLevel = v128::Zero();

	int i = 0;
	for (; i <= nSamples - 8; i += 8)
	{
		const v128 vIn0 = v128::Load(pBuffer + i);
		const v128 vIn1 = v128::Load(pBuffer + i + 4);

		const v128 vAbs0 = v128::Abs(vIn0);
		const v128 vAbs1 = v128::Abs(vIn1);
		const v128 vSwap0 = v128::Shuffle1<1, 0, 3, 2>(vAbs0);
		const v128 vSwap1 = v128::Shuffle1<1, 0, 3, 2>(vAbs1);
		const v128 vMax0 = v128::Max(vAbs0, vSwap0);
		const v128 vMax1 = v128::Max(vAbs1, vSwap1);

		const v128 vPeaks02 = v128::Shuffle1<0, 2, 0, 2>(vMax0);
		const v128 vPeaks23 = v128::Shuffle1<0, 2, 0, 2>(vMax1);
		vLinkedLevel = v128::Select<0, 0, 1, 1>(vPeaks02, vPeaks23);

		vGainReduction = RunEnvelopes4(vLinkedLevel, vEnvelopeState);
	}

	m_EnvelopeState = v128::Extract<0>(vEnvelopeState);

	float32 LinkedLevel = 0.0f;
	float32 GainReduction = 0.0f;

	for (; i < nSamples; i += 2)
	{
		LinkedLevel = FMax(FMath::Abs(pBuffer[i]), FMath::Abs(pBuffer[i + 1]));
		GainReduction = RunEnvelopes(LinkedLevel);
	}

	m_LastLevel = LinkedLevel;
	m_LastGainReduction = GainReduction;
}

// ----------------------------------------------------------------
// Function:	ProcessStereoCalcRMS
// Description: SIMD stereo path with RMS detection, calc-only.
// ----------------------------------------------------------------
void FMixerDSP_Compressor::ProcessStereoCalcRMS(const float32* pBuffer, int nSamples)
{
	v128 vMeanSquare = v128::Scalar(m_MeanSquare);
	v128 vEnvelopeState = v128::Scalar(m_EnvelopeState);
	v128 vGainReduction = v128::Zero();
	v128 vRMS = v128::Zero();

	int i = 0;
	for (; i <= nSamples - 8; i += 8)
	{
		const v128 vIn0 = v128::Load(pBuffer + i);
		const v128 vIn1 = v128::Load(pBuffer + i + 4);

		const v128 vSq0 = v128::Mul(vIn0, vIn0);
		const v128 vSq1 = v128::Mul(vIn1, vIn1);
		const v128 vSwap0 = v128::Shuffle1<1, 0, 3, 2>(vSq0);
		const v128 vSwap1 = v128::Shuffle1<1, 0, 3, 2>(vSq1);
		const v128 vSum0 = v128::Add(vSq0, vSwap0);
		const v128 vSum1 = v128::Add(vSq1, vSwap1);

		const v128 vSums02 = v128::Shuffle1<0, 2, 0, 2>(vSum0);
		const v128 vSums23 = v128::Shuffle1<0, 2, 0, 2>(vSum1);
		const v128 vSquareSums = v128::Select<0, 0, 1, 1>(vSums02, vSums23);

		vRMS = v128::Sqrt(m_MeanSquareEnvelope.Run4(vSquareSums, vMeanSquare));
		vGainReduction = RunEnvelopes4(vRMS, vEnvelopeState);
	}

	m_EnvelopeState = v128::Extract<0>(vEnvelopeState);
	m_MeanSquare = v128::Extract<0>(vMeanSquare);

	float32 RMS = 0.0f;
	float32 GainReduction = 0.0f;

	for (; i < nSamples; i += 2)
	{
		const float32 SquareSum = pBuffer[i] * pBuffer[i] + pBuffer[i + 1] * pBuffer[i + 1];
		m_MeanSquareEnvelope.Run(SquareSum + DC_OFFSET, m_MeanSquare);
		RMS = FMath::Sqrt(m_MeanSquare);
		GainReduction = RunEnvelopes(RMS);
	}

	m_LastLevel = RMS;
	m_LastGainReduction = GainReduction;
}

// ================================================================
// 5.1 (6 channel) SIMD specializations
// ================================================================

// ----------------------------------------------------------------
// Function:	Process6Peak
// Description: SIMD 5.1 path with peak detection, apply.
//				Processes 4 frames (24 samples) at a time.
//				6ch interleaved layout straddles frame boundaries.
// ----------------------------------------------------------------
void FMixerDSP_Compressor::Process6Peak(float32* pBuffer, int nSamples)
{
	v128 vEnvelopeState = v128::Scalar(m_EnvelopeState);
	v128 vGainReduction = v128::Zero();
	v128 vLinkedLevel = v128::Zero();

	int i = 0;
	for (; i <= nSamples - 24; i += 24)
	{
		const v128 vIn0 = v128::Load(pBuffer + i);
		const v128 vIn1 = v128::Load(pBuffer + i + 4);
		const v128 vIn2 = v128::Load(pBuffer + i + 8);
		const v128 vIn3 = v128::Load(pBuffer + i + 12);
		const v128 vIn4 = v128::Load(pBuffer + i + 16);
		const v128 vIn5 = v128::Load(pBuffer + i + 20);

		const v128 vFrame0000 = v128::Abs(vIn0);
		const v128 vFrame0011 = v128::Abs(vIn1);
		const v128 vFrame1111 = v128::Abs(vIn2);
		const v128 vFrame2222 = v128::Abs(vIn3);
		const v128 vFrame2233 = v128::Abs(vIn4);
		const v128 vFrame3333 = v128::Abs(vIn5);

		// Reduce pure 4-channel registers: swap halves and max
		v128 vTemp0 = v128::Max(vFrame0000, v128::Shuffle1<2, 3, 0, 1>(vFrame0000));
		v128 vTemp1 = v128::Max(vFrame1111, v128::Shuffle1<2, 3, 0, 1>(vFrame1111));
		v128 vTemp2 = v128::Max(vFrame2222, v128::Shuffle1<2, 3, 0, 1>(vFrame2222));
		v128 vTemp3 = v128::Max(vFrame3333, v128::Shuffle1<2, 3, 0, 1>(vFrame3333));

		// Merge pairs, max with boundary, final reduce
		vTemp0 = v128::Shuffle2<0, 1, 0, 1>(vTemp0, vTemp1);
		vTemp2 = v128::Shuffle2<0, 1, 0, 1>(vTemp2, vTemp3);
		vTemp0 = v128::Max(vTemp0, vFrame0011);
		vTemp2 = v128::Max(vTemp2, vFrame2233);
		vTemp0 = v128::Max(vTemp0, v128::Shuffle1<1, 0, 3, 2>(vTemp0));
		vTemp2 = v128::Max(vTemp2, v128::Shuffle1<1, 0, 3, 2>(vTemp2));

		// Pack: [peak0 peak1 peak2 peak3]
		vLinkedLevel = v128::Shuffle2<0, 1, 0, 1>(
			v128::Shuffle1<0, 2, 0, 2>(vTemp0),
			v128::Shuffle1<0, 2, 0, 2>(vTemp2));

		vGainReduction = RunEnvelopes4(vLinkedLevel, vEnvelopeState);

		// Expand and apply
		const v128 vGR0 = v128::Splat<0>(vGainReduction);
		const v128 vGR1 = v128::Splat<1>(vGainReduction);
		const v128 vGR2 = v128::Splat<2>(vGainReduction);
		const v128 vGR3 = v128::Splat<3>(vGainReduction);
		const v128 vGR01 = v128::Select<0, 0, 1, 1>(vGR0, vGR1);
		const v128 vGR23 = v128::Select<0, 0, 1, 1>(vGR2, vGR3);

		v128::Store(v128::Mul(vIn0, vGR0), pBuffer + i);
		v128::Store(v128::Mul(vIn1, vGR01), pBuffer + i + 4);
		v128::Store(v128::Mul(vIn2, vGR1), pBuffer + i + 8);
		v128::Store(v128::Mul(vIn3, vGR2), pBuffer + i + 12);
		v128::Store(v128::Mul(vIn4, vGR23), pBuffer + i + 16);
		v128::Store(v128::Mul(vIn5, vGR3), pBuffer + i + 20);
	}

	m_EnvelopeState = v128::Extract<0>(vEnvelopeState);

	// Scalar tail
	float32 LinkedLevel = 0.0f;
	float32 GainReduction = 0.0f;

	for (; i < nSamples; i += 6)
	{
		float32 Level0 = FMax(FMath::Abs(pBuffer[i + 0]), FMath::Abs(pBuffer[i + 1]));
		float32 Level1 = FMax(FMath::Abs(pBuffer[i + 2]), FMath::Abs(pBuffer[i + 3]));
		float32 Level2 = FMax(FMath::Abs(pBuffer[i + 4]), FMath::Abs(pBuffer[i + 5]));
		float32 Level3 = FMax(Level0, Level1);
		LinkedLevel = FMax(Level2, Level3);

		GainReduction = RunEnvelopes(LinkedLevel);

		for (int c = 0; c < 6; c++)
			pBuffer[i + c] *= GainReduction;
	}

	m_LastLevel = LinkedLevel;
	m_LastGainReduction = GainReduction;
}

// ----------------------------------------------------------------
// Function:	Process6RMS
// Description: SIMD 5.1 path with RMS detection, apply.
// ----------------------------------------------------------------
void FMixerDSP_Compressor::Process6RMS(float32* pBuffer, int nSamples)
{
	v128 vMeanSquare = v128::Scalar(m_MeanSquare);
	v128 vEnvelopeState = v128::Scalar(m_EnvelopeState);
	v128 vGainReduction = v128::Zero();
	v128 vRMS = v128::Zero();

	int i = 0;
	for (; i <= nSamples - 24; i += 24)
	{
		const v128 vIn0 = v128::Load(pBuffer + i);
		const v128 vIn1 = v128::Load(pBuffer + i + 4);
		const v128 vIn2 = v128::Load(pBuffer + i + 8);
		const v128 vIn3 = v128::Load(pBuffer + i + 12);
		const v128 vIn4 = v128::Load(pBuffer + i + 16);
		const v128 vIn5 = v128::Load(pBuffer + i + 20);

		const v128 vFrame0000 = v128::Mul(vIn0, vIn0);
		const v128 vFrame0011 = v128::Mul(vIn1, vIn1);
		const v128 vFrame1111 = v128::Mul(vIn2, vIn2);
		const v128 vFrame2222 = v128::Mul(vIn3, vIn3);
		const v128 vFrame2233 = v128::Mul(vIn4, vIn4);
		const v128 vFrame3333 = v128::Mul(vIn5, vIn5);

		// Sum reduction: swap halves and add
		v128 vTemp0 = v128::Add(vFrame0000, v128::Shuffle1<2, 3, 0, 1>(vFrame0000));
		v128 vTemp1 = v128::Add(vFrame1111, v128::Shuffle1<2, 3, 0, 1>(vFrame1111));
		v128 vTemp2 = v128::Add(vFrame2222, v128::Shuffle1<2, 3, 0, 1>(vFrame2222));
		v128 vTemp3 = v128::Add(vFrame3333, v128::Shuffle1<2, 3, 0, 1>(vFrame3333));

		// Merge pairs, add boundary, final reduce
		vTemp0 = v128::Shuffle2<0, 1, 0, 1>(vTemp0, vTemp1);
		vTemp2 = v128::Shuffle2<0, 1, 0, 1>(vTemp2, vTemp3);
		vTemp0 = v128::Add(vTemp0, vFrame0011);
		vTemp2 = v128::Add(vTemp2, vFrame2233);
		vTemp0 = v128::Add(vTemp0, v128::Shuffle1<1, 0, 3, 2>(vTemp0));
		vTemp2 = v128::Add(vTemp2, v128::Shuffle1<1, 0, 3, 2>(vTemp2));

		// Pack: [sum0 sum1 sum2 sum3]
		const v128 vSquareSums = v128::Shuffle2<0, 1, 0, 1>(
			v128::Shuffle1<0, 2, 0, 2>(vTemp0),
			v128::Shuffle1<0, 2, 0, 2>(vTemp2));

		vRMS = v128::Sqrt(m_MeanSquareEnvelope.Run4(vSquareSums, vMeanSquare));
		vGainReduction = RunEnvelopes4(vRMS, vEnvelopeState);

		// Expand and apply
		const v128 vGR0 = v128::Splat<0>(vGainReduction);
		const v128 vGR1 = v128::Splat<1>(vGainReduction);
		const v128 vGR2 = v128::Splat<2>(vGainReduction);
		const v128 vGR3 = v128::Splat<3>(vGainReduction);
		const v128 vGR01 = v128::Select<0, 0, 1, 1>(vGR0, vGR1);
		const v128 vGR23 = v128::Select<0, 0, 1, 1>(vGR2, vGR3);

		v128::Store(v128::Mul(vIn0, vGR0), pBuffer + i);
		v128::Store(v128::Mul(vIn1, vGR01), pBuffer + i + 4);
		v128::Store(v128::Mul(vIn2, vGR1), pBuffer + i + 8);
		v128::Store(v128::Mul(vIn3, vGR2), pBuffer + i + 12);
		v128::Store(v128::Mul(vIn4, vGR23), pBuffer + i + 16);
		v128::Store(v128::Mul(vIn5, vGR3), pBuffer + i + 20);
	}

	m_EnvelopeState = v128::Extract<0>(vEnvelopeState);
	m_MeanSquare = v128::Extract<0>(vMeanSquare);

	// Scalar tail
	float32 RMS = 0.0f;
	float32 GainReduction = 0.0f;

	for (; i < nSamples; i += 6)
	{
		float32 SquareSum = pBuffer[i] * pBuffer[i];
		for (int c = 1; c < 6; c++)
			SquareSum += pBuffer[i + c] * pBuffer[i + c];

		m_MeanSquareEnvelope.Run(SquareSum + DC_OFFSET, m_MeanSquare);
		RMS = FMath::Sqrt(m_MeanSquare);
		GainReduction = RunEnvelopes(RMS);

		for (int c = 0; c < 6; c++)
			pBuffer[i + c] *= GainReduction;
	}

	m_LastLevel = RMS;
	m_LastGainReduction = GainReduction;
}

// ----------------------------------------------------------------
// Function:	Process6CalcPeak
// Description: SIMD 5.1 path with peak detection, calc-only.
// ----------------------------------------------------------------
void FMixerDSP_Compressor::Process6CalcPeak(const float32* pBuffer, int nSamples)
{
	v128 vEnvelopeState = v128::Scalar(m_EnvelopeState);
	v128 vGainReduction = v128::Zero();
	v128 vLinkedLevel = v128::Zero();

	int i = 0;
	for (; i <= nSamples - 24; i += 24)
	{
		const v128 vIn0 = v128::Load(pBuffer + i);
		const v128 vIn1 = v128::Load(pBuffer + i + 4);
		const v128 vIn2 = v128::Load(pBuffer + i + 8);
		const v128 vIn3 = v128::Load(pBuffer + i + 12);
		const v128 vIn4 = v128::Load(pBuffer + i + 16);
		const v128 vIn5 = v128::Load(pBuffer + i + 20);

		const v128 vFrame0000 = v128::Abs(vIn0);
		const v128 vFrame0011 = v128::Abs(vIn1);
		const v128 vFrame1111 = v128::Abs(vIn2);
		const v128 vFrame2222 = v128::Abs(vIn3);
		const v128 vFrame2233 = v128::Abs(vIn4);
		const v128 vFrame3333 = v128::Abs(vIn5);

		v128 vTemp0 = v128::Max(vFrame0000, v128::Shuffle1<2, 3, 0, 1>(vFrame0000));
		v128 vTemp1 = v128::Max(vFrame1111, v128::Shuffle1<2, 3, 0, 1>(vFrame1111));
		v128 vTemp2 = v128::Max(vFrame2222, v128::Shuffle1<2, 3, 0, 1>(vFrame2222));
		v128 vTemp3 = v128::Max(vFrame3333, v128::Shuffle1<2, 3, 0, 1>(vFrame3333));

		vTemp0 = v128::Shuffle2<0, 1, 0, 1>(vTemp0, vTemp1);
		vTemp2 = v128::Shuffle2<0, 1, 0, 1>(vTemp2, vTemp3);
		vTemp0 = v128::Max(vTemp0, vFrame0011);
		vTemp2 = v128::Max(vTemp2, vFrame2233);
		vTemp0 = v128::Max(vTemp0, v128::Shuffle1<1, 0, 3, 2>(vTemp0));
		vTemp2 = v128::Max(vTemp2, v128::Shuffle1<1, 0, 3, 2>(vTemp2));

		vLinkedLevel = v128::Shuffle2<0, 1, 0, 1>(
			v128::Shuffle1<0, 2, 0, 2>(vTemp0),
			v128::Shuffle1<0, 2, 0, 2>(vTemp2));

		vGainReduction = RunEnvelopes4(vLinkedLevel, vEnvelopeState);
	}

	m_EnvelopeState = v128::Extract<0>(vEnvelopeState);

	float32 LinkedLevel = 0.0f;
	float32 GainReduction = 0.0f;

	for (; i < nSamples; i += 6)
	{
		float32 Level0 = FMax(FMath::Abs(pBuffer[i + 0]), FMath::Abs(pBuffer[i + 1]));
		float32 Level1 = FMax(FMath::Abs(pBuffer[i + 2]), FMath::Abs(pBuffer[i + 3]));
		float32 Level2 = FMax(FMath::Abs(pBuffer[i + 4]), FMath::Abs(pBuffer[i + 5]));
		float32 Level3 = FMax(Level0, Level1);
		LinkedLevel = FMax(Level2, Level3);
		GainReduction = RunEnvelopes(LinkedLevel);
	}

	m_LastLevel = LinkedLevel;
	m_LastGainReduction = GainReduction;
}

// ----------------------------------------------------------------
// Function:	Process6CalcRMS
// Description: SIMD 5.1 path with RMS detection, calc-only.
// ----------------------------------------------------------------
void FMixerDSP_Compressor::Process6CalcRMS(const float32* pBuffer, int nSamples)
{
	v128 vMeanSquare = v128::Scalar(m_MeanSquare);
	v128 vEnvelopeState = v128::Scalar(m_EnvelopeState);
	v128 vGainReduction = v128::Zero();
	v128 vRMS = v128::Zero();

	int i = 0;
	for (; i <= nSamples - 24; i += 24)
	{
		const v128 vIn0 = v128::Load(pBuffer + i);
		const v128 vIn1 = v128::Load(pBuffer + i + 4);
		const v128 vIn2 = v128::Load(pBuffer + i + 8);
		const v128 vIn3 = v128::Load(pBuffer + i + 12);
		const v128 vIn4 = v128::Load(pBuffer + i + 16);
		const v128 vIn5 = v128::Load(pBuffer + i + 20);

		const v128 vFrame0000 = v128::Mul(vIn0, vIn0);
		const v128 vFrame0011 = v128::Mul(vIn1, vIn1);
		const v128 vFrame1111 = v128::Mul(vIn2, vIn2);
		const v128 vFrame2222 = v128::Mul(vIn3, vIn3);
		const v128 vFrame2233 = v128::Mul(vIn4, vIn4);
		const v128 vFrame3333 = v128::Mul(vIn5, vIn5);

		v128 vTemp0 = v128::Add(vFrame0000, v128::Shuffle1<2, 3, 0, 1>(vFrame0000));
		v128 vTemp1 = v128::Add(vFrame1111, v128::Shuffle1<2, 3, 0, 1>(vFrame1111));
		v128 vTemp2 = v128::Add(vFrame2222, v128::Shuffle1<2, 3, 0, 1>(vFrame2222));
		v128 vTemp3 = v128::Add(vFrame3333, v128::Shuffle1<2, 3, 0, 1>(vFrame3333));

		vTemp0 = v128::Shuffle2<0, 1, 0, 1>(vTemp0, vTemp1);
		vTemp2 = v128::Shuffle2<0, 1, 0, 1>(vTemp2, vTemp3);
		vTemp0 = v128::Add(vTemp0, vFrame0011);
		vTemp2 = v128::Add(vTemp2, vFrame2233);
		vTemp0 = v128::Add(vTemp0, v128::Shuffle1<1, 0, 3, 2>(vTemp0));
		vTemp2 = v128::Add(vTemp2, v128::Shuffle1<1, 0, 3, 2>(vTemp2));

		const v128 vSquareSums = v128::Shuffle2<0, 1, 0, 1>(
			v128::Shuffle1<0, 2, 0, 2>(vTemp0),
			v128::Shuffle1<0, 2, 0, 2>(vTemp2));

		vRMS = v128::Sqrt(m_MeanSquareEnvelope.Run4(vSquareSums, vMeanSquare));
		vGainReduction = RunEnvelopes4(vRMS, vEnvelopeState);
	}

	m_EnvelopeState = v128::Extract<0>(vEnvelopeState);
	m_MeanSquare = v128::Extract<0>(vMeanSquare);

	float32 RMS = 0.0f;
	float32 GainReduction = 0.0f;

	for (; i < nSamples; i += 6)
	{
		float32 SquareSum = pBuffer[i] * pBuffer[i];
		for (int c = 1; c < 6; c++)
			SquareSum += pBuffer[i + c] * pBuffer[i + c];

		m_MeanSquareEnvelope.Run(SquareSum + DC_OFFSET, m_MeanSquare);
		RMS = FMath::Sqrt(m_MeanSquare);
		GainReduction = RunEnvelopes(RMS);
	}

	m_LastLevel = RMS;
	m_LastGainReduction = GainReduction;
}

// ================================================================
// 7.1 (8 channel) SIMD specializations
// ================================================================

// ----------------------------------------------------------------
// Function:	Process8Peak
// Description: SIMD 7.1 path with peak detection, apply.
//				Processes 4 frames (32 samples) at a time.
//				8ch interleaved: each frame = exactly 2 v128.
// ----------------------------------------------------------------
void FMixerDSP_Compressor::Process8Peak(float32* pBuffer, int nSamples)
{
	v128 vEnvelopeState = v128::Scalar(m_EnvelopeState);
	v128 vGainReduction = v128::Zero();
	v128 vLinkedLevel = v128::Zero();

	int i = 0;
	for (; i <= nSamples - 32; i += 32)
	{
		const v128 vIn0 = v128::Load(pBuffer + i);
		const v128 vIn1 = v128::Load(pBuffer + i + 4);
		const v128 vIn2 = v128::Load(pBuffer + i + 8);
		const v128 vIn3 = v128::Load(pBuffer + i + 12);
		const v128 vIn4 = v128::Load(pBuffer + i + 16);
		const v128 vIn5 = v128::Load(pBuffer + i + 20);
		const v128 vIn6 = v128::Load(pBuffer + i + 24);
		const v128 vIn7 = v128::Load(pBuffer + i + 28);

		// Max the two halves of each frame
		v128 vPeak0 = v128::Max(v128::Abs(vIn0), v128::Abs(vIn1));
		v128 vPeak1 = v128::Max(v128::Abs(vIn2), v128::Abs(vIn3));
		v128 vPeak2 = v128::Max(v128::Abs(vIn4), v128::Abs(vIn5));
		v128 vPeak3 = v128::Max(v128::Abs(vIn6), v128::Abs(vIn7));

		// Horizontal reduce: swap halves and max
		vPeak0 = v128::Max(vPeak0, v128::Shuffle1<2, 3, 0, 1>(vPeak0));
		vPeak1 = v128::Max(vPeak1, v128::Shuffle1<2, 3, 0, 1>(vPeak1));
		vPeak2 = v128::Max(vPeak2, v128::Shuffle1<2, 3, 0, 1>(vPeak2));
		vPeak3 = v128::Max(vPeak3, v128::Shuffle1<2, 3, 0, 1>(vPeak3));

		vPeak0 = v128::Max(vPeak0, v128::Shuffle1<1, 0, 3, 2>(vPeak0));
		vPeak1 = v128::Max(vPeak1, v128::Shuffle1<1, 0, 3, 2>(vPeak1));
		vPeak2 = v128::Max(vPeak2, v128::Shuffle1<1, 0, 3, 2>(vPeak2));
		vPeak3 = v128::Max(vPeak3, v128::Shuffle1<1, 0, 3, 2>(vPeak3));

		// Pack: [peak0 peak1 peak2 peak3]
		const v128 v01 = v128::Shuffle2<0, 1, 0, 1>(vPeak0, vPeak1);
		const v128 v23 = v128::Shuffle2<0, 1, 0, 1>(vPeak2, vPeak3);
		vLinkedLevel = v128::Shuffle2<0, 1, 0, 1>(v01, v23);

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

	m_EnvelopeState = v128::Extract<0>(vEnvelopeState);

	// Scalar tail
	float32 LinkedLevel = 0.0f;
	float32 GainReduction = 0.0f;

	for (; i < nSamples; i += 8)
	{
		float32 Level0 = FMax(FMath::Abs(pBuffer[i + 0]), FMath::Abs(pBuffer[i + 1]));
		float32 Level1 = FMax(FMath::Abs(pBuffer[i + 2]), FMath::Abs(pBuffer[i + 3]));
		float32 Level2 = FMax(FMath::Abs(pBuffer[i + 4]), FMath::Abs(pBuffer[i + 5]));
		float32 Level3 = FMax(FMath::Abs(pBuffer[i + 6]), FMath::Abs(pBuffer[i + 7]));
		float32 Level4 = FMax(Level0, Level1);
		float32 Level5 = FMax(Level2, Level3);
		LinkedLevel = FMax(Level4, Level5);

		GainReduction = RunEnvelopes(LinkedLevel);

		for (int c = 0; c < 8; c++)
			pBuffer[i + c] *= GainReduction;
	}

	m_LastLevel = LinkedLevel;
	m_LastGainReduction = GainReduction;
}

// ----------------------------------------------------------------
// Function:	Process8RMS
// Description: SIMD 7.1 path with RMS detection, apply.
// ----------------------------------------------------------------
void FMixerDSP_Compressor::Process8RMS(float32* pBuffer, int nSamples)
{
	v128 vMeanSquare = v128::Scalar(m_MeanSquare);
	v128 vEnvelopeState = v128::Scalar(m_EnvelopeState);
	v128 vGainReduction = v128::Zero();
	v128 vRMS = v128::Zero();

	int i = 0;
	for (; i <= nSamples - 32; i += 32)
	{
		const v128 vIn0 = v128::Load(pBuffer + i);
		const v128 vIn1 = v128::Load(pBuffer + i + 4);
		const v128 vIn2 = v128::Load(pBuffer + i + 8);
		const v128 vIn3 = v128::Load(pBuffer + i + 12);
		const v128 vIn4 = v128::Load(pBuffer + i + 16);
		const v128 vIn5 = v128::Load(pBuffer + i + 20);
		const v128 vIn6 = v128::Load(pBuffer + i + 24);
		const v128 vIn7 = v128::Load(pBuffer + i + 28);

		// Sum of squares for each frame pair
		v128 vTemp0 = v128::Add(v128::Mul(vIn0, vIn0), v128::Mul(vIn1, vIn1));
		v128 vTemp1 = v128::Add(v128::Mul(vIn2, vIn2), v128::Mul(vIn3, vIn3));
		v128 vTemp2 = v128::Add(v128::Mul(vIn4, vIn4), v128::Mul(vIn5, vIn5));
		v128 vTemp3 = v128::Add(v128::Mul(vIn6, vIn6), v128::Mul(vIn7, vIn7));

		// Horizontal reduce
		vTemp0 = v128::Add(vTemp0, v128::Shuffle1<2, 3, 0, 1>(vTemp0));
		vTemp1 = v128::Add(vTemp1, v128::Shuffle1<2, 3, 0, 1>(vTemp1));
		vTemp2 = v128::Add(vTemp2, v128::Shuffle1<2, 3, 0, 1>(vTemp2));
		vTemp3 = v128::Add(vTemp3, v128::Shuffle1<2, 3, 0, 1>(vTemp3));

		vTemp0 = v128::Shuffle2<0, 1, 0, 1>(vTemp0, vTemp1);
		vTemp2 = v128::Shuffle2<0, 1, 0, 1>(vTemp2, vTemp3);
		vTemp0 = v128::Add(vTemp0, v128::Shuffle1<1, 0, 3, 2>(vTemp0));
		vTemp2 = v128::Add(vTemp2, v128::Shuffle1<1, 0, 3, 2>(vTemp2));

		const v128 vSquareSums = v128::Shuffle2<0, 1, 0, 1>(
			v128::Shuffle1<0, 2, 0, 2>(vTemp0),
			v128::Shuffle1<0, 2, 0, 2>(vTemp2));

		vRMS = v128::Sqrt(m_MeanSquareEnvelope.Run4(vSquareSums, vMeanSquare));
		vGainReduction = RunEnvelopes4(vRMS, vEnvelopeState);

		// Apply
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

	m_EnvelopeState = v128::Extract<0>(vEnvelopeState);
	m_MeanSquare = v128::Extract<0>(vMeanSquare);

	// Scalar tail
	float32 RMS = 0.0f;
	float32 GainReduction = 0.0f;

	for (; i < nSamples; i += 8)
	{
		float32 SquareSum = pBuffer[i] * pBuffer[i];
		for (int c = 1; c < 8; c++)
			SquareSum += pBuffer[i + c] * pBuffer[i + c];

		m_MeanSquareEnvelope.Run(SquareSum + DC_OFFSET, m_MeanSquare);
		RMS = FMath::Sqrt(m_MeanSquare);
		GainReduction = RunEnvelopes(RMS);

		for (int c = 0; c < 8; c++)
			pBuffer[i + c] *= GainReduction;
	}

	m_LastLevel = RMS;
	m_LastGainReduction = GainReduction;
}

// ----------------------------------------------------------------
// Function:	Process8CalcPeak
// Description: SIMD 7.1 path with peak detection, calc-only.
// ----------------------------------------------------------------
void FMixerDSP_Compressor::Process8CalcPeak(const float32* pBuffer, int nSamples)
{
	v128 vEnvelopeState = v128::Scalar(m_EnvelopeState);
	v128 vGainReduction = v128::Zero();
	v128 vLinkedLevel = v128::Zero();

	int i = 0;
	for (; i <= nSamples - 32; i += 32)
	{
		const v128 vIn0 = v128::Load(pBuffer + i);
		const v128 vIn1 = v128::Load(pBuffer + i + 4);
		const v128 vIn2 = v128::Load(pBuffer + i + 8);
		const v128 vIn3 = v128::Load(pBuffer + i + 12);
		const v128 vIn4 = v128::Load(pBuffer + i + 16);
		const v128 vIn5 = v128::Load(pBuffer + i + 20);
		const v128 vIn6 = v128::Load(pBuffer + i + 24);
		const v128 vIn7 = v128::Load(pBuffer + i + 28);

		v128 vPeak0 = v128::Max(v128::Abs(vIn0), v128::Abs(vIn1));
		v128 vPeak1 = v128::Max(v128::Abs(vIn2), v128::Abs(vIn3));
		v128 vPeak2 = v128::Max(v128::Abs(vIn4), v128::Abs(vIn5));
		v128 vPeak3 = v128::Max(v128::Abs(vIn6), v128::Abs(vIn7));

		vPeak0 = v128::Max(vPeak0, v128::Shuffle1<2, 3, 0, 1>(vPeak0));
		vPeak1 = v128::Max(vPeak1, v128::Shuffle1<2, 3, 0, 1>(vPeak1));
		vPeak2 = v128::Max(vPeak2, v128::Shuffle1<2, 3, 0, 1>(vPeak2));
		vPeak3 = v128::Max(vPeak3, v128::Shuffle1<2, 3, 0, 1>(vPeak3));

		vPeak0 = v128::Max(vPeak0, v128::Shuffle1<1, 0, 3, 2>(vPeak0));
		vPeak1 = v128::Max(vPeak1, v128::Shuffle1<1, 0, 3, 2>(vPeak1));
		vPeak2 = v128::Max(vPeak2, v128::Shuffle1<1, 0, 3, 2>(vPeak2));
		vPeak3 = v128::Max(vPeak3, v128::Shuffle1<1, 0, 3, 2>(vPeak3));

		const v128 v01 = v128::Shuffle2<0, 1, 0, 1>(vPeak0, vPeak1);
		const v128 v23 = v128::Shuffle2<0, 1, 0, 1>(vPeak2, vPeak3);
		vLinkedLevel = v128::Shuffle2<0, 1, 0, 1>(v01, v23);

		vGainReduction = RunEnvelopes4(vLinkedLevel, vEnvelopeState);
	}

	m_EnvelopeState = v128::Extract<0>(vEnvelopeState);

	float32 LinkedLevel = 0.0f;
	float32 GainReduction = 0.0f;

	for (; i < nSamples; i += 8)
	{
		float32 Level0 = FMax(FMath::Abs(pBuffer[i + 0]), FMath::Abs(pBuffer[i + 1]));
		float32 Level1 = FMax(FMath::Abs(pBuffer[i + 2]), FMath::Abs(pBuffer[i + 3]));
		float32 Level2 = FMax(FMath::Abs(pBuffer[i + 4]), FMath::Abs(pBuffer[i + 5]));
		float32 Level3 = FMax(FMath::Abs(pBuffer[i + 6]), FMath::Abs(pBuffer[i + 7]));
		float32 Level4 = FMax(Level0, Level1);
		float32 Level5 = FMax(Level2, Level3);
		LinkedLevel = FMax(Level4, Level5);
		GainReduction = RunEnvelopes(LinkedLevel);
	}

	m_LastLevel = LinkedLevel;
	m_LastGainReduction = GainReduction;
}

// ----------------------------------------------------------------
// Function:	Process8CalcRMS
// Description: SIMD 7.1 path with RMS detection, calc-only.
// ----------------------------------------------------------------
void FMixerDSP_Compressor::Process8CalcRMS(const float32* pBuffer, int nSamples)
{
	v128 vMeanSquare = v128::Scalar(m_MeanSquare);
	v128 vEnvelopeState = v128::Scalar(m_EnvelopeState);
	v128 vGainReduction = v128::Zero();
	v128 vRMS = v128::Zero();

	int i = 0;
	for (; i <= nSamples - 32; i += 32)
	{
		const v128 vIn0 = v128::Load(pBuffer + i);
		const v128 vIn1 = v128::Load(pBuffer + i + 4);
		const v128 vIn2 = v128::Load(pBuffer + i + 8);
		const v128 vIn3 = v128::Load(pBuffer + i + 12);
		const v128 vIn4 = v128::Load(pBuffer + i + 16);
		const v128 vIn5 = v128::Load(pBuffer + i + 20);
		const v128 vIn6 = v128::Load(pBuffer + i + 24);
		const v128 vIn7 = v128::Load(pBuffer + i + 28);

		v128 vTemp0 = v128::Add(v128::Mul(vIn0, vIn0), v128::Mul(vIn1, vIn1));
		v128 vTemp1 = v128::Add(v128::Mul(vIn2, vIn2), v128::Mul(vIn3, vIn3));
		v128 vTemp2 = v128::Add(v128::Mul(vIn4, vIn4), v128::Mul(vIn5, vIn5));
		v128 vTemp3 = v128::Add(v128::Mul(vIn6, vIn6), v128::Mul(vIn7, vIn7));

		vTemp0 = v128::Add(vTemp0, v128::Shuffle1<2, 3, 0, 1>(vTemp0));
		vTemp1 = v128::Add(vTemp1, v128::Shuffle1<2, 3, 0, 1>(vTemp1));
		vTemp2 = v128::Add(vTemp2, v128::Shuffle1<2, 3, 0, 1>(vTemp2));
		vTemp3 = v128::Add(vTemp3, v128::Shuffle1<2, 3, 0, 1>(vTemp3));

		vTemp0 = v128::Shuffle2<0, 1, 0, 1>(vTemp0, vTemp1);
		vTemp2 = v128::Shuffle2<0, 1, 0, 1>(vTemp2, vTemp3);
		vTemp0 = v128::Add(vTemp0, v128::Shuffle1<1, 0, 3, 2>(vTemp0));
		vTemp2 = v128::Add(vTemp2, v128::Shuffle1<1, 0, 3, 2>(vTemp2));

		const v128 vSquareSums = v128::Shuffle2<0, 1, 0, 1>(
			v128::Shuffle1<0, 2, 0, 2>(vTemp0),
			v128::Shuffle1<0, 2, 0, 2>(vTemp2));

		vRMS = v128::Sqrt(m_MeanSquareEnvelope.Run4(vSquareSums, vMeanSquare));
		vGainReduction = RunEnvelopes4(vRMS, vEnvelopeState);
	}

	m_EnvelopeState = v128::Extract<0>(vEnvelopeState);
	m_MeanSquare = v128::Extract<0>(vMeanSquare);

	float32 RMS = 0.0f;
	float32 GainReduction = 0.0f;

	for (; i < nSamples; i += 8)
	{
		float32 SquareSum = pBuffer[i] * pBuffer[i];
		for (int c = 1; c < 8; c++)
			SquareSum += pBuffer[i + c] * pBuffer[i + c];

		m_MeanSquareEnvelope.Run(SquareSum + DC_OFFSET, m_MeanSquare);
		RMS = FMath::Sqrt(m_MeanSquare);
		GainReduction = RunEnvelopes(RMS);
	}

	m_LastLevel = RMS;
	m_LastGainReduction = GainReduction;
}

//////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	FMixerDSP_CompressorApply::Reset
// Description: N/A
// ----------------------------------------------------------------
void FMixerDSP_CompressorApply::Reset(const FAudioMixInfo&)
{
}

// ----------------------------------------------------------------
// Function:	FMixerDSP_CompressorApply::Process
// Description: Applies the gain reduction from the associated
//				compressor uniformly to the entire buffer. Uses SIMD
//				to process 16 samples at a time.
// ----------------------------------------------------------------
void FMixerDSP_CompressorApply::Process(const FAudioMixInfo& Context)
{
	float32* pBuffer = Context.m_pBuffer;
	const int nSamples = Context.m_nSamples;
	const float32 GainReduction = m_pCompressor->GetGainReduction();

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
