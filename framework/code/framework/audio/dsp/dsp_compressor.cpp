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
// Description:	N/A
// ----------------------------------------------------------------
FMixerDSP_Compressor::FMixerDSP_Compressor(const LParameters& Parameters, bool bApply)
{
	F_ASSERT(Parameters.m_AttackTime > 0.0f);
	F_ASSERT(Parameters.m_ReleaseTime > 0.0f);
	F_ASSERT(Parameters.m_RMSWindow > 0.0f);

	m_Parameters = Parameters;
	m_EnvelopeState = DC_OFFSET;
	m_MeanSquare = DC_OFFSET;
	m_RatioMinusOne = Parameters.m_Ratio - 1.0f;
	m_LastLevel.store(0.0f, std::memory_order_relaxed);
	m_LastGainReduction.store(1.0f, std::memory_order_relaxed);
	m_bApply = bApply;
}

// ----------------------------------------------------------------
// Function:	Reset
// Description:	N/A
// ----------------------------------------------------------------
void FMixerDSP_Compressor::Reset(const FAudioMixInfo& Context)
{
	m_AttackEnvelope.Initialize(Context.m_SampleRate, m_Parameters.m_AttackTime);
	m_ReleaseEnvelope.Initialize(Context.m_SampleRate, m_Parameters.m_ReleaseTime);
	m_MeanSquareEnvelope.Initialize(Context.m_SampleRate, m_Parameters.m_RMSWindow);
}

// ----------------------------------------------------------------
// Function:	Process
// Description:	N/A
// ----------------------------------------------------------------
void FMixerDSP_Compressor::Process(const FAudioMixInfo& Context)
{
	if (m_bApply)
	{
		if (m_Parameters.m_bUseRMS)
		{
			if (Context.m_nChannels == 2)
				ProcessRMS2(Context.m_pBuffer, Context.m_nSamples);
			else if (Context.m_nChannels == 6)
				ProcessRMS6(Context.m_pBuffer, Context.m_nSamples);
			else if (Context.m_nChannels == 8)
				ProcessRMS8(Context.m_pBuffer, Context.m_nSamples);
			else
				ProcessRMSAny(Context.m_pBuffer, Context.m_nSamples, Context.m_nChannels);
		}
		else
		{
			if (Context.m_nChannels == 2)
				ProcessPeak2(Context.m_pBuffer, Context.m_nSamples);
			else if (Context.m_nChannels == 6)
				ProcessPeak6(Context.m_pBuffer, Context.m_nSamples);
			else if (Context.m_nChannels == 8)
				ProcessPeak8(Context.m_pBuffer, Context.m_nSamples);
			else
				ProcessPeakAny(Context.m_pBuffer, Context.m_nSamples, Context.m_nChannels);
		}
	}
	else
	{
		if (m_Parameters.m_bUseRMS)
		{
			if (Context.m_nChannels == 2)
				ProcessCalcRMS2(Context.m_pBuffer, Context.m_nSamples);
			else if (Context.m_nChannels == 6)
				ProcessCalcRMS6(Context.m_pBuffer, Context.m_nSamples);
			else if (Context.m_nChannels == 8)
				ProcessCalcRMS8(Context.m_pBuffer, Context.m_nSamples);
			else
				ProcessCalcRMSAny(Context.m_pBuffer, Context.m_nSamples, Context.m_nChannels);
		}
		else
		{
			if (Context.m_nChannels == 2)
				ProcessCalcPeak2(Context.m_pBuffer, Context.m_nSamples);
			else if (Context.m_nChannels == 6)
				ProcessCalcPeak6(Context.m_pBuffer, Context.m_nSamples);
			else if (Context.m_nChannels == 8)
				ProcessCalcPeak8(Context.m_pBuffer, Context.m_nSamples);
			else
				ProcessCalcPeakAny(Context.m_pBuffer, Context.m_nSamples, Context.m_nChannels);
		}
	}
}

// ----------------------------------------------------------------
// Function:	ProcessRMSAny
// Description:	N/A
// ----------------------------------------------------------------
void FMixerDSP_Compressor::ProcessRMSAny(float32* F_RESTRICT pBuffer, int nSamples, int nChannels)
{
	float32 RMS = 0.0f;
	float32 GainReduction = 0.0f;
	float32 MeanSquare = m_MeanSquare;

	for (int i = 0; i < nSamples; i += nChannels)
	{
		float32 SquareSum = FMath::Square(pBuffer[i]);
		for (int c = 1; c < nChannels; c++)
			SquareSum += FMath::Square(pBuffer[i + c]);

		m_MeanSquareEnvelope.Run(SquareSum + DC_OFFSET, MeanSquare);
		RMS = FMath::Sqrt(MeanSquare);
		GainReduction = RunEnvelopes(RMS);

		if (GainReduction < 1.0f)
		{
			for (int c = 0; c < nChannels; c++)
				pBuffer[i + c] *= GainReduction;
		}
	}

	m_MeanSquare = MeanSquare;
	m_LastLevel.store(RMS, std::memory_order_relaxed);
	m_LastGainReduction.store(GainReduction, std::memory_order_relaxed);
}

// ----------------------------------------------------------------
// Function:	ProcessPeakAny
// Description:	N/A
// ----------------------------------------------------------------
void FMixerDSP_Compressor::ProcessPeakAny(float32* F_RESTRICT pBuffer, int nSamples, int nChannels)
{
	float32 LinkedLevel = 0.0f;
	float32 GainReduction = 0.0f;

	for (int i = 0; i < nSamples; i += nChannels)
	{
		LinkedLevel = FMath::Abs(pBuffer[i]);
		for (int c = 1; c < nChannels; c++)
			LinkedLevel = FMax(LinkedLevel, FMath::Abs(pBuffer[i + c]));

		GainReduction = RunEnvelopes(LinkedLevel);

		if (GainReduction < 1.0f)
		{
			for (int c = 0; c < nChannels; c++)
				pBuffer[i + c] *= GainReduction;
		}
	}

	m_LastLevel.store(LinkedLevel, std::memory_order_relaxed);
	m_LastGainReduction.store(GainReduction, std::memory_order_relaxed);
}

// ----------------------------------------------------------------
// Function:	ProcessCalcRMSAny
// Description:	N/A
// ----------------------------------------------------------------
void FMixerDSP_Compressor::ProcessCalcRMSAny(const float32* F_RESTRICT pBuffer, int nSamples, int nChannels)
{
	float32 RMS = 0.0f;
	float32 GainReduction = 0.0f;
	float32 MeanSquare = m_MeanSquare;

	for (int i = 0; i < nSamples; i += nChannels)
	{
		float32 SquareSum = FMath::Square(pBuffer[i]);
		for (int c = 1; c < nChannels; c++)
			SquareSum += FMath::Square(pBuffer[i + c]);

		m_MeanSquareEnvelope.Run(SquareSum + DC_OFFSET, MeanSquare);
		RMS = FMath::Sqrt(MeanSquare);
		GainReduction = RunEnvelopes(RMS);
	}

	m_MeanSquare = MeanSquare;
	m_LastLevel.store(RMS, std::memory_order_relaxed);
	m_LastGainReduction.store(GainReduction, std::memory_order_relaxed);
}

