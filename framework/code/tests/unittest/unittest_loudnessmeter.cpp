// ----------------------------------------------------------------
// File: unittest_loudnessmeter.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/audio/base/audioutil.h>
#include <framework/audio/base/mixer/mixer.h>
#include <framework/audio/dsp/dsp_loudnessmeter.h>
#include "unittest.h"

// Frames per processed buffer, not a multiple of the 100 ms block so blocks complete inside a buffer
inline constexpr uint F_LOUDNESS_TEST_FRAMES = 1000;
// Tolerance of the EBU Tech 3341 test cases in LU
inline constexpr float32 F_LOUDNESS_TEST_TOLERANCE = 0.1f;

// ----------------------------------------------------------------
// Class:		FLoudnessTestSignal
// Description:	Feeds a 1 kHz stereo sine through a loudness meter
// ----------------------------------------------------------------
class FLoudnessTestSignal
{
public:
	FLoudnessTestSignal(uint32 SampleRate);

	// Feed a sine with the peak level in dBFS for a duration in seconds, FAudioUtil::ms_Silence_dB feeds digital silence
	void Feed(float32 LevelDB, float32 Seconds);
	// Returns the meter
	const FMixerDSP_LoudnessMeter& GetMeter() const { return m_Meter; }

private:
	FMixerDSP_LoudnessMeter m_Meter;
	FAudioMixInfo m_Context;
	float64 m_Phase = 0.0;
};

// ----------------------------------------------------------------
// Function:	FLoudnessTestSignal
// Description:	N/A
// ----------------------------------------------------------------
FLoudnessTestSignal::FLoudnessTestSignal(uint32 SampleRate)
{
	m_Context.m_SampleRate = SampleRate;
	m_Context.m_nChannels = 2;
	m_Meter.Reset(m_Context);
}

// ----------------------------------------------------------------
// Function:	Feed
// Description:	N/A
// ----------------------------------------------------------------
void FLoudnessTestSignal::Feed(float32 LevelDB, float32 Seconds)
{
	const float64 Amplitude = LevelDB > FAudioUtil::ms_Silence_dB ? FMath::Pow(10.0, float64(LevelDB) / 20.0) : 0.0;
	const float64 PhaseStep = 2.0 * FMath::Numbers<float64>::PI * 1000.0 / float64(m_Context.m_SampleRate);

	alignas(16) float32 aBuffer[F_LOUDNESS_TEST_FRAMES * 2];
	m_Context.m_pBuffer = aBuffer;

	uint64 nFrames = uint64(float64(Seconds) * float64(m_Context.m_SampleRate) + 0.5);
	while (nFrames > 0)
	{
		const uint nBufferFrames = uint(FMin<uint64>(nFrames, F_LOUDNESS_TEST_FRAMES));
		for (uint i = 0; i < nBufferFrames; i++)
		{
			const float32 Sample = float32(Amplitude * FMath::Sin(m_Phase));
			aBuffer[i * 2 + 0] = Sample;
			aBuffer[i * 2 + 1] = Sample;
			m_Phase = FMath::Modulo(m_Phase + PhaseStep, 2.0 * FMath::Numbers<float64>::PI);
		}

		m_Context.m_nFrames = nBufferFrames;
		m_Context.m_nSamples = nBufferFrames * 2;
		m_Meter.Process(m_Context);
		nFrames -= nBufferFrames;
	}

	m_Context.m_pBuffer = nullptr;
}

// ----------------------------------------------------------------
// Function:	FLoudnessTestNear
// Description:	Returns true if a loudness is within a tolerance of the expected loudness
// ----------------------------------------------------------------
static bool FLoudnessTestNear(float32 LUFS, float32 Expected, float32 Tolerance)
{
	return FMath::Abs(LUFS - Expected) <= Tolerance;
}

// ----------------------------------------------------------------
// Function:	FUnitTest_LoudnessMeterSine
// Description:	Test EBU Tech 3341 case 1, a stereo sine at -23 dBFS reads -23 LUFS
// ----------------------------------------------------------------
static int FUnitTest_LoudnessMeterSine()
{
	FLoudnessTestSignal Signal(48000);
	Signal.Feed(-23.0f, 20.0f);

	const FMixerDSP_LoudnessMeter& Meter = Signal.GetMeter();
	if (!FLoudnessTestNear(Meter.GetMomentary(), -23.0f, F_LOUDNESS_TEST_TOLERANCE))
		return __LINE__;
	if (!FLoudnessTestNear(Meter.GetShortTerm(), -23.0f, F_LOUDNESS_TEST_TOLERANCE))
		return __LINE__;
	if (!FLoudnessTestNear(Meter.GetIntegrated(), -23.0f, F_LOUDNESS_TEST_TOLERANCE))
		return __LINE__;
	if (!FLoudnessTestNear(Meter.GetMaxMomentary(), -23.0f, F_LOUDNESS_TEST_TOLERANCE))
		return __LINE__;
	if (!FLoudnessTestNear(Meter.GetMaxShortTerm(), -23.0f, F_LOUDNESS_TEST_TOLERANCE))
		return __LINE__;

	return 0;
}
F_UNITTEST_REGISTER("LoudnessMeter", "Sine", FUnitTest_LoudnessMeterSine);

