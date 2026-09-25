// ----------------------------------------------------------------
// File: unittest_audiomixer.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/audio/base/audioutil.h>
#include <framework/audio/base/mixer/mixer.h>
#include <framework/audio/base/mixer/submixvoice.h>
#include <framework/audio/base/mixer/voicegroup.h>
#include "unittest.h"

// Odd frame count so the mixer runs both the 16 sample blocks and the scalar tail
inline constexpr uint F_MIXER_TEST_FRAMES = 37;

// ----------------------------------------------------------------
// Class:		FMixerTestVoice
// Description:	Voice that adds a constant value to every sample
// ----------------------------------------------------------------
class FMixerTestVoice
{
public:
	void Reset(const FAudioMixInfo&) { }
	bool IsPlaying() const { return m_Value != 0.0f; }
	void SetValue(float32 Value) { m_Value = Value; }
	void Mix(const FAudioMixInfo& Context, float32 Volume);

private:
	float32 m_Value = 0.0f;
};

// ----------------------------------------------------------------
// Function:	Mix
// Description:	N/A
// ----------------------------------------------------------------
void FMixerTestVoice::Mix(const FAudioMixInfo& Context, float32 Volume)
{
	for (uint32 i = 0; i < Context.m_nSamples; i++)
		Context.m_pBuffer[i] += m_Value * Volume;
}

// ----------------------------------------------------------------
// Class:		FMixerTestGainDSP
// Description:	DSP that multiplies every sample with a gain
// ----------------------------------------------------------------
class FMixerTestGainDSP : public FMixerDSP
{
public:
	FMixerTestGainDSP(float32 Gain) : m_Gain(Gain) { }

	virtual void Reset(const FAudioMixInfo&) override { }
	virtual void Process(const FAudioMixInfo& Context) override;

private:
	float32 m_Gain;
};

// ----------------------------------------------------------------
// Function:	Process
// Description:	N/A
// ----------------------------------------------------------------
void FMixerTestGainDSP::Process(const FAudioMixInfo& Context)
{
	for (uint32 i = 0; i < Context.m_nSamples; i++)
		Context.m_pBuffer[i] *= m_Gain;
}

// ----------------------------------------------------------------
// Class:		FMixerTestMusic
// Description:	Music callback that counts rendered beats
// ----------------------------------------------------------------
class FMixerTestMusic : public FMusicCallback
{
public:
	virtual void RenderBeat(uint64) override { m_nBeats++; }
	int GetNumBeats() const { return m_nBeats; }

private:
	int m_nBeats = 0;
};