// ----------------------------------------------------------------
// Function:	ProcessCalcPeakAny
// Description:	N/A
// ----------------------------------------------------------------
void FMixerDSP_Compressor::ProcessCalcPeakAny(const float32* F_RESTRICT pBuffer, int nSamples, int nChannels)
{
	float32 LinkedLevel = 0.0f;
	float32 GainReduction = 0.0f;

	for (int i = 0; i < nSamples; i += nChannels)
	{
		LinkedLevel = FMath::Abs(pBuffer[i]);
		for (int c = 1; c < nChannels; c++)
			LinkedLevel = FMax(LinkedLevel, FMath::Abs(pBuffer[i + c]));

		GainReduction = RunEnvelopes(LinkedLevel);
	}

	m_LastLevel.store(LinkedLevel, std::memory_order_relaxed);
	m_LastGainReduction.store(GainReduction, std::memory_order_relaxed);
}

// ----------------------------------------------------------------
// Function:	ProcessRMS2
// Description:	N/A
// ----------------------------------------------------------------
void FMixerDSP_Compressor::ProcessRMS2(float32* F_RESTRICT pBuffer, int nSamples)
{
	v128 vMeanSquare = v128::Scalar(m_MeanSquare);
	v128 vEnvelopeState = v128::Scalar(m_EnvelopeState);
	v128 vGainReduction = v128::Zero();
	v128 vRMS = v128::Zero();

	// Process 8 samples per iteration
	int i = 0;
	for (; i <= nSamples - 8; i += 8)
	{
		const v128 Frame0011 = v128::Load(pBuffer + i);
		const v128 Frame2233 = v128::Load(pBuffer + i + 4);
		const v128 Sqr0011 = v128::Square(Frame0011);
		const v128 Sqr2233 = v128::Square(Frame2233);
		const v128 SquareSums = v128::HAdd(Sqr0011, Sqr2233);

		vRMS = v128::Sqrt(m_MeanSquareEnvelope.Run4(SquareSums, vMeanSquare));
		vGainReduction = RunEnvelopes4(vRMS, vEnvelopeState);

		const v128 GainReduction0011 = v128::InterleaveLow(vGainReduction, vGainReduction);
		const v128 GainReduction2233 = v128::InterleaveHigh(vGainReduction, vGainReduction);

		v128::Store(v128::Mul(Frame0011, GainReduction0011), pBuffer + i);
		v128::Store(v128::Mul(Frame2233, GainReduction2233), pBuffer + i + 4);
	}

	m_EnvelopeState = v128::Extract<0>(vEnvelopeState);
	m_MeanSquare = v128::Extract<0>(vMeanSquare);

	// Process remaining samples as scalars
	if (i < nSamples)
	{
		float32 RMS = 0.0f;
		float32 GainReduction = 0.0f;
		float32 MeanSquare = m_MeanSquare;

		F_PRAGMA_LOOP_NOVECTOR
		for (; i < nSamples; i += 2)
		{
			const float32 SquareSum = FMath::Square(pBuffer[i]) + FMath::Square(pBuffer[i + 1]);

			m_MeanSquareEnvelope.Run(SquareSum + DC_OFFSET, MeanSquare);
			RMS = FMath::Sqrt(MeanSquare);
			GainReduction = RunEnvelopes(RMS);

			if (GainReduction < 1.0f)
			{
				pBuffer[i] *= GainReduction;
				pBuffer[i + 1] *= GainReduction;
			}
		}

		m_MeanSquare = MeanSquare;
		m_LastLevel.store(RMS, std::memory_order_relaxed);
		m_LastGainReduction.store(GainReduction, std::memory_order_relaxed);
	}
	else
	{
		m_LastLevel.store(v128::Extract<3>(vRMS), std::memory_order_relaxed);
		m_LastGainReduction.store(v128::Extract<3>(vGainReduction), std::memory_order_relaxed);
	}
}

// ----------------------------------------------------------------
// Function:	ProcessPeak2
// Description:	N/A
// ----------------------------------------------------------------
void FMixerDSP_Compressor::ProcessPeak2(float32* F_RESTRICT pBuffer, int nSamples)
{
	v128 vEnvelopeState = v128::Scalar(m_EnvelopeState);
	v128 vGainReduction = v128::Zero();
	v128 vLinkedLevel = v128::Zero();

	// Process 8 samples per iteration
	int i = 0;
	for (; i <= nSamples - 8; i += 8)
	{
		const v128 Frame0011 = v128::Load(pBuffer + i);
		const v128 Frame2233 = v128::Load(pBuffer + i + 4);
		const v128 Abs0011 = v128::Abs(Frame0011);
		const v128 Abs2233 = v128::Abs(Frame2233);
		const v128 PeaksL = v128::Shuffle2<0, 2, 0, 2>(Abs0011, Abs2233);
		const v128 PeaksR = v128::Shuffle2<1, 3, 1, 3>(Abs0011, Abs2233);

		vLinkedLevel = v128::Max(PeaksL, PeaksR);
		vGainReduction = RunEnvelopes4(vLinkedLevel, vEnvelopeState);

		const v128 GainReduction0011 = v128::InterleaveLow(vGainReduction, vGainReduction);
		const v128 GainReduction2233 = v128::InterleaveHigh(vGainReduction, vGainReduction);

		v128::Store(v128::Mul(Frame0011, GainReduction0011), pBuffer + i);
		v128::Store(v128::Mul(Frame2233, GainReduction2233), pBuffer + i + 4);
	}

	m_EnvelopeState = v128::Extract<0>(vEnvelopeState);

	// Process remaining samples as scalars
	if (i < nSamples)
	{
		float32 LinkedLevel = 0.0f;
		float32 GainReduction = 0.0f;

		F_PRAGMA_LOOP_NOVECTOR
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

		m_LastLevel.store(LinkedLevel, std::memory_order_relaxed);
		m_LastGainReduction.store(GainReduction, std::memory_order_relaxed);
	}
	else
	{
		m_LastLevel.store(v128::Extract<3>(vLinkedLevel), std::memory_order_relaxed);
		m_LastGainReduction.store(v128::Extract<3>(vGainReduction), std::memory_order_relaxed);
	}
}

