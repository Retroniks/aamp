// ----------------------------------------------------------------
// File: unittest_modvoice.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/audio/base/mixer/mixer.h>
#include <framework/audio/base/mixer/submixvoice.h>
#include <framework/audio/base/mixer/voicegroup.h>
#include <framework/audio/mod/replayer/mod_waveform.h>
#include <framework/audio/mod/mod_voice.h>
#include "unittest.h"

// Mix rate, frames per buffer and number of buffers compared
inline constexpr uint F_MOD_VOICE_TEST_MIX_RATE = 48000;
inline constexpr uint F_MOD_VOICE_TEST_FRAMES = 257;
inline constexpr uint F_MOD_VOICE_TEST_BUFFERS = 8;
inline constexpr uint F_MOD_VOICE_TEST_SAMPLES = 64;

// ----------------------------------------------------------------
// Struct:		FModVoiceTestLoopPoints
// Description:	Loop mode and points of a test waveform
// ----------------------------------------------------------------
struct FModVoiceTestLoopPoints
{
	FModuleWaveform::LLoopMode m_Mode = FModuleWaveform::LLoopMode::NONE;
	uint m_Start = 0;
	uint m_End = 0;
};

// ----------------------------------------------------------------
// Function:	FModVoiceTestCreatePCM
// Description:	Fill the test PCM with random samples
// ----------------------------------------------------------------
static void FModVoiceTestCreatePCM(int16 (&aPCM)[F_MOD_VOICE_TEST_SAMPLES])
{
	uint32 Seed = 1;
	for (int16& rSample : aPCM)
	{
		Seed = Seed * 1664525 + 1013904223;
		rSample = int16(Seed >> 16);
	}
}

// ----------------------------------------------------------------
// Function:	FModVoiceTestUnroll
// Description:	Returns the waveform index of an index on a loop played unrolled
// ----------------------------------------------------------------
static uint FModVoiceTestUnroll(const FModVoiceTestLoopPoints& Loop, const uint i)
{
	if (Loop.m_Mode == FModuleWaveform::LLoopMode::NONE || i < Loop.m_End)
		return i;

	// A ping-pong loop plays every other pass mirrored, which repeats the sample at each turn
	const uint LoopLength = Loop.m_End - Loop.m_Start;
	const uint Period = Loop.m_Mode == FModuleWaveform::LLoopMode::BIDIRECTIONAL ? LoopLength * 2 : LoopLength;
	const uint Offset = (i - Loop.m_Start) % Period;

	return Offset < LoopLength ? Loop.m_Start + Offset : Loop.m_End - 1 - (Offset - LoopLength);
}

// ----------------------------------------------------------------
// Function:	FModVoiceTestIsMirrored
// Description:	Returns true if an index on a loop played unrolled is on a mirrored pass of a ping-pong loop
// ----------------------------------------------------------------
static bool FModVoiceTestIsMirrored(const FModVoiceTestLoopPoints& Loop, const uint i)
{
	const uint LoopLength = Loop.m_End - Loop.m_Start;

	return Loop.m_Mode == FModuleWaveform::LLoopMode::BIDIRECTIONAL && i >= Loop.m_End && (i - Loop.m_Start) % (LoopLength * 2) >= LoopLength;
}

// ----------------------------------------------------------------
// Function:	FModVoiceTestUnrollReleased
// Description:	Returns the waveform index of an index played unrolled after a sustain loop is released at another index
// ----------------------------------------------------------------
static uint FModVoiceTestUnrollReleased(const FModVoiceTestLoopPoints& SustainLoop, const FModVoiceTestLoopPoints& Loop, const uint iRelease, const uint i)
{
	// The voice keeps its position and a mirrored pass plays on in reverse on a ping-pong loop
	const uint iSample = FModVoiceTestUnroll(SustainLoop, iRelease);
	const bool bReverse = FModVoiceTestIsMirrored(SustainLoop, iRelease) && Loop.m_Mode == FModuleWaveform::LLoopMode::BIDIRECTIONAL;
	const uint iLoopRelease = bReverse ? Loop.m_End * 2 - 1 - iSample : iSample;

	return FModVoiceTestUnroll(Loop, iLoopRelease + i - iRelease);
}

