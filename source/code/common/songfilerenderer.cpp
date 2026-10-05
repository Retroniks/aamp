// ----------------------------------------------------------------
// File: songfilerenderer.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/io/filestream.h>
#include <framework/audio/base/audiodrv.h>
#include <framework/audio/base/mixer/mixer.h>
#include <framework/audio/dsp/dsp_chain.h>
#include <framework/audio/dsp/dsp_limiter.h>
#include <framework/audio/dsp/dsp_loudnessmeter.h>
#include <framework/audio/encoder/wavwriter.h>
#include <framework/audio/mod/mod_audioplayer.h>
#include "common.h"
#include "songfilerenderer.h"

// Rendered files are always stereo
inline constexpr uint AAMP_RENDER_CHANNELS = 2;
// Frames mixed per block, which is also the granularity of the song end
inline constexpr uint AAMP_RENDER_BLOCK_FRAMES = 1024;
// Normalization stops when the integrated loudness is within this many LU of the target
inline constexpr float32 AAMP_NORMALIZE_TOLERANCE_LU = 0.1f;
// Normalization stops when a pass moves the loudness less than this many LU closer to the target, the limiter is saturated
inline constexpr float32 AAMP_NORMALIZE_MIN_PROGRESS_LU = 0.05f;
// Measure passes before the final render
inline constexpr uint AAMP_NORMALIZE_MAX_PASSES = 4;
// Largest gain normalization applies in either direction
inline constexpr float32 AAMP_NORMALIZE_MAX_GAIN_DB = 24.0f;

// ----------------------------------------------------------------
// Function:	ASongFileRenderer
// Description:	N/A
// ----------------------------------------------------------------
ASongFileRenderer::ASongFileRenderer(const int SampleRate, const bool bMono, const bool bInterpolation, const bool bNormalize, const float32 TargetLUFS)
	: m_TargetLUFS(TargetLUFS)
	, m_SampleRate(SampleRate == F_AUDIO_DEFAULT_RATE ? 48000 : uint(SampleRate))
	, m_bMono(bMono)
	, m_bInterpolation(bInterpolation)
	, m_bNormalize(bNormalize)
{
}

// ----------------------------------------------------------------
// Function:	Render
// Description:	N/A
// ----------------------------------------------------------------
bool ASongFileRenderer::Render(const FModuleSong& Song, const FPath& Filename)
{
	float32 GainDB = 0.0f;
	if (m_bNormalize)
	{
		// The limiter makes the loudness non-linear in the gain, so the gain is found by measuring until the target is reached
		if (!RenderPass(Song, GainDB, nullptr))
			return false;

		float32 LUFS = m_IntegratedLUFS;

		// A silent song has no loudness to normalize
		if (LUFS != FNumericLimits<float32>::GetNegInf())
		{
			for (uint iPass = 1; iPass < AAMP_NORMALIZE_MAX_PASSES; iPass++)
			{
				const float32 Error = m_TargetLUFS - LUFS;
				if (FMath::Abs(Error) <= AAMP_NORMALIZE_TOLERANCE_LU)
					break;

				const float32 NewGainDB = FClamp(GainDB + Error, -AAMP_NORMALIZE_MAX_GAIN_DB, AAMP_NORMALIZE_MAX_GAIN_DB);
				if (NewGainDB == GainDB)
					break;

				if (!RenderPass(Song, NewGainDB, nullptr))
					return false;

				// Keep the gain that is closest to the target
				const float32 NewError = m_TargetLUFS - m_IntegratedLUFS;
				if (FMath::Abs(NewError) >= FMath::Abs(Error))
					break;

				GainDB = NewGainDB;
				LUFS = m_IntegratedLUFS;
				if (FMath::Abs(Error) - FMath::Abs(NewError) < AAMP_NORMALIZE_MIN_PROGRESS_LU)
					break;
			}
		}
	}

	return RenderPass(Song, GainDB, &Filename);
}