// ----------------------------------------------------------------
// Function:	ProcessCalcRMS2
// Description:	N/A
// ----------------------------------------------------------------
void FMixerDSP_Compressor::ProcessCalcRMS2(const float32* F_RESTRICT pBuffer, int nSamples)
{
	v128 vMeanSquare = v128::Scalar(m_MeanSquare);
	v128 vEnvelopeState = v128::Scalar(m_EnvelopeState);
	v128 vGainReduction = v128::Zero();
	v128 vRMS = v128::Zero();

	// Process 8 samples per iteration
	int i = 0;
	for (; i <= nSamples - 8; i += 8)
	{
		const v128 Frame0011 = v128::Load(pBuffer + i);
		const v128 Frame2233 = v128::Load(pBuffer + i + 4);
		const v128 Sqr0011 = v128::Square(Frame0011);
		const v128 Sqr2233 = v128::Square(Frame2233);
		const v128 SquareSums = v128::HAdd(Sqr0011, Sqr2233);

		vRMS = v128::Sqrt(m_MeanSquareEnvelope.Run4(SquareSums, vMeanSquare));
		vGainReduction = RunEnvelopes4(vRMS, vEnvelopeState);
	}

	m_EnvelopeState = v128::Extract<0>(vEnvelopeState);
	m_MeanSquare = v128::Extract<0>(vMeanSquare);

	// Process remaining samples as scalars
	if (i < nSamples)
	{
		float32 RMS = 0.0f;
		float32 GainReduction = 0.0f;
		float32 MeanSquare = m_MeanSquare;

		F_PRAGMA_LOOP_NOVECTOR
		for (; i < nSamples; i += 2)
		{
			const float32 SquareSum = FMath::Square(pBuffer[i]) + FMath::Square(pBuffer[i + 1]);

			m_MeanSquareEnvelope.Run(SquareSum + DC_OFFSET, MeanSquare);
			RMS = FMath::Sqrt(MeanSquare);
			GainReduction = RunEnvelopes(RMS);
		}

		m_MeanSquare = MeanSquare;
		m_LastLevel.store(RMS, std::memory_order_relaxed);
		m_LastGainReduction.store(GainReduction, std::memory_order_relaxed);
	}
	else
	{
		m_LastLevel.store(v128::Extract<3>(vRMS), std::memory_order_relaxed);
		m_LastGainReduction.store(v128::Extract<3>(vGainReduction), std::memory_order_relaxed);
	}
}

// ----------------------------------------------------------------
// Function:	ProcessCalcPeak2
// Description:	N/A
// ----------------------------------------------------------------
void FMixerDSP_Compressor::ProcessCalcPeak2(const float32* F_RESTRICT pBuffer, int nSamples)
{
	v128 vEnvelopeState = v128::Scalar(m_EnvelopeState);
	v128 vGainReduction = v128::Zero();
	v128 vLinkedLevel = v128::Zero();

	int i = 0;
	for (; i <= nSamples - 8; i += 8)
	{
		const v128 Frame0011 = v128::Load(pBuffer + i);
		const v128 Frame2233 = v128::Load(pBuffer + i + 4);
		const v128 Abs0011 = v128::Abs(Frame0011);
		const v128 Abs2233 = v128::Abs(Frame2233);
		const v128 PeaksL = v128::Shuffle2<0, 2, 0, 2>(Abs0011, Abs2233);
		const v128 PeaksR = v128::Shuffle2<1, 3, 1, 3>(Abs0011, Abs2233);

		vLinkedLevel = v128::Max(PeaksL, PeaksR);
		vGainReduction = RunEnvelopes4(vLinkedLevel, vEnvelopeState);
	}

	m_EnvelopeState = v128::Extract<0>(vEnvelopeState);

	// Process remaining samples as scalars
	if (i < nSamples)
	{
		float32 LinkedLevel = 0.0f;
		float32 GainReduction = 0.0f;

		F_PRAGMA_LOOP_NOVECTOR
		for (; i < nSamples; i += 2)
		{
			LinkedLevel = FMax(FMath::Abs(pBuffer[i]), FMath::Abs(pBuffer[i + 1]));
			GainReduction = RunEnvelopes(LinkedLevel);
		}

		m_LastLevel.store(LinkedLevel, std::memory_order_relaxed);
		m_LastGainReduction.store(GainReduction, std::memory_order_relaxed);
	}
	else
	{
		m_LastLevel.store(v128::Extract<3>(vLinkedLevel), std::memory_order_relaxed);
		m_LastGainReduction.store(v128::Extract<3>(vGainReduction), std::memory_order_relaxed);
	}
}