// ----------------------------------------------------------------
// Function:	FModVoiceTestStart
// Description:	Start one voice playing a waveform in a new mixer
// ----------------------------------------------------------------
static FUniquePtr<FVoiceGroup<FModuleVoice>> FModVoiceTestStart(FAudioMixer& rMixer, const FModuleWaveform& Waveform, uint SampleRate, bool bInterpolation)
{
	rMixer.Initialize(2, F_MOD_VOICE_TEST_MIX_RATE);

	FUniquePtr<FVoiceGroup<FModuleVoice>> Voices = rMixer.GetMasterSubmixVoice().CreateVoices<FModuleVoice>(1);
	FModuleVoice& rVoice = Voices->GetVoice(0);
	rVoice.SetInterpolation(bInterpolation);
	rVoice.SetVolume(1.0f, 1.0f);
	rVoice.SetWaveform(&Waveform);
	rVoice.SetSampleRate(SampleRate);
	rVoice.Start(0);

	return Voices;
}

// ----------------------------------------------------------------
// Function:	FModVoiceTestMix
// Description:	Returns true if two mixers mix the same frames
// ----------------------------------------------------------------
static bool FModVoiceTestMix(FAudioMixer& rMixerA, FAudioMixer& rMixerB, uint nFrames)
{
	while (nFrames > 0)
	{
		const uint nBufferFrames = FMin(nFrames, F_MOD_VOICE_TEST_FRAMES);
		alignas(16) float32 aBufferA[F_MOD_VOICE_TEST_FRAMES * 2];
		alignas(16) float32 aBufferB[F_MOD_VOICE_TEST_FRAMES * 2];
		rMixerA.Mix(aBufferA, nBufferFrames, true);
		rMixerB.Mix(aBufferB, nBufferFrames, true);

		for (uint i = 0; i < nBufferFrames * 2; i++)
		{
			if (aBufferA[i] != aBufferB[i])
				return false;
		}

		nFrames -= nBufferFrames;
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	FModVoiceTestLoop
// Description:	Returns true if a looped voice mixes the same frames as a voice playing the loop unrolled
// ----------------------------------------------------------------
static bool FModVoiceTestLoop(FModuleWaveform::LLoopMode LoopMode, uint LoopStart, uint LoopEnd, uint SampleRate, bool bInterpolation)
{
	int16 aPCM[F_MOD_VOICE_TEST_SAMPLES];
	FModVoiceTestCreatePCM(aPCM);

	FModuleWaveform Looped;
	Looped.Allocate(aPCM, F_MOD_VOICE_TEST_SAMPLES);
	Looped.Create(LoopMode, LoopStart, LoopEnd);

	// Unroll the loop past the last mixed frame
	const FModVoiceTestLoopPoints Loop = { LoopMode, LoopStart, LoopEnd };
	const uint nFrames = F_MOD_VOICE_TEST_FRAMES * F_MOD_VOICE_TEST_BUFFERS;
	const uint nUnrolled = uint(uint64(SampleRate) * nFrames / F_MOD_VOICE_TEST_MIX_RATE) + 8;
	FArray<int16> UnrolledPCM;
	UnrolledPCM.SetNum(nUnrolled);
	for (uint i = 0; i < nUnrolled; i++)
		UnrolledPCM[i] = aPCM[FModVoiceTestUnroll(Loop, i)];

	FModuleWaveform Unrolled;
	Unrolled.Allocate(UnrolledPCM.GetPtr(), nUnrolled);
	Unrolled.Create(FModuleWaveform::LLoopMode::NONE, 0, 0);

	FAudioMixer LoopedMixer;
	FAudioMixer UnrolledMixer;
	FUniquePtr<FVoiceGroup<FModuleVoice>> LoopedVoices = FModVoiceTestStart(LoopedMixer, Looped, SampleRate, bInterpolation);
	FUniquePtr<FVoiceGroup<FModuleVoice>> UnrolledVoices = FModVoiceTestStart(UnrolledMixer, Unrolled, SampleRate, bInterpolation);

	if (!FModVoiceTestMix(LoopedMixer, UnrolledMixer, nFrames))
		return false;

	return LoopedVoices->GetVoice(0).IsPlaying() && UnrolledVoices->GetVoice(0).IsPlaying();
}

// ----------------------------------------------------------------
// Function:	FModVoiceTestSustainLoop
// Description:	Returns true if a voice released from its sustain loop mixes the same frames as a voice playing both loops unrolled
// ----------------------------------------------------------------
static bool FModVoiceTestSustainLoop(const FModVoiceTestLoopPoints& SustainLoop, const FModVoiceTestLoopPoints& Loop, uint SampleRate, bool bReverse, bool bStopped, bool bInterpolation)
{
	int16 aPCM[F_MOD_VOICE_TEST_SAMPLES];
	FModVoiceTestCreatePCM(aPCM);

	FModuleWaveform Sustained;
	Sustained.Allocate(aPCM, F_MOD_VOICE_TEST_SAMPLES);
	Sustained.Create(Loop.m_Mode, Loop.m_Start, Loop.m_End, SustainLoop.m_Mode, SustainLoop.m_Start, SustainLoop.m_End);

	// Step of the voices per frame as the mixer computes it
	const uint64 Speed = uint64(SampleRate) * ((uint64(1) << (F_AUDIO_MIXER_FRACTION_BITS + F_AUDIO_MIXER_SAMPLE_RATE_RCP_BITS)) / F_MOD_VOICE_TEST_MIX_RATE) >> F_AUDIO_MIXER_SAMPLE_RATE_RCP_BITS;
	const uint nFrames = F_MOD_VOICE_TEST_FRAMES * F_MOD_VOICE_TEST_BUFFERS;

	// Release after the first buffer on the requested pass at a position where both loops read the same taps
	uint nReleaseFrames = F_MOD_VOICE_TEST_FRAMES;
	uint iRelease = 0;
	for (;; nReleaseFrames++)
	{
		if (nReleaseFrames >= nFrames)
			return false;

		iRelease = uint(nReleaseFrames * Speed >> F_AUDIO_MIXER_FRACTION_BITS);
		if (FModVoiceTestIsMirrored(SustainLoop, iRelease) != bReverse)
			continue;

		// A voice that has looped reads the taps before the loop start from the loop end, which the unrolled voice does not
		const uint iSample = FModVoiceTestUnroll(SustainLoop, iRelease);
		if (Loop.m_Mode != FModuleWaveform::LLoopMode::NONE && iSample >= Loop.m_Start && iSample < Loop.m_Start + 3)
			continue;

		bool bSameTaps = true;
		for (uint i = iRelease - 3; i <= iRelease + 3; i++)
			bSameTaps = bSameTaps && FModVoiceTestUnroll(SustainLoop, i) == FModVoiceTestUnrollReleased(SustainLoop, Loop, iRelease, i);

		if (bSameTaps)
			break;
	}

	// Unroll both loops past the last mixed frame or to where the voice ends without a loop
	uint nUnrolled = uint(nFrames * Speed >> F_AUDIO_MIXER_FRACTION_BITS) + 8;
	if (Loop.m_Mode == FModuleWaveform::LLoopMode::NONE)
		nUnrolled = iRelease + F_MOD_VOICE_TEST_SAMPLES - FModVoiceTestUnroll(SustainLoop, iRelease);

	FArray<int16> UnrolledPCM;
	UnrolledPCM.SetNum(nUnrolled);
	for (uint i = 0; i < nUnrolled; i++)
		UnrolledPCM[i] = aPCM[i < iRelease ? FModVoiceTestUnroll(SustainLoop, i) : FModVoiceTestUnrollReleased(SustainLoop, Loop, iRelease, i)];

	FModuleWaveform Unrolled;
	Unrolled.Allocate(UnrolledPCM.GetPtr(), nUnrolled);
	Unrolled.Create(FModuleWaveform::LLoopMode::NONE, 0, 0);

	FAudioMixer SustainedMixer;
	FAudioMixer UnrolledMixer;
	FUniquePtr<FVoiceGroup<FModuleVoice>> SustainedVoices = FModVoiceTestStart(SustainedMixer, Sustained, SampleRate, bInterpolation);
	FUniquePtr<FVoiceGroup<FModuleVoice>> UnrolledVoices = FModVoiceTestStart(UnrolledMixer, Unrolled, SampleRate, bInterpolation);
	FModuleVoice& rSustainedVoice = SustainedVoices->GetVoice(0);

	if (!FModVoiceTestMix(SustainedMixer, UnrolledMixer, nReleaseFrames))
		return false;

	// A stopped voice resumes on the released loop
	if (bStopped)
	{
		rSustainedVoice.Stop();
		rSustainedVoice.ReleaseSustainLoop();
		rSustainedVoice.Resume();
	}
	else
		rSustainedVoice.ReleaseSustainLoop();

	if (!FModVoiceTestMix(SustainedMixer, UnrolledMixer, nFrames - nReleaseFrames))
		return false;

	return rSustainedVoice.IsPlaying() == UnrolledVoices->GetVoice(0).IsPlaying();
}

// ----------------------------------------------------------------
// Function:	FModVoiceTestSustainLoopStart
// Description:	Returns true if a voice plays its sustain loop as a normal loop, also when it starts again after a release
// ----------------------------------------------------------------
static bool FModVoiceTestSustainLoopStart(const FModVoiceTestLoopPoints& SustainLoop, const FModVoiceTestLoopPoints& Loop, uint SampleRate, bool bInterpolation)
{
	int16 aPCM[F_MOD_VOICE_TEST_SAMPLES];
	FModVoiceTestCreatePCM(aPCM);

	FModuleWaveform Sustained;
	Sustained.Allocate(aPCM, F_MOD_VOICE_TEST_SAMPLES);
	Sustained.Create(Loop.m_Mode, Loop.m_Start, Loop.m_End, SustainLoop.m_Mode, SustainLoop.m_Start, SustainLoop.m_End);

	FModuleWaveform Looped;
	Looped.Allocate(aPCM, F_MOD_VOICE_TEST_SAMPLES);
	Looped.Create(SustainLoop.m_Mode, SustainLoop.m_Start, SustainLoop.m_End);

	FAudioMixer SustainedMixer;
	FAudioMixer LoopedMixer;
	FUniquePtr<FVoiceGroup<FModuleVoice>> SustainedVoices = FModVoiceTestStart(SustainedMixer, Sustained, SampleRate, bInterpolation);
	FUniquePtr<FVoiceGroup<FModuleVoice>> LoopedVoices = FModVoiceTestStart(LoopedMixer, Looped, SampleRate, bInterpolation);

	if (!FModVoiceTestMix(SustainedMixer, LoopedMixer, F_MOD_VOICE_TEST_FRAMES))
		return false;

	SustainedVoices->GetVoice(0).ReleaseSustainLoop();
	SustainedVoices->GetVoice(0).Start(0);
	LoopedVoices->GetVoice(0).Start(0);

	if (!FModVoiceTestMix(SustainedMixer, LoopedMixer, F_MOD_VOICE_TEST_FRAMES * (F_MOD_VOICE_TEST_BUFFERS - 1)))
		return false;

	return SustainedVoices->GetVoice(0).IsPlaying() && LoopedVoices->GetVoice(0).IsPlaying();
}

// ----------------------------------------------------------------
// Function:	FModVoiceTestStereo
// Description:	Returns true if a stereo voice with an inverted right channel mixes a mono voice on the left and its inverse on the right or silence when downmixed
// ----------------------------------------------------------------
static bool FModVoiceTestStereo(FModuleWaveform::LLoopMode LoopMode, uint LoopStart, uint LoopEnd, uint SampleRate, bool bInterpolation, bool bDownmix)
{
	// Keep the samples above -32768 so every sample can be inverted
	int16 aPCM[F_MOD_VOICE_TEST_SAMPLES];
	int16 aInvertedPCM[F_MOD_VOICE_TEST_SAMPLES];
	FModVoiceTestCreatePCM(aPCM);
	for (uint i = 0; i < F_MOD_VOICE_TEST_SAMPLES; i++)
	{
		aPCM[i] = FMax(aPCM[i], int16(-32767));
		aInvertedPCM[i] = int16(-aPCM[i]);
	}

	FModuleWaveform Mono;
	Mono.Allocate(aPCM, F_MOD_VOICE_TEST_SAMPLES);
	Mono.Create(LoopMode, LoopStart, LoopEnd);

	FModuleWaveform Stereo;
	Stereo.AllocateStereo(aPCM, aInvertedPCM, F_MOD_VOICE_TEST_SAMPLES);
	Stereo.Create(LoopMode, LoopStart, LoopEnd);

	if (Mono.IsStereo() || !Stereo.IsStereo())
		return false;

	FAudioMixer MonoMixer;
	FAudioMixer StereoMixer;
	FUniquePtr<FVoiceGroup<FModuleVoice>> MonoVoices = FModVoiceTestStart(MonoMixer, Mono, SampleRate, bInterpolation);
	FUniquePtr<FVoiceGroup<FModuleVoice>> StereoVoices = FModVoiceTestStart(StereoMixer, Stereo, SampleRate, bInterpolation);
	StereoVoices->GetVoice(0).SetDownmix(bDownmix);

	bool bAudible = false;
	for (uint iBuffer = 0; iBuffer < F_MOD_VOICE_TEST_BUFFERS; iBuffer++)
	{
		alignas(16) float32 aMonoBuffer[F_MOD_VOICE_TEST_FRAMES * 2];
		alignas(16) float32 aStereoBuffer[F_MOD_VOICE_TEST_FRAMES * 2];
		MonoMixer.Mix(aMonoBuffer, F_MOD_VOICE_TEST_FRAMES, true);
		StereoMixer.Mix(aStereoBuffer, F_MOD_VOICE_TEST_FRAMES, true);

		for (uint i = 0; i < F_MOD_VOICE_TEST_FRAMES; i++)
		{
			const float32 Left = bDownmix ? 0.0f : aMonoBuffer[i * 2];
			const float32 Right = bDownmix ? 0.0f : -aMonoBuffer[i * 2 + 1];
			if (aStereoBuffer[i * 2] != Left || aStereoBuffer[i * 2 + 1] != Right)
				return false;

			bAudible = bAudible || aMonoBuffer[i * 2] != 0.0f;
		}
	}

	return bAudible;
}

// ----------------------------------------------------------------
// Function:	FUnitTest_ModVoiceLoop
// Description:	Test that looped voices read the interpolation taps past the loop points from inside the loop
// ----------------------------------------------------------------
static int FUnitTest_ModVoiceLoop()
{
	struct LCase
	{
		uint m_LoopStart;
		uint m_LoopEnd;
		uint m_SampleRate;
	};

	// Odd sample rates keep most positions between samples and the last cases step past the whole loop
	// Last two rates step over 128 and 256 samples per frame, past 32 bits of the step and 64 bits of the rate product
	const LCase aCases[] =
	{
		{ 20, 50, 12345 },
		{ 20, 50, 100003 },
		{ 0, 16, 30011 },
		{ 8, F_MOD_VOICE_TEST_SAMPLES, 23456 },
		{ 10, 12, 158401 },
		{ 10, 11, 70001 },
		{ 20, 50, 7000003 },
		{ 20, 50, 18000017 },
	};

	for (const LCase& Case : aCases)
	{
		for (const bool bInterpolation : { true, false })
		{
			if (!FModVoiceTestLoop(FModuleWaveform::LLoopMode::FORWARD, Case.m_LoopStart, Case.m_LoopEnd, Case.m_SampleRate, bInterpolation))
				return __LINE__;
			if (!FModVoiceTestLoop(FModuleWaveform::LLoopMode::BIDIRECTIONAL, Case.m_LoopStart, Case.m_LoopEnd, Case.m_SampleRate, bInterpolation))
				return __LINE__;
		}
	}

	return 0;
}
F_UNITTEST_REGISTER("ModVoice", "Loop", FUnitTest_ModVoiceLoop);

// ----------------------------------------------------------------
// Function:	FUnitTest_ModVoiceSustainLoop
// Description:	Test that voices play the sustain loop until it is released and then the normal loop from the same position
// ----------------------------------------------------------------
static int FUnitTest_ModVoiceSustainLoop()
{
	struct LCase
	{
		FModVoiceTestLoopPoints m_SustainLoop;
		FModVoiceTestLoopPoints m_Loop;
		bool m_bReverse;
	};

	// The sustain loop is released inside a longer loop, before a loop and without a loop
	// A mirrored pass is only released to a ping-pong loop because it steps forwards from a mirrored fraction on other loops, which no unrolled voice does
	const LCase aCases[] =
	{
		{ { FModuleWaveform::LLoopMode::FORWARD, 20, 30 }, { FModuleWaveform::LLoopMode::FORWARD, 10, 50 }, false },
		{ { FModuleWaveform::LLoopMode::FORWARD, 20, 30 }, { FModuleWaveform::LLoopMode::FORWARD, 40, 60 }, false },
		{ { FModuleWaveform::LLoopMode::FORWARD, 20, 30 }, { FModuleWaveform::LLoopMode::BIDIRECTIONAL, 40, 60 }, false },
		{ { FModuleWaveform::LLoopMode::FORWARD, 20, 30 }, { FModuleWaveform::LLoopMode::NONE, 0, 0 }, false },
		{ { FModuleWaveform::LLoopMode::BIDIRECTIONAL, 20, 30 }, { FModuleWaveform::LLoopMode::FORWARD, 10, 50 }, false },
		{ { FModuleWaveform::LLoopMode::BIDIRECTIONAL, 20, 30 }, { FModuleWaveform::LLoopMode::NONE, 0, 0 }, false },
		{ { FModuleWaveform::LLoopMode::BIDIRECTIONAL, 20, 30 }, { FModuleWaveform::LLoopMode::BIDIRECTIONAL, 10, 50 }, false },
		{ { FModuleWaveform::LLoopMode::BIDIRECTIONAL, 20, 30 }, { FModuleWaveform::LLoopMode::BIDIRECTIONAL, 10, 50 }, true },
	};

	for (const LCase& Case : aCases)
	{
		for (const uint SampleRate : { 12345u, 30011u, 70001u })
		{
			for (const bool bInterpolation : { true, false })
			{
				if (!FModVoiceTestSustainLoop(Case.m_SustainLoop, Case.m_Loop, SampleRate, Case.m_bReverse, false, bInterpolation))
					return __LINE__;
				if (!FModVoiceTestSustainLoop(Case.m_SustainLoop, Case.m_Loop, SampleRate, Case.m_bReverse, true, bInterpolation))
					return __LINE__;
				if (!FModVoiceTestSustainLoopStart(Case.m_SustainLoop, Case.m_Loop, SampleRate, bInterpolation))
					return __LINE__;
			}
		}
	}

	return 0;
}
F_UNITTEST_REGISTER("ModVoice", "SustainLoop", FUnitTest_ModVoiceSustainLoop);

// ----------------------------------------------------------------
// Function:	FUnitTest_ModVoiceStereo
// Description:	Test that stereo voices play the left and right channels on their own sides and the average of both when downmixed
// ----------------------------------------------------------------
static int FUnitTest_ModVoiceStereo()
{
	for (const bool bInterpolation : { true, false })
	{
		for (const bool bDownmix : { false, true })
		{
			if (!FModVoiceTestStereo(FModuleWaveform::LLoopMode::NONE, 0, 0, 12345, bInterpolation, bDownmix))
				return __LINE__;
			if (!FModVoiceTestStereo(FModuleWaveform::LLoopMode::FORWARD, 20, 50, 30011, bInterpolation, bDownmix))
				return __LINE__;
			if (!FModVoiceTestStereo(FModuleWaveform::LLoopMode::BIDIRECTIONAL, 20, 50, 70001, bInterpolation, bDownmix))
				return __LINE__;
		}
	}

	return 0;
}
F_UNITTEST_REGISTER("ModVoice", "Stereo", FUnitTest_ModVoiceStereo);
