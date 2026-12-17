// ----------------------------------------------------------------
// File: dsp_spectrumanalyzer.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/math/math.h>
#include <framework/audio/base/mixer/mixer.h>
#include "dsp_spectrumanalyzer.h"

// Presets																						Bars  FFT    Attack   Release  MinHz   MaxHz
const FMixerDSP_SpectrumAnalyzer::LParameters FMixerDSP_SpectrumAnalyzer::PRESET_DEFAULT	= { 32,   2048,  0.005f,  0.25f,   60.0f,  15000.0f };
const FMixerDSP_SpectrumAnalyzer::LParameters FMixerDSP_SpectrumAnalyzer::PRESET_DETAILED	= { 64,   4096,  0.005f,  0.25f,   60.0f,  15000.0f };
const FMixerDSP_SpectrumAnalyzer::LParameters FMixerDSP_SpectrumAnalyzer::PRESET_NOTES		= { 88,   4096,  0.005f,  0.25f,   55.0f,  4186.0f  };

// ----------------------------------------------------------------
// Function:	FMixerDSP_SpectrumAnalyzer
// Description:	N/A
// ----------------------------------------------------------------
FMixerDSP_SpectrumAnalyzer::FMixerDSP_SpectrumAnalyzer(const LParameters& Params)
	: m_Parameters(Params)
{
	F_ASSERT(FMath::IsPowerOfTwo(Params.m_FFTSize));
	F_ASSERT(Params.m_FFTSize >= 512);
	F_ASSERT(Params.m_nBars > 0);
	F_ASSERT(Params.m_AttackTime > 0.0f);
	F_ASSERT(Params.m_ReleaseTime > 0.0f);
	F_ASSERT(Params.m_MinFrequency > 0.0f);
	F_ASSERT(Params.m_MaxFrequency > Params.m_MinFrequency);
}

// ----------------------------------------------------------------
// Function:	Reset
// Description:	N/A
// ----------------------------------------------------------------
void FMixerDSP_SpectrumAnalyzer::Reset(const FAudioMixInfo& Context)
{
	const int FFTSize = m_Parameters.m_FFTSize;
	const int nBars = m_Parameters.m_nBars;

	m_SampleRate = Context.m_SampleRate;

	// Per-sample exponential decay to 6% of the delta in the given time, as FEnvelope::Initialize
	m_AttackDecay  = FMath::Pow(0.06f, 1.0f / (m_Parameters.m_AttackTime  * float32(Context.m_SampleRate)));
	m_ReleaseDecay = FMath::Pow(0.06f, 1.0f / (m_Parameters.m_ReleaseTime * float32(Context.m_SampleRate)));
	m_LastComputeWriteCount = 0;
	m_RestartWriteCount = 0;

	// Hann window: w(n) = 0.5 * (1 - cos(2*pi*n / (N-1)))
	m_Window.SetNum(FFTSize);
	for (int i = 0; i < FFTSize; i++)
	{
		const float32 Phase = FMath::Numbers<float32>::PI_TWO * float32(i) / float32(FFTSize - 1);
		m_Window[i] = 0.5f * (1.0f - FMath::Cos(Phase));
	}

	// FFT working buffer (real + imaginary per sample)
	m_FFTBuffer.SetNum(2 * FFTSize);

	// Twiddle factors: W_N^k = (cos(-2*pi*k/N), sin(-2*pi*k/N)) for k = 0..N/2-1
	m_Twiddle.SetNum(FFTSize);
	for (int k = 0; k < FFTSize / 2; k++)
	{
		const float32 Angle = -FMath::Numbers<float32>::PI_TWO * float32(k) / float32(FFTSize);
		FMath::SinCos(Angle, m_Twiddle[2 * k + 1], m_Twiddle[2 * k]);
	}

	// Bit-reversal permutation table
	m_BitReversal.SetNum(FFTSize);

	const int nBits = int(FMath::Log2(uint32(FFTSize)));
	for (int i = 0; i < FFTSize; i++)
	{
		int Reversed = 0;
		int x = i;
		for (int b = 0; b < nBits; b++)
		{
			Reversed = (Reversed << 1) | (x & 1);
			x >>= 1;
		}
		m_BitReversal[i] = Reversed;
	}

	// Bar frequency-to-bin mappings (logarithmically spaced)
	m_BarBinStart.SetNum(nBars);
	m_BarBinEnd.SetNum(nBars);

	const float32 FreqPerBin = float32(Context.m_SampleRate) / float32(FFTSize);
	const float32 LogRatio = FMath::Log(m_Parameters.m_MaxFrequency / m_Parameters.m_MinFrequency);
	const int MaxBin = FFTSize / 2 - 1;

	for (int i = 0; i < nBars; i++)
	{
		const float32 FreqLow = m_Parameters.m_MinFrequency * FMath::Exp(LogRatio * float32(i) / float32(nBars));
		const float32 FreqHigh = m_Parameters.m_MinFrequency * FMath::Exp(LogRatio * float32(i + 1) / float32(nBars));

		m_BarBinStart[i] = FClamp(int(FreqLow / FreqPerBin), 1, MaxBin);
		m_BarBinEnd[i] = FClamp(int(FreqHigh / FreqPerBin), 1, MaxBin);

		if (m_BarBinEnd[i] < m_BarBinStart[i])
			m_BarBinEnd[i] = m_BarBinStart[i];
	}

	// Bar state
	m_Bars.SetNum(nBars);
	m_Bars.SetMemoryZero();
	m_BarState.SetNum(nBars);
	m_BarState.SetMemoryZero();

	// Downmix scratch buffer (audio thread)
	m_DownmixScratch.SetNum(MAX_CALLBACK_FRAMES);

	// Sample capture ring buffer
	m_SampleBuffer.Free();
	m_SampleBuffer.Alloc(FFTSize * 2);
}