// ----------------------------------------------------------------
// Function:	FMixerTestMix
// Description:	Mix one buffer and return true if every sample matches the expected value
// ----------------------------------------------------------------
static bool FMixerTestMix(FAudioMixer& rMixer, float32 Expected)
{
	alignas(16) float32 aBuffer[F_MIXER_TEST_FRAMES * 2];
	rMixer.Mix(aBuffer, F_MIXER_TEST_FRAMES, true);

	for (const float32 Sample : aBuffer)
	{
		if (FMath::Abs(Sample - Expected) > 1e-5f)
			return false;
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	FUnitTest_AudioMixerSubmix
// Description:	Test that submix voices route through their own buffer and add it to the output
// ----------------------------------------------------------------
static int FUnitTest_AudioMixerSubmix()
{
	FAudioMixer Mixer;
	Mixer.Initialize(2, 48000);

	FSubmixVoice& rMaster = Mixer.GetMasterSubmixVoice();
	const float32 Gain = FAudioUtil::ConvertdB2Linear(-6.0f);

	// Test that the master applies post volume and DSP in place
	{
		FUniquePtr<FVoiceGroup<FMixerTestVoice>> Voices = rMaster.CreateVoices<FMixerTestVoice>(1);
		Voices->GetVoice(0).SetValue(0.25f);

		if (!FMixerTestMix(Mixer, 0.25f))
			return __LINE__;

		rMaster.SetPostVolumeDB(-6.0f);
		if (!FMixerTestMix(Mixer, 0.25f * Gain))
			return __LINE__;

		rMaster.SetDSP(Mixer.CreateDSP<FMixerTestGainDSP>(2.0f));
		if (!FMixerTestMix(Mixer, 0.5f * Gain))
			return __LINE__;

		rMaster.SetPostVolumeDB(0.0f);
		rMaster.SetDSP(FSharedPtr<FMixerDSP>());
	}

	// Test that post volume on a child scales only its own voices and keeps the sibling mixed before it
	{
		FUniquePtr<FSubmixVoice> Sibling = rMaster.CreateSubmixVoice();
		FUniquePtr<FSubmixVoice> Child = rMaster.CreateSubmixVoice();
		FUniquePtr<FVoiceGroup<FMixerTestVoice>> MasterVoices = rMaster.CreateVoices<FMixerTestVoice>(1);
		FUniquePtr<FVoiceGroup<FMixerTestVoice>> SiblingVoices = Sibling->CreateVoices<FMixerTestVoice>(1);
		FUniquePtr<FVoiceGroup<FMixerTestVoice>> ChildVoices = Child->CreateVoices<FMixerTestVoice>(1);
		MasterVoices->GetVoice(0).SetValue(0.0625f);
		SiblingVoices->GetVoice(0).SetValue(0.125f);
		ChildVoices->GetVoice(0).SetValue(0.5f);
		Sibling->SetEnabled(true);
		Child->SetEnabled(true);

		if (!FMixerTestMix(Mixer, 0.0625f + 0.125f + 0.5f))
			return __LINE__;

		Child->SetPostVolumeDB(-6.0f);
		if (!FMixerTestMix(Mixer, 0.0625f + 0.125f + 0.5f * Gain))
			return __LINE__;
	}

	// Test that a DSP on a child processes its voices and the result is added to the output
	{
		FUniquePtr<FSubmixVoice> Child = rMaster.CreateSubmixVoice();
		FUniquePtr<FVoiceGroup<FMixerTestVoice>> MasterVoices = rMaster.CreateVoices<FMixerTestVoice>(1);
		FUniquePtr<FVoiceGroup<FMixerTestVoice>> ChildVoices = Child->CreateVoices<FMixerTestVoice>(1);
		MasterVoices->GetVoice(0).SetValue(0.125f);
		ChildVoices->GetVoice(0).SetValue(0.25f);
		Child->SetEnabled(true);
		Child->SetDSP(Mixer.CreateDSP<FMixerTestGainDSP>(2.0f));

		if (!FMixerTestMix(Mixer, 0.125f + 0.25f * 2.0f))
			return __LINE__;

		Child->SetPostVolumeDB(-6.0f);
		if (!FMixerTestMix(Mixer, 0.125f + 0.25f * 2.0f * Gain))
			return __LINE__;
	}

	// Test that a grandchild mixes into the buffer of a child with post volume
	{
		FUniquePtr<FSubmixVoice> Child = rMaster.CreateSubmixVoice();
		FUniquePtr<FSubmixVoice> Grandchild = Child->CreateSubmixVoice();
		FUniquePtr<FVoiceGroup<FMixerTestVoice>> GrandchildVoices = Grandchild->CreateVoices<FMixerTestVoice>(1);
		GrandchildVoices->GetVoice(0).SetValue(0.25f);
		Child->SetEnabled(true);
		Grandchild->SetEnabled(true);
		Child->SetPostVolumeDB(-6.0f);

		if (!FMixerTestMix(Mixer, 0.25f * Gain))
			return __LINE__;
	}

	// Test that a child with a music callback mixes each beat into its own buffer
	{
		FMixerTestMusic Music;
		Music.SetTempo(7500);
		if (Music.GetFramesPerBeat(48000) != 16)
			return __LINE__;

		FUniquePtr<FSubmixVoice> Child = rMaster.CreateSubmixVoice();
		FUniquePtr<FVoiceGroup<FMixerTestVoice>> ChildVoices = Child->CreateVoices<FMixerTestVoice>(1);
		ChildVoices->GetVoice(0).SetValue(0.5f);
		Child->SetEnabled(true);
		Child->SetMusicCallback(&Music);
		Child->SetPostVolumeDB(-6.0f);

		if (!FMixerTestMix(Mixer, 0.5f * Gain))
			return __LINE__;
		if (Music.GetNumBeats() != 3)
			return __LINE__;
	}

	return 0;
}
F_UNITTEST_REGISTER("AudioMixer", "Submix", FUnitTest_AudioMixerSubmix);