// ----------------------------------------------------------------
// Function:	FUnitTest_LoudnessMeterSilence
// Description:	Test that silence counts in the short-term window and is gated from the integrated loudness
// ----------------------------------------------------------------
static int FUnitTest_LoudnessMeterSilence()
{
	FLoudnessTestSignal Signal(48000);
	const FMixerDSP_LoudnessMeter& Meter = Signal.GetMeter();

	Signal.Feed(FAudioUtil::ms_Silence_dB, 1.0f);
	if (Meter.GetShortTerm() != FNumericLimits<float32>::GetNegInf())
		return __LINE__;
	if (Meter.GetIntegrated() != FNumericLimits<float32>::GetNegInf())
		return __LINE__;

	// 1 s of signal in the 3 s short-term window is a third of its power
	Signal.Feed(-23.0f, 1.0f);
	if (!FLoudnessTestNear(Meter.GetMomentary(), -23.0f, F_LOUDNESS_TEST_TOLERANCE))
		return __LINE__;
	if (!FLoudnessTestNear(Meter.GetShortTerm(), -23.0f - 10.0f * FMath::Log10(3.0f), F_LOUDNESS_TEST_TOLERANCE))
		return __LINE__;
	// The 10 gating blocks ending in the signal are 1/4, 2/4 and 3/4 signal before 7 full ones
	if (!FLoudnessTestNear(Meter.GetIntegrated(), -23.0f + 10.0f * FMath::Log10(8.5f / 10.0f), F_LOUDNESS_TEST_TOLERANCE))
		return __LINE__;

	return 0;
}
F_UNITTEST_REGISTER("LoudnessMeter", "Silence", FUnitTest_LoudnessMeterSilence);

// ----------------------------------------------------------------
// Function:	FUnitTest_LoudnessMeterRelativeGate
// Description:	Test EBU Tech 3341 case 3, the relative gate drops the quiet start and end
// ----------------------------------------------------------------
static int FUnitTest_LoudnessMeterRelativeGate()
{
	FLoudnessTestSignal Signal(48000);
	Signal.Feed(-36.0f, 10.0f);
	Signal.Feed(-23.0f, 60.0f);
	Signal.Feed(-36.0f, 10.0f);

	const FMixerDSP_LoudnessMeter& Meter = Signal.GetMeter();
	if (!FLoudnessTestNear(Meter.GetIntegrated(), -23.0f, F_LOUDNESS_TEST_TOLERANCE))
		return __LINE__;
	if (!FLoudnessTestNear(Meter.GetMaxMomentary(), -23.0f, F_LOUDNESS_TEST_TOLERANCE))
		return __LINE__;
	if (!FLoudnessTestNear(Meter.GetMaxShortTerm(), -23.0f, F_LOUDNESS_TEST_TOLERANCE))
		return __LINE__;
	if (!FLoudnessTestNear(Meter.GetShortTerm(), -36.0f, F_LOUDNESS_TEST_TOLERANCE))
		return __LINE__;

	return 0;
}
F_UNITTEST_REGISTER("LoudnessMeter", "RelativeGate", FUnitTest_LoudnessMeterRelativeGate);

// ----------------------------------------------------------------
// Function:	FUnitTest_LoudnessMeterLong
// Description:	Test that the integrated loudness keeps measuring after 10 minutes
// ----------------------------------------------------------------
static int FUnitTest_LoudnessMeterLong()
{
	// 8000 Hz uses the generic K-weighting and keeps the test fast, only the difference is checked
	FLoudnessTestSignal Signal(8000);
	const FMixerDSP_LoudnessMeter& Meter = Signal.GetMeter();

	Signal.Feed(-30.0f, 600.0f);
	const float32 Integrated = Meter.GetIntegrated();
	if (Integrated == FNumericLimits<float32>::GetNegInf())
		return __LINE__;

	// 4 min at 10 dB more power raises the mean power of the 14 min to 3000 / 840 times that of the first 10 min
	Signal.Feed(-20.0f, 240.0f);
	if (!FLoudnessTestNear(Meter.GetIntegrated(), Integrated + 10.0f * FMath::Log10(3000.0f / 840.0f), 0.05f))
		return __LINE__;

	return 0;
}
F_UNITTEST_REGISTER("LoudnessMeter", "Long", FUnitTest_LoudnessMeterLong);