// ----------------------------------------------------------------
// Function:	ProcessRMS6
// Description:	N/A
// ----------------------------------------------------------------
void FMixerDSP_Compressor::ProcessRMS6(float32* F_RESTRICT pBuffer, int nSamples)
{
	v128 vMeanSquare = v128::Scalar(m_MeanSquare);
	v128 vEnvelopeState = v128::Scalar(m_EnvelopeState);
	v128 vGainReduction = v128::Zero();
	v128 vRMS = v128::Zero();

	// Process 24 samples per iteration
	int i = 0;
	for (; i <= nSamples - 24; i += 24)
	{
		const v128 Frame0000 = v128::Load(pBuffer + i);
		const v128 Frame0011 = v128::Load(pBuffer + i + 4);
		const v128 Frame1111 = v128::Load(pBuffer + i + 8);
		const v128 Frame2222 = v128::Load(pBuffer + i + 12);
		const v128 Frame2233 = v128::Load(pBuffer + i + 16);
		const v128 Frame3333 = v128::Load(pBuffer + i + 20);

		const v128 Low01  = v128::ConcatLow(Frame0000, Frame1111);
		const v128 Low23  = v128::ConcatLow(Frame2222, Frame3333);
		const v128 High01 = v128::ConcatHigh(Frame0000, Frame1111);
		const v128 High23 = v128::ConcatHigh(Frame2222, Frame3333);

		const v128 SquareSums01 = v128::MulAdd(Frame0011, Frame0011, v128::MulAdd(Low01, Low01, v128::Square(High01)));
		const v128 SquareSums23 = v128::MulAdd(Frame2233, Frame2233, v128::MulAdd(Low23, Low23, v128::Square(High23)));
		const v128 SquareSums = v128::HAdd(SquareSums01, SquareSums23);

		vRMS = v128::Sqrt(m_MeanSquareEnvelope.Run4(SquareSums, vMeanSquare));
		vGainReduction = RunEnvelopes4(vRMS, vEnvelopeState);

		const v128 GainReduction0000 = v128::Splat<0>(vGainReduction);
		const v128 GainReduction1111 = v128::Splat<1>(vGainReduction);
		const v128 GainReduction2222 = v128::Splat<2>(vGainReduction);
		const v128 GainReduction3333 = v128::Splat<3>(vGainReduction);
		const v128 GainReduction0011 = v128::InterleaveLow(vGainReduction, vGainReduction);
		const v128 GainReduction2233 = v128::InterleaveHigh(vGainReduction, vGainReduction);

		v128::Store(v128::Mul(Frame0000, GainReduction0000), pBuffer + i);
		v128::Store(v128::Mul(Frame0011, GainReduction0011), pBuffer + i + 4);
		v128::Store(v128::Mul(Frame1111, GainReduction1111), pBuffer + i + 8);
		v128::Store(v128::Mul(Frame2222, GainReduction2222), pBuffer + i + 12);
		v128::Store(v128::Mul(Frame2233, GainReduction2233), pBuffer + i + 16);
		v128::Store(v128::Mul(Frame3333, GainReduction3333), pBuffer + i + 20);
	}

	m_EnvelopeState = v128::Extract<0>(vEnvelopeState);
	m_MeanSquare = v128::Extract<0>(vMeanSquare);

	// Process remaining samples as scalars
	if (i < nSamples)
	{
		float32 RMS = 0.0f;
		float32 GainReduction = 0.0f;
		float32 MeanSquare = m_MeanSquare;

		F_PRAGMA_LOOP_NOVECTOR
		for (; i < nSamples; i += 6)
		{
			const float32 Sum0 = FMath::Square(pBuffer[i + 0]) + FMath::Square(pBuffer[i + 1]);
			const float32 Sum1 = FMath::Square(pBuffer[i + 2]) + FMath::Square(pBuffer[i + 3]);
			const float32 Sum2 = FMath::Square(pBuffer[i + 4]) + FMath::Square(pBuffer[i + 5]);
			const float32 SquareSum = Sum0 + Sum1 + Sum2;

			m_MeanSquareEnvelope.Run(SquareSum + DC_OFFSET, MeanSquare);
			RMS = FMath::Sqrt(MeanSquare);
			GainReduction = RunEnvelopes(RMS);

			if (GainReduction < 1.0f)
			{
				for (int c = 0; c < 6; c++)
					pBuffer[i + c] *= GainReduction;
			}
		}

		m_MeanSquare = MeanSquare;
		m_LastLevel.store(RMS, std::memory_order_relaxed);
		m_LastGainReduction.store(GainReduction, std::memory_order_relaxed);
	}
	else
	{
		m_LastLevel.store(v128::Extract<3>(vRMS), std::memory_order_relaxed);
		m_LastGainReduction.store(v128::Extract<3>(vGainReduction), std::memory_order_relaxed);
	}
}

// ----------------------------------------------------------------
// Function:	ProcessPeak6
// Description:	N/A
// ----------------------------------------------------------------
void FMixerDSP_Compressor::ProcessPeak6(float32* F_RESTRICT pBuffer, int nSamples)
{
	v128 vEnvelopeState = v128::Scalar(m_EnvelopeState);
	v128 vGainReduction = v128::Zero();
	v128 vLinkedLevel = v128::Zero();

	// Process 24 samples per iteration
	int i = 0;
	for (; i <= nSamples - 24; i += 24)
	{
		const v128 Frame0000 = v128::Load(pBuffer + i);
		const v128 Frame0011 = v128::Load(pBuffer + i + 4);
		const v128 Frame1111 = v128::Load(pBuffer + i + 8);
		const v128 Frame2222 = v128::Load(pBuffer + i + 12);
		const v128 Frame2233 = v128::Load(pBuffer + i + 16);
		const v128 Frame3333 = v128::Load(pBuffer + i + 20);

		const v128 Abs0000 = v128::Abs(Frame0000);
		const v128 Abs1111 = v128::Abs(Frame1111);
		const v128 Abs2222 = v128::Abs(Frame2222);
		const v128 Abs3333 = v128::Abs(Frame3333);

		v128 Peaks01 = v128::Max(v128::ConcatLow(Abs0000, Abs1111), v128::ConcatHigh(Abs0000, Abs1111));
		v128 Peaks23 = v128::Max(v128::ConcatLow(Abs2222, Abs3333), v128::ConcatHigh(Abs2222, Abs3333));
		Peaks01 = v128::Max(Peaks01, v128::Abs(Frame0011));
		Peaks23 = v128::Max(Peaks23, v128::Abs(Frame2233));
		Peaks01 = v128::Max(Peaks01, v128::Shuffle1<1, 0, 3, 2>(Peaks01));
		Peaks23 = v128::Max(Peaks23, v128::Shuffle1<1, 0, 3, 2>(Peaks23));

		vLinkedLevel = v128::Shuffle2<0, 2, 0, 2>(Peaks01, Peaks23);
		vGainReduction = RunEnvelopes4(vLinkedLevel, vEnvelopeState);

		const v128 GainReduction0000 = v128::Splat<0>(vGainReduction);
		const v128 GainReduction1111 = v128::Splat<1>(vGainReduction);
		const v128 GainReduction2222 = v128::Splat<2>(vGainReduction);
		const v128 GainReduction3333 = v128::Splat<3>(vGainReduction);
		const v128 GainReduction0011 = v128::InterleaveLow(vGainReduction, vGainReduction);
		const v128 GainReduction2233 = v128::InterleaveHigh(vGainReduction, vGainReduction);

		v128::Store(v128::Mul(Frame0000, GainReduction0000), pBuffer + i);
		v128::Store(v128::Mul(Frame0011, GainReduction0011), pBuffer + i + 4);
		v128::Store(v128::Mul(Frame1111, GainReduction1111), pBuffer + i + 8);
		v128::Store(v128::Mul(Frame2222, GainReduction2222), pBuffer + i + 12);
		v128::Store(v128::Mul(Frame2233, GainReduction2233), pBuffer + i + 16);
		v128::Store(v128::Mul(Frame3333, GainReduction3333), pBuffer + i + 20);
	}

	m_EnvelopeState = v128::Extract<0>(vEnvelopeState);

	// Process remaining samples as scalars
	if (i < nSamples)
	{
		float32 LinkedLevel = 0.0f;
		float32 GainReduction = 0.0f;

		F_PRAGMA_LOOP_NOVECTOR
		for (; i < nSamples; i += 6)
		{
			const float32 Level0 = FMax(FMath::Abs(pBuffer[i + 0]), FMath::Abs(pBuffer[i + 1]));
			const float32 Level1 = FMax(FMath::Abs(pBuffer[i + 2]), FMath::Abs(pBuffer[i + 3]));
			const float32 Level2 = FMax(FMath::Abs(pBuffer[i + 4]), FMath::Abs(pBuffer[i + 5]));

			LinkedLevel = FMax3(Level0, Level1, Level2);
			GainReduction = RunEnvelopes(LinkedLevel);

			if (GainReduction < 1.0f)
			{
				for (int c = 0; c < 6; c++)
					pBuffer[i + c] *= GainReduction;
			}
		}

		m_LastLevel.store(LinkedLevel, std::memory_order_relaxed);
		m_LastGainReduction.store(GainReduction, std::memory_order_relaxed);
	}
	else
	{
		m_LastLevel.store(v128::Extract<3>(vLinkedLevel), std::memory_order_relaxed);
		m_LastGainReduction.store(v128::Extract<3>(vGainReduction), std::memory_order_relaxed);
	}
}

