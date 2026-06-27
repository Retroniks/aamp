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
// Description:	N/A
// ----------------------------------------------------------------
FMixerDSP_Limiter::FMixerDSP_Limiter(float32 ThresholddB, float32 ReleaseTime)
{
	F_ASSERT(ReleaseTime > 0.0f);

	m_Threshold = FAudioUtil::ConvertdB2Linear(ThresholddB);
	m_Threshold128 = v128::Scalar(m_Threshold);
	m_ReleaseTime = ReleaseTime;
	m_EnvelopeState = m_Threshold;
}

// ----------------------------------------------------------------
// Function:	Reset
// Description:	N/A
// ----------------------------------------------------------------
void FMixerDSP_Limiter::Reset(const FAudioMixInfo& Context)
{
	m_ReleaseEnvelope.Initialize(Context.m_SampleRate, m_ReleaseTime);
}

// ----------------------------------------------------------------
// Function:	Process
// Description:	N/A
// ----------------------------------------------------------------
void FMixerDSP_Limiter::Process(const FAudioMixInfo& Context)
{
	if (Context.m_nChannels == 2)
		Process2(Context.m_pBuffer, Context.m_nSamples);
	else if (Context.m_nChannels == 6)
		Process6(Context.m_pBuffer, Context.m_nSamples);
	else if (Context.m_nChannels == 8)
		Process8(Context.m_pBuffer, Context.m_nSamples);
	else
		ProcessAny(Context.m_pBuffer, Context.m_nSamples, Context.m_nChannels);
}

// ----------------------------------------------------------------
// Function:	ProcessAny
// Description:	N/A
// ----------------------------------------------------------------
void FMixerDSP_Limiter::ProcessAny(float32* F_RESTRICT pBuffer, int nSamples, int nChannels)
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
// Function:	Process2
// Description:	N/A
// ----------------------------------------------------------------
void FMixerDSP_Limiter::Process2(float32* F_RESTRICT pBuffer, int nSamples)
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
// Function:	Process6
// Description:	N/A
// ----------------------------------------------------------------
void FMixerDSP_Limiter::Process6(float32* F_RESTRICT pBuffer, int nSamples)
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
// Function:	Process8
// Description:	N/A
// ----------------------------------------------------------------
void FMixerDSP_Limiter::Process8(float32* F_RESTRICT pBuffer, int nSamples)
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