// ----------------------------------------------------------------
// Function:	RenderPass
// Description:	N/A
// ----------------------------------------------------------------
bool ASongFileRenderer::RenderPass(const FModuleSong& Song, const float32 GainDB, const FPath* pFilename)
{
	const float32 NegInf = FNumericLimits<float32>::GetNegInf();
	m_nFrames = 0;
	m_Peak = 0.0f;
	m_IntegratedLUFS = NegInf;
	m_PeakDB = NegInf;

	// Pick the encoder from the extension before the file is touched
	using LEncodeMethod = bool (ASongFileRenderer::*)(FAudioMixer&, const FModuleAudioPlayer&, FWriter&);
	LEncodeMethod pfnEncode = nullptr;
	if (pFilename != nullptr)
	{
		if (pFilename->GetFileExtension().CompareCaseInsensitive("wav") == 0)
			pfnEncode = &ASongFileRenderer::EncodeWav;

		if (pfnEncode == nullptr)
			return false;
	}

	// Create mixer
	FAudioMixer Mixer;
	Mixer.Initialize(AAMP_RENDER_CHANNELS, m_SampleRate);

	// Create mixer DSP
	const FSharedPtr<FMixerDSP> Limiter = Mixer.CreateDSP<FMixerDSP_Limiter>(AAMP_LIMITER_THRESHOLD, AAMP_LIMITER_RELEASE_TIME);
	const FSharedPtr<FMixerDSP_LoudnessMeter> LoudnessMeter = Mixer.CreateDSP<FMixerDSP_LoudnessMeter>();
	Mixer.GetMasterSubmixVoice().SetDSP(Mixer.CreateDSP<FMixerDSP_Chain>(FArray<FSharedPtr<FMixerDSP>>{Limiter, LoudnessMeter}));

	// Create module player
	FModuleAudioPlayer Player(Mixer.GetMasterSubmixVoice());
	Player.SetVolumeDB(AAMP_HEADROOM_MODULE_DB + GainDB);
	Player.SetMono(m_bMono);
	Player.SetLoopMode(FModuleLoopMode::NEVER);

	if (!Player.Play(&Song))
		return false;

	// Play creates the voices, so interpolation can only be set after it
	Player.SetInterpolation(m_bInterpolation);

	// Render to a temporary file that replaces the file only when the render succeeds
	FPath TempFilename;
	bool bRendered = false;
	if (pFilename == nullptr)
	{
		LNullEncoder NullEncoder;
		bRendered = MixToEncoder(Mixer, Player, NullEncoder);
	}
	else
	{
		TempFilename = FPath::ConstructFilename(FStringFormat("%s.tmp", pFilename->GetPtr()));
		FFileWriter File;
		if (!File.Open(TempFilename))
			return false;

		bRendered = (this->*pfnEncode)(Mixer, Player, File);
		File.Close();
	}

	m_IntegratedLUFS = LoudnessMeter->GetIntegrated();
	if (m_Peak > 0.0f)
		m_PeakDB = 20.0f * FMath::Log10(m_Peak);

	if (pFilename == nullptr)
		return bRendered;

	if (bRendered && FFileSystem::RenameFile(TempFilename, *pFilename))
		return true;

	FFileSystem::DeleteFile(TempFilename);

	return false;
}

// ----------------------------------------------------------------
// Function:	MixToEncoder
// Description:	N/A
// ----------------------------------------------------------------
template <typename TEncoder>
bool ASongFileRenderer::MixToEncoder(FAudioMixer& rMixer, const FModuleAudioPlayer& Player, TEncoder& rEncoder)
{
	// The last block is written whole, so the song is followed by up to one block of silence
	alignas(16) float32 aBuffer[AAMP_RENDER_BLOCK_FRAMES * AAMP_RENDER_CHANNELS];

	while (Player.IsPlaying())
	{
		rMixer.Mix(aBuffer, AAMP_RENDER_BLOCK_FRAMES, true);
		if (!rEncoder.Write(aBuffer, AAMP_RENDER_BLOCK_FRAMES))
			return false;

		for (const float32 Sample : aBuffer)
			m_Peak = FMax(m_Peak, FMath::Abs(Sample));
		m_nFrames += AAMP_RENDER_BLOCK_FRAMES;
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	EncodeWav
// Description:	N/A
// ----------------------------------------------------------------
bool ASongFileRenderer::EncodeWav(FAudioMixer& rMixer, const FModuleAudioPlayer& Player, FWriter& rWriter)
{
	FWavWriter WavWriter;
	if (!WavWriter.Open(rWriter, AAMP_RENDER_CHANNELS, m_SampleRate))
		return false;

	const bool bMixed = MixToEncoder(rMixer, Player, WavWriter);

	return WavWriter.Close() && bMixed;
}