// ----------------------------------------------------------------
// Function:	ProcessCalcRMS6
// Description:	N/A
// ----------------------------------------------------------------
void FMixerDSP_Compressor::ProcessCalcRMS6(const float32* F_RESTRICT pBuffer, int nSamples)
{
	v128 vMeanSquare = v128::Scalar(m_MeanSquare);
	v128 vEnvelopeState = v128::Scalar(m_EnvelopeState);
	v128 vGainReduction = v128::Zero();
	v128 vRMS = v128::Zero();

	// Process 24 samples per iteration
	int i = 0;
	for (; i <= nSamples - 24; i += 24)
	{
		const v128 Frame0000 = v128::Load(pBuffer + i);
		const v128 Frame0011 = v128::Load(pBuffer + i + 4);
		const v128 Frame1111 = v128::Load(pBuffer + i + 8);
		const v128 Frame2222 = v128::Load(pBuffer + i + 12);
		const v128 Frame2233 = v128::Load(pBuffer + i + 16);
		const v128 Frame3333 = v128::Load(pBuffer + i + 20);

		const v128 Low01  = v128::ConcatLow(Frame0000, Frame1111);
		const v128 Low23  = v128::ConcatLow(Frame2222, Frame3333);
		const v128 High01 = v128::ConcatHigh(Frame0000, Frame1111);
		const v128 High23 = v128::ConcatHigh(Frame2222, Frame3333);

		const v128 SquareSums01 = v128::MulAdd(Frame0011, Frame0011, v128::MulAdd(Low01, Low01, v128::Square(High01)));
		const v128 SquareSums23 = v128::MulAdd(Frame2233, Frame2233, v128::MulAdd(Low23, Low23, v128::Square(High23)));
		const v128 SquareSums = v128::HAdd(SquareSums01, SquareSums23);

		vRMS = v128::Sqrt(m_MeanSquareEnvelope.Run4(SquareSums, vMeanSquare));
		vGainReduction = RunEnvelopes4(vRMS, vEnvelopeState);
	}

	m_EnvelopeState = v128::Extract<0>(vEnvelopeState);
	m_MeanSquare = v128::Extract<0>(vMeanSquare);

	// Process remaining samples as scalars
	if (i < nSamples)
	{
		float32 RMS = 0.0f;
		float32 GainReduction = 0.0f;
		float32 MeanSquare = m_MeanSquare;

		F_PRAGMA_LOOP_NOVECTOR
		for (; i < nSamples; i += 6)
		{
			const float32 Sum0 = FMath::Square(pBuffer[i + 0]) + FMath::Square(pBuffer[i + 1]);
			const float32 Sum1 = FMath::Square(pBuffer[i + 2]) + FMath::Square(pBuffer[i + 3]);
			const float32 Sum2 = FMath::Square(pBuffer[i + 4]) + FMath::Square(pBuffer[i + 5]);
			const float32 SquareSum = Sum0 + Sum1 + Sum2;

			m_MeanSquareEnvelope.Run(SquareSum + DC_OFFSET, MeanSquare);
			RMS = FMath::Sqrt(MeanSquare);
			GainReduction = RunEnvelopes(RMS);
		}

		m_MeanSquare = MeanSquare;
		m_LastLevel.store(RMS, std::memory_order_relaxed);
		m_LastGainReduction.store(GainReduction, std::memory_order_relaxed);
	}
	else
	{
		m_LastLevel.store(v128::Extract<3>(vRMS), std::memory_order_relaxed);
		m_LastGainReduction.store(v128::Extract<3>(vGainReduction), std::memory_order_relaxed);
	}
}

// ----------------------------------------------------------------
// Function:	ProcessCalcPeak6
// Description:	N/A
// ----------------------------------------------------------------
void FMixerDSP_Compressor::ProcessCalcPeak6(const float32* F_RESTRICT pBuffer, int nSamples)
{
	v128 vEnvelopeState = v128::Scalar(m_EnvelopeState);
	v128 vGainReduction = v128::Zero();
	v128 vLinkedLevel = v128::Zero();

	// Process 24 samples per iteration
	int i = 0;
	for (; i <= nSamples - 24; i += 24)
	{
		const v128 Frame0000 = v128::Load(pBuffer + i);
		const v128 Frame0011 = v128::Load(pBuffer + i + 4);
		const v128 Frame1111 = v128::Load(pBuffer + i + 8);
		const v128 Frame2222 = v128::Load(pBuffer + i + 12);
		const v128 Frame2233 = v128::Load(pBuffer + i + 16);
		const v128 Frame3333 = v128::Load(pBuffer + i + 20);

		const v128 Abs0000 = v128::Abs(Frame0000);
		const v128 Abs1111 = v128::Abs(Frame1111);
		const v128 Abs2222 = v128::Abs(Frame2222);
		const v128 Abs3333 = v128::Abs(Frame3333);

		v128 Peaks01 = v128::Max(v128::ConcatLow(Abs0000, Abs1111), v128::ConcatHigh(Abs0000, Abs1111));
		v128 Peaks23 = v128::Max(v128::ConcatLow(Abs2222, Abs3333), v128::ConcatHigh(Abs2222, Abs3333));
		Peaks01 = v128::Max(Peaks01, v128::Abs(Frame0011));
		Peaks23 = v128::Max(Peaks23, v128::Abs(Frame2233));
		Peaks01 = v128::Max(Peaks01, v128::Shuffle1<1, 0, 3, 2>(Peaks01));
		Peaks23 = v128::Max(Peaks23, v128::Shuffle1<1, 0, 3, 2>(Peaks23));

		vLinkedLevel = v128::Shuffle2<0, 2, 0, 2>(Peaks01, Peaks23);
		vGainReduction = RunEnvelopes4(vLinkedLevel, vEnvelopeState);
	}

	m_EnvelopeState = v128::Extract<0>(vEnvelopeState);

	// Process remaining samples as scalars
	if (i < nSamples)
	{
		float32 LinkedLevel = 0.0f;
		float32 GainReduction = 0.0f;

		F_PRAGMA_LOOP_NOVECTOR
		for (; i < nSamples; i += 6)
		{
			const float32 Level0 = FMax(FMath::Abs(pBuffer[i + 0]), FMath::Abs(pBuffer[i + 1]));
			const float32 Level1 = FMax(FMath::Abs(pBuffer[i + 2]), FMath::Abs(pBuffer[i + 3]));
			const float32 Level2 = FMax(FMath::Abs(pBuffer[i + 4]), FMath::Abs(pBuffer[i + 5]));

			LinkedLevel = FMax3(Level0, Level1, Level2);
			GainReduction = RunEnvelopes(LinkedLevel);
		}

		m_LastLevel.store(LinkedLevel, std::memory_order_relaxed);
		m_LastGainReduction.store(GainReduction, std::memory_order_relaxed);
	}
	else
	{
		m_LastLevel.store(v128::Extract<3>(vLinkedLevel), std::memory_order_relaxed);
		m_LastGainReduction.store(v128::Extract<3>(vGainReduction), std::memory_order_relaxed);
	}
}