// ----------------------------------------------------------------
// Function:	Process
// Description:	N/A
// ----------------------------------------------------------------
void FMixerDSP_SpectrumAnalyzer::Process(const FAudioMixInfo& Context)
{
	const int nFrames = FMin(int(Context.m_nFrames), MAX_CALLBACK_FRAMES);
	const int nChannels = int(Context.m_nChannels);
	const float32* pBuffer = Context.m_pBuffer;
	float32* pMono = m_DownmixScratch.GetPtr();

	if (nChannels == 2)
	{
		for (int i = 0; i < nFrames; i++)
			pMono[i] = (pBuffer[2 * i] + pBuffer[2 * i + 1]) * 0.5f;
	}
	else
	{
		const float32 Scale = 1.0f / float32(nChannels);
		for (int i = 0; i < nFrames; i++)
		{
			float32 Sum = 0.0f;
			for (int c = 0; c < nChannels; c++)
				Sum += pBuffer[i * nChannels + c];
			pMono[i] = Sum * Scale;
		}
	}

	m_SampleBuffer.Write(pMono, uint32(nFrames));
}

// ----------------------------------------------------------------
// Function:	Restart
// Description:	N/A
// ----------------------------------------------------------------
void FMixerDSP_SpectrumAnalyzer::Restart()
{
	m_RestartWriteCount = m_SampleBuffer.GetWriteCount();
	m_LastComputeWriteCount = m_RestartWriteCount;
	m_Bars.SetMemoryZero();
	m_BarState.SetMemoryZero();
}