// ----------------------------------------------------------------
// Function:	ProcessRMS8
// Description:	N/A
// ----------------------------------------------------------------
void FMixerDSP_Compressor::ProcessRMS8(float32* F_RESTRICT pBuffer, int nSamples)
{
	v128 vMeanSquare = v128::Scalar(m_MeanSquare);
	v128 vEnvelopeState = v128::Scalar(m_EnvelopeState);
	v128 vGainReduction = v128::Zero();
	v128 vRMS = v128::Zero();

	// Process 32 samples per iteration
	int i = 0;
	for (; i <= nSamples - 32; i += 32)
	{
		const v128 Frame0_0 = v128::Load(pBuffer + i);
		const v128 Frame0_1 = v128::Load(pBuffer + i + 4);
		const v128 Frame1_0 = v128::Load(pBuffer + i + 8);
		const v128 Frame1_1 = v128::Load(pBuffer + i + 12);
		const v128 Frame2_0 = v128::Load(pBuffer + i + 16);
		const v128 Frame2_1 = v128::Load(pBuffer + i + 20);
		const v128 Frame3_0 = v128::Load(pBuffer + i + 24);
		const v128 Frame3_1 = v128::Load(pBuffer + i + 28);

		const v128 Sum0 = v128::MulAdd(Frame0_0, Frame0_0, v128::Square(Frame0_1));
		const v128 Sum1 = v128::MulAdd(Frame1_0, Frame1_0, v128::Square(Frame1_1));
		const v128 Sum2 = v128::MulAdd(Frame2_0, Frame2_0, v128::Square(Frame2_1));
		const v128 Sum3 = v128::MulAdd(Frame3_0, Frame3_0, v128::Square(Frame3_1));
		const v128 Sum4 = v128::HAdd(Sum0, Sum1);
		const v128 Sum5 = v128::HAdd(Sum2, Sum3);
		const v128 SquareSums = v128::HAdd(Sum4, Sum5);

		vRMS = v128::Sqrt(m_MeanSquareEnvelope.Run4(SquareSums, vMeanSquare));
		vGainReduction = RunEnvelopes4(vRMS, vEnvelopeState);

		const v128 GainReduction0 = v128::Splat<0>(vGainReduction);
		const v128 GainReduction1 = v128::Splat<1>(vGainReduction);
		const v128 GainReduction2 = v128::Splat<2>(vGainReduction);
		const v128 GainReduction3 = v128::Splat<3>(vGainReduction);

		v128::Store(v128::Mul(Frame0_0, GainReduction0), pBuffer + i);
		v128::Store(v128::Mul(Frame0_1, GainReduction0), pBuffer + i + 4);
		v128::Store(v128::Mul(Frame1_0, GainReduction1), pBuffer + i + 8);
		v128::Store(v128::Mul(Frame1_1, GainReduction1), pBuffer + i + 12);
		v128::Store(v128::Mul(Frame2_0, GainReduction2), pBuffer + i + 16);
		v128::Store(v128::Mul(Frame2_1, GainReduction2), pBuffer + i + 20);
		v128::Store(v128::Mul(Frame3_0, GainReduction3), pBuffer + i + 24);
		v128::Store(v128::Mul(Frame3_1, GainReduction3), pBuffer + i + 28);
	}

	m_EnvelopeState = v128::Extract<0>(vEnvelopeState);
	m_MeanSquare = v128::Extract<0>(vMeanSquare);

	// Process remaining samples as scalars
	if (i < nSamples)
	{
		float32 RMS = 0.0f;
		float32 GainReduction = 0.0f;
		float32 MeanSquare = m_MeanSquare;

		F_PRAGMA_LOOP_NOVECTOR
		for (; i < nSamples; i += 8)
		{
			const float32 Sum0 = FMath::Square(pBuffer[i + 0]) + FMath::Square(pBuffer[i + 1]);
			const float32 Sum1 = FMath::Square(pBuffer[i + 2]) + FMath::Square(pBuffer[i + 3]);
			const float32 Sum2 = FMath::Square(pBuffer[i + 4]) + FMath::Square(pBuffer[i + 5]);
			const float32 Sum3 = FMath::Square(pBuffer[i + 6]) + FMath::Square(pBuffer[i + 7]);
			const float32 Sum4 = Sum0 + Sum1;
			const float32 Sum5 = Sum2 + Sum3;
			const float32 SquareSum = Sum4 + Sum5;

			m_MeanSquareEnvelope.Run(SquareSum + DC_OFFSET, MeanSquare);
			RMS = FMath::Sqrt(MeanSquare);
			GainReduction = RunEnvelopes(RMS);

			if (GainReduction < 1.0f)
			{
				for (int c = 0; c < 8; c++)
					pBuffer[i + c] *= GainReduction;
			}
		}

		m_MeanSquare = MeanSquare;
		m_LastLevel.store(RMS, std::memory_order_relaxed);
		m_LastGainReduction.store(GainReduction, std::memory_order_relaxed);
	}
	else
	{
		m_LastLevel.store(v128::Extract<3>(vRMS), std::memory_order_relaxed);
		m_LastGainReduction.store(v128::Extract<3>(vGainReduction), std::memory_order_relaxed);
	}
}

// ----------------------------------------------------------------
// Function:	ProcessPeak8
// Description:	N/A
// ----------------------------------------------------------------
void FMixerDSP_Compressor::ProcessPeak8(float32* F_RESTRICT pBuffer, int nSamples)
{
	v128 vEnvelopeState = v128::Scalar(m_EnvelopeState);
	v128 vGainReduction = v128::Zero();
	v128 vLinkedLevel = v128::Zero();

	// Process 32 samples per iteration
	int i = 0;
	for (; i <= nSamples - 32; i += 32)
	{
		const v128 Frame0_0 = v128::Load(pBuffer + i);
		const v128 Frame0_1 = v128::Load(pBuffer + i + 4);
		const v128 Frame1_0 = v128::Load(pBuffer + i + 8);
		const v128 Frame1_1 = v128::Load(pBuffer + i + 12);
		const v128 Frame2_0 = v128::Load(pBuffer + i + 16);
		const v128 Frame2_1 = v128::Load(pBuffer + i + 20);
		const v128 Frame3_0 = v128::Load(pBuffer + i + 24);
		const v128 Frame3_1 = v128::Load(pBuffer + i + 28);

		const v128 Peaks0000 = v128::Max(v128::Abs(Frame0_0), v128::Abs(Frame0_1));
		const v128 Peaks1111 = v128::Max(v128::Abs(Frame1_0), v128::Abs(Frame1_1));
		const v128 Peaks2222 = v128::Max(v128::Abs(Frame2_0), v128::Abs(Frame2_1));
		const v128 Peaks3333 = v128::Max(v128::Abs(Frame3_0), v128::Abs(Frame3_1));
		const v128 Peaks0011 = v128::Max(v128::ConcatLow(Peaks0000, Peaks1111), v128::ConcatHigh(Peaks0000, Peaks1111));
		const v128 Peaks2233 = v128::Max(v128::ConcatLow(Peaks2222, Peaks3333), v128::ConcatHigh(Peaks2222, Peaks3333));
		const v128 PeaksL = v128::Shuffle2<0, 2, 0, 2>(Peaks0011, Peaks2233);
		const v128 PeaksR = v128::Shuffle2<1, 3, 1, 3>(Peaks0011, Peaks2233);
		
		vLinkedLevel = v128::Max(PeaksL, PeaksR);
		vGainReduction = RunEnvelopes4(vLinkedLevel, vEnvelopeState);

		const v128 GainReduction0 = v128::Splat<0>(vGainReduction);
		const v128 GainReduction1 = v128::Splat<1>(vGainReduction);
		const v128 GainReduction2 = v128::Splat<2>(vGainReduction);
		const v128 GainReduction3 = v128::Splat<3>(vGainReduction);

		v128::Store(v128::Mul(Frame0_0, GainReduction0), pBuffer + i);
		v128::Store(v128::Mul(Frame0_1, GainReduction0), pBuffer + i + 4);
		v128::Store(v128::Mul(Frame1_0, GainReduction1), pBuffer + i + 8);
		v128::Store(v128::Mul(Frame1_1, GainReduction1), pBuffer + i + 12);
		v128::Store(v128::Mul(Frame2_0, GainReduction2), pBuffer + i + 16);
		v128::Store(v128::Mul(Frame2_1, GainReduction2), pBuffer + i + 20);
		v128::Store(v128::Mul(Frame3_0, GainReduction3), pBuffer + i + 24);
		v128::Store(v128::Mul(Frame3_1, GainReduction3), pBuffer + i + 28);
	}

	m_EnvelopeState = v128::Extract<0>(vEnvelopeState);

	// Process remaining samples as scalars
	if (i < nSamples)
	{
		float32 LinkedLevel = 0.0f;
		float32 GainReduction = 0.0f;

		F_PRAGMA_LOOP_NOVECTOR
		for (; i < nSamples; i += 8)
		{
			const float32 Level0 = FMax(FMath::Abs(pBuffer[i + 0]), FMath::Abs(pBuffer[i + 1]));
			const float32 Level1 = FMax(FMath::Abs(pBuffer[i + 2]), FMath::Abs(pBuffer[i + 3]));
			const float32 Level2 = FMax(FMath::Abs(pBuffer[i + 4]), FMath::Abs(pBuffer[i + 5]));
			const float32 Level3 = FMax(FMath::Abs(pBuffer[i + 6]), FMath::Abs(pBuffer[i + 7]));
			const float32 Level4 = FMax(Level0, Level1);
			const float32 Level5 = FMax(Level2, Level3);

			LinkedLevel = FMax(Level4, Level5);
			GainReduction = RunEnvelopes(LinkedLevel);

			if (GainReduction < 1.0f)
			{
				for (int c = 0; c < 8; c++)
					pBuffer[i + c] *= GainReduction;
			}
		}

		m_LastLevel.store(LinkedLevel, std::memory_order_relaxed);
		m_LastGainReduction.store(GainReduction, std::memory_order_relaxed);
	}
	else
	{
		m_LastLevel.store(v128::Extract<3>(vLinkedLevel), std::memory_order_relaxed);
		m_LastGainReduction.store(v128::Extract<3>(vGainReduction), std::memory_order_relaxed);
	}
}

// ----------------------------------------------------------------
// Function:	ProcessCalcRMS8
// Description:	N/A
// ----------------------------------------------------------------
void FMixerDSP_Compressor::ProcessCalcRMS8(const float32* F_RESTRICT pBuffer, int nSamples)
{
	v128 vMeanSquare = v128::Scalar(m_MeanSquare);
	v128 vEnvelopeState = v128::Scalar(m_EnvelopeState);
	v128 vGainReduction = v128::Zero();
	v128 vRMS = v128::Zero();

	// Process 32 samples per iteration
	int i = 0;
	for (; i <= nSamples - 32; i += 32)
	{
		const v128 Frame0_0 = v128::Load(pBuffer + i);
		const v128 Frame0_1 = v128::Load(pBuffer + i + 4);
		const v128 Frame1_0 = v128::Load(pBuffer + i + 8);
		const v128 Frame1_1 = v128::Load(pBuffer + i + 12);
		const v128 Frame2_0 = v128::Load(pBuffer + i + 16);
		const v128 Frame2_1 = v128::Load(pBuffer + i + 20);
		const v128 Frame3_0 = v128::Load(pBuffer + i + 24);
		const v128 Frame3_1 = v128::Load(pBuffer + i + 28);

		const v128 Sum0 = v128::MulAdd(Frame0_0, Frame0_0, v128::Square(Frame0_1));
		const v128 Sum1 = v128::MulAdd(Frame1_0, Frame1_0, v128::Square(Frame1_1));
		const v128 Sum2 = v128::MulAdd(Frame2_0, Frame2_0, v128::Square(Frame2_1));
		const v128 Sum3 = v128::MulAdd(Frame3_0, Frame3_0, v128::Square(Frame3_1));
		const v128 Sum4 = v128::HAdd(Sum0, Sum1);
		const v128 Sum5 = v128::HAdd(Sum2, Sum3);
		const v128 SquareSums = v128::HAdd(Sum4, Sum5);

		vRMS = v128::Sqrt(m_MeanSquareEnvelope.Run4(SquareSums, vMeanSquare));
		vGainReduction = RunEnvelopes4(vRMS, vEnvelopeState);
	}

	m_EnvelopeState = v128::Extract<0>(vEnvelopeState);
	m_MeanSquare = v128::Extract<0>(vMeanSquare);

	// Process remaining samples as scalars
	if (i < nSamples)
	{
		float32 RMS = 0.0f;
		float32 GainReduction = 0.0f;
		float32 MeanSquare = m_MeanSquare;

		F_PRAGMA_LOOP_NOVECTOR
		for (; i < nSamples; i += 8)
		{
			const float32 Sum0 = FMath::Square(pBuffer[i + 0]) + FMath::Square(pBuffer[i + 1]);
			const float32 Sum1 = FMath::Square(pBuffer[i + 2]) + FMath::Square(pBuffer[i + 3]);
			const float32 Sum2 = FMath::Square(pBuffer[i + 4]) + FMath::Square(pBuffer[i + 5]);
			const float32 Sum3 = FMath::Square(pBuffer[i + 6]) + FMath::Square(pBuffer[i + 7]);
			const float32 Sum4 = Sum0 + Sum1;
			const float32 Sum5 = Sum2 + Sum3;
			const float32 SquareSum = Sum4 + Sum5;

			m_MeanSquareEnvelope.Run(SquareSum + DC_OFFSET, MeanSquare);
			RMS = FMath::Sqrt(MeanSquare);
			GainReduction = RunEnvelopes(RMS);
		}

		m_MeanSquare = MeanSquare;
		m_LastLevel.store(RMS, std::memory_order_relaxed);
		m_LastGainReduction.store(GainReduction, std::memory_order_relaxed);
	}
	else
	{
		m_LastLevel.store(v128::Extract<3>(vRMS), std::memory_order_relaxed);
		m_LastGainReduction.store(v128::Extract<3>(vGainReduction), std::memory_order_relaxed);
	}
}