// ----------------------------------------------------------------
// Function:	Compute
// Description:	N/A
// ----------------------------------------------------------------
void FMixerDSP_SpectrumAnalyzer::Compute()
{
	const int FFTSize = m_Parameters.m_FFTSize;
	const int nBars = m_Parameters.m_nBars;

	// Wait for a full window of samples after a restart
	if (m_SampleBuffer.GetWriteCount() - m_RestartWriteCount < uint(FFTSize))
		return;

	// Read the last FFTSize mono samples into the first half of the FFT buffer
	if (!m_SampleBuffer.ReadLast(m_FFTBuffer.GetPtr(), uint(FFTSize)))
		return;

	// Collapse the envelope steps of the elapsed samples into one multiply for correct timing at any call rate
	const uint WriteCount = m_SampleBuffer.GetWriteCount();
	const uint nElapsed = WriteCount - m_LastComputeWriteCount;
	m_LastComputeWriteCount = WriteCount;

	const float32 AttackDecayN = FMath::Pow(m_AttackDecay, float32(nElapsed));
	const float32 ReleaseDecayN = FMath::Pow(m_ReleaseDecay, float32(nElapsed));

	// Apply the Hann window and expand to complex interleaved in place, right to left to keep unread input
	for (int i = FFTSize - 1; i >= 0; i--)
	{
		const float32 Sample = m_FFTBuffer[i];
		m_FFTBuffer[2 * i] = Sample * m_Window[i];
		m_FFTBuffer[2 * i + 1] = 0.0f;
	}

	RunFFT(m_FFTBuffer.GetPtr());

	// Normalization: 4/N yields ~1.0 for a full-scale sine tone with the Hann window
	const float32 Norm = 4.0f / float32(FFTSize);

	for (int iBar = 0; iBar < nBars; iBar++)
	{
		// Peak magnitude across all FFT bins in the frequency range of this bar
		float32 PeakMag = 0.0f;
		for (int iBin = m_BarBinStart[iBar]; iBin <= m_BarBinEnd[iBar]; iBin++)
		{
			const float32 Re = m_FFTBuffer[2 * iBin];
			const float32 Im = m_FFTBuffer[2 * iBin + 1];
			PeakMag = FMax(PeakMag, FMath::Sqrt(Re * Re + Im * Im) * Norm);
		}

		// Apply N-step attack or release smoothing based on elapsed audio samples
		float32& rState = m_BarState[iBar];
		const float32 DecayN = PeakMag >= rState ? AttackDecayN : ReleaseDecayN;
		rState = PeakMag + DecayN * (rState - PeakMag);

		m_Bars[iBar] = rState;
	}
}

// ----------------------------------------------------------------
// Function:	RunFFT
// Description:	In-place radix-2 DIT FFT on N complex interleaved samples
// ----------------------------------------------------------------
void FMixerDSP_SpectrumAnalyzer::RunFFT(float32* pData) const
{
	const int FFTSize = m_Parameters.m_FFTSize;

	// Apply bit-reversal permutation
	for (int i = 0; i < FFTSize; i++)
	{
		const int j = m_BitReversal[i];
		if (i < j)
		{
			FSwap(pData[2 * i], pData[2 * j]);
			FSwap(pData[2 * i + 1], pData[2 * j + 1]);
		}
	}

	// Butterfly stages: stride doubles from 2 to N
	for (int Stride = 2; Stride <= FFTSize; Stride <<= 1)
	{
		const int Half = Stride >> 1;
		const int TwiddleStep = FFTSize / Stride;

		for (int g = 0; g < FFTSize; g += Stride)
		{
			for (int k = 0; k < Half; k++)
			{
				const int p = g + k;
				const int q = g + k + Half;
				const int ti = 2 * k * TwiddleStep;

				const float32 Wr = m_Twiddle[ti];
				const float32 Wi = m_Twiddle[ti + 1];

				const float32 TRe = Wr * pData[2 * q] - Wi * pData[2 * q + 1];
				const float32 TIm = Wr * pData[2 * q + 1] + Wi * pData[2 * q];

				pData[2 * q] = pData[2 * p] - TRe;
				pData[2 * q + 1] = pData[2 * p + 1] - TIm;
				pData[2 * p] = pData[2 * p] + TRe;
				pData[2 * p + 1] = pData[2 * p + 1] + TIm;
			}
		}
	}
}