// ----------------------------------------------------------------
// Function:	ProcessCalcPeak8
// Description:	N/A
// ----------------------------------------------------------------
void FMixerDSP_Compressor::ProcessCalcPeak8(const float32* F_RESTRICT pBuffer, int nSamples)
{
	v128 vEnvelopeState = v128::Scalar(m_EnvelopeState);
	v128 vGainReduction = v128::Zero();
	v128 vLinkedLevel = v128::Zero();

	// Process 32 samples per iteration
	int i = 0;
	for (; i <= nSamples - 32; i += 32)
	{
		const v128 Frame0_0 = v128::Load(pBuffer + i);
		const v128 Frame0_1 = v128::Load(pBuffer + i + 4);
		const v128 Frame1_0 = v128::Load(pBuffer + i + 8);
		const v128 Frame1_1 = v128::Load(pBuffer + i + 12);
		const v128 Frame2_0 = v128::Load(pBuffer + i + 16);
		const v128 Frame2_1 = v128::Load(pBuffer + i + 20);
		const v128 Frame3_0 = v128::Load(pBuffer + i + 24);
		const v128 Frame3_1 = v128::Load(pBuffer + i + 28);

		const v128 Peaks0000 = v128::Max(v128::Abs(Frame0_0), v128::Abs(Frame0_1));
		const v128 Peaks1111 = v128::Max(v128::Abs(Frame1_0), v128::Abs(Frame1_1));
		const v128 Peaks2222 = v128::Max(v128::Abs(Frame2_0), v128::Abs(Frame2_1));
		const v128 Peaks3333 = v128::Max(v128::Abs(Frame3_0), v128::Abs(Frame3_1));
		const v128 Peaks0011 = v128::Max(v128::ConcatLow(Peaks0000, Peaks1111), v128::ConcatHigh(Peaks0000, Peaks1111));
		const v128 Peaks2233 = v128::Max(v128::ConcatLow(Peaks2222, Peaks3333), v128::ConcatHigh(Peaks2222, Peaks3333));
		const v128 PeaksL = v128::Shuffle2<0, 2, 0, 2>(Peaks0011, Peaks2233);
		const v128 PeaksR = v128::Shuffle2<1, 3, 1, 3>(Peaks0011, Peaks2233);
		
		vLinkedLevel = v128::Max(PeaksL, PeaksR);
		vGainReduction = RunEnvelopes4(vLinkedLevel, vEnvelopeState);
	}

	m_EnvelopeState = v128::Extract<0>(vEnvelopeState);

	// Process remaining samples as scalars
	if (i < nSamples)
	{
		float32 LinkedLevel = 0.0f;
		float32 GainReduction = 0.0f;

		F_PRAGMA_LOOP_NOVECTOR
		for (; i < nSamples; i += 8)
		{
			const float32 Level0 = FMax(FMath::Abs(pBuffer[i + 0]), FMath::Abs(pBuffer[i + 1]));
			const float32 Level1 = FMax(FMath::Abs(pBuffer[i + 2]), FMath::Abs(pBuffer[i + 3]));
			const float32 Level2 = FMax(FMath::Abs(pBuffer[i + 4]), FMath::Abs(pBuffer[i + 5]));
			const float32 Level3 = FMax(FMath::Abs(pBuffer[i + 6]), FMath::Abs(pBuffer[i + 7]));
			const float32 Level4 = FMax(Level0, Level1);
			const float32 Level5 = FMax(Level2, Level3);

			LinkedLevel = FMax(Level4, Level5);
			GainReduction = RunEnvelopes(LinkedLevel);
		}

		m_LastLevel.store(LinkedLevel, std::memory_order_relaxed);
		m_LastGainReduction.store(GainReduction, std::memory_order_relaxed);
	}
	else
	{
		m_LastLevel.store(v128::Extract<3>(vLinkedLevel), std::memory_order_relaxed);
		m_LastGainReduction.store(v128::Extract<3>(vGainReduction), std::memory_order_relaxed);
	}
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	FMixerDSP_CompressorApply::Reset
// Description:	N/A
// ----------------------------------------------------------------
void FMixerDSP_CompressorApply::Reset(const FAudioMixInfo&)
{
}

// ----------------------------------------------------------------
// Function:	FMixerDSP_CompressorApply::Process
// Description:	N/A
// ----------------------------------------------------------------
void FMixerDSP_CompressorApply::Process(const FAudioMixInfo& Context)
{
	const float32 GainReduction = m_pCompressor->GetGainReduction();
	if (GainReduction < 1.0f)
	{
		const v128 vGainReduction = v128::Scalar(GainReduction);

		float32* F_RESTRICT pBuffer = Context.m_pBuffer;
		int nSamples = Context.m_nSamples;

		while (nSamples >= 16)
		{
			v128::Store(v128::Mul(v128::Load(pBuffer), vGainReduction), pBuffer);
			v128::Store(v128::Mul(v128::Load(pBuffer + 4), vGainReduction), pBuffer + 4);
			v128::Store(v128::Mul(v128::Load(pBuffer + 8), vGainReduction), pBuffer + 8);
			v128::Store(v128::Mul(v128::Load(pBuffer + 12), vGainReduction), pBuffer + 12);

			pBuffer += 16;
			nSamples -= 16;
		}

		F_PRAGMA_LOOP_NOVECTOR
		while (nSamples--)
			*pBuffer++ *= GainReduction;
	}
}
