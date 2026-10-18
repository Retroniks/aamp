// ----------------------------------------------------------------
// File: songfilerenderer.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/container/hashset.h>
#include <framework/base/io/filestream.h>
#include <framework/audio/base/audiodrv.h>
#include <framework/audio/base/audioutil.h>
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
ASongFileRenderer::ASongFileRenderer(const int SampleRate, const FWavSampleFormat SampleFormat, const bool bMono, const bool bInterpolation, const bool bNormalize, const float32 TargetLUFS, const float32 LimiterCeilingDB)
	: m_TargetLUFS(TargetLUFS)
	, m_LimiterCeilingDB(LimiterCeilingDB)
	, m_SampleRate(uint(SampleRate))
	, m_SampleFormat(SampleFormat)
	, m_bMono(bMono)
	, m_bInterpolation(bInterpolation)
	, m_bNormalize(bNormalize)
{
	F_ASSERT_MSG(SampleRate >= AAMP_RENDER_SAMPLE_RATE_MIN && SampleRate <= AAMP_RENDER_SAMPLE_RATE_MAX, "Render sample rate out of range");
	F_ASSERT_MSG(LimiterCeilingDB >= AAMP_RENDER_CEILING_DB_MIN && LimiterCeilingDB <= AAMP_RENDER_CEILING_DB_MAX, "Render limiter ceiling out of range");
}

// ----------------------------------------------------------------
// Function:	Render
// Description:	N/A
// ----------------------------------------------------------------
bool ASongFileRenderer::Render(const FModuleSong& Song, const FPath& Filename)
{
	return RenderSection(Song, {}, -1, Filename);
}

// ----------------------------------------------------------------
// Function:	RenderStems
// Description:	N/A
// ----------------------------------------------------------------
bool ASongFileRenderer::RenderStems(const FModuleSong& Song, const FPath& Filename)
{
	return RenderSectionStems(Song, {}, -1, Filename);
}

// ----------------------------------------------------------------
// Function:	RenderSections
// Description:	A song with one section keeps the filename of a song that is not split
// ----------------------------------------------------------------
bool ASongFileRenderer::RenderSections(const FModuleSong& Song, const bool bStems, const FPath& Filename)
{
	FModuleSections Sections;
	Sections.Build(&Song);

	m_nSections = FMax(Sections.GetNum(), 1);

	if (Sections.GetNum() <= 1)
		return bStems ? RenderStems(Song, Filename) : Render(Song, Filename);

	// The filename of stems is already in a directory of its own
	const FString Name = Filename.GetFilenameWithoutExtension();
	const FPath Directory = bStems ? Filename.GetDirectories() : Filename.GetDirectories() + FPath::ConstructDirectory(Name);
	if (!Directory.CreateDirectoriesOnDisk())
		return false;

	for (int iSection = 0; iSection < Sections.GetNum(); iSection++)
	{
		const FPath SectionFilename = Directory + FPath::ConstructFilename(FStringFormat("%s - Section %02i.wav", Name.GetPtr(), iSection + 1));
		const bool bRendered = bStems ? RenderSectionStems(Song, Sections, iSection, SectionFilename) : RenderSection(Song, Sections, iSection, SectionFilename);
		if (!bRendered)
			return false;
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	MakeOutputFilenames
// Description:	N/A
// ----------------------------------------------------------------
FArray<FPath> ASongFileRenderer::MakeOutputFilenames(const FPath& OutputDirectory, const FArray<FPath>& Songs, const bool bStems)
{
	FArray<FPath> Filenames;
	FHashSet<FString> UsedNames;

	for (const FPath& Song : Songs)
	{
		const FPath SongName = Song.GetFilename();

		// File systems on Windows ignore the case, so names that differ by case collide too
		FString Name = SongName;
		for (int iNumber = 2; !UsedNames.Insert(Name.GetLowerCase()); iNumber++)
			Name = FStringFormat("%s (%i)", SongName.GetPtr(), iNumber);

		const FPath Directory = bStems ? OutputDirectory + FPath::ConstructDirectory(Name) : OutputDirectory;
		Filenames.PushBack(Directory + FPath::ConstructFilename(FStringFormat("%s.wav", Name.GetPtr())));
	}

	return Filenames;
}

// ----------------------------------------------------------------
// Function:	IsRendered
// Description:	Stems and the sections of a song with more than one are in a directory of their own, which exists once the song has been rendered
// ----------------------------------------------------------------
bool ASongFileRenderer::IsRendered(const FPath& Filename, const bool bStems, const bool bSections)
{
	if (bStems)
		return FFileSystem::DirectoryExists(Filename.GetDirectories());
	if (FFileSystem::FileExists(Filename))
		return true;

	return bSections && FFileSystem::DirectoryExists(Filename.GetDirectories() + FPath::ConstructDirectory(Filename.GetFilenameWithoutExtension()));
}

// ----------------------------------------------------------------
// Function:	RenderSection
// Description:	N/A
// ----------------------------------------------------------------
bool ASongFileRenderer::RenderSection(const FModuleSong& Song, const FModuleSections& Sections, const int iSection, const FPath& Filename)
{
	float32 GainDB = 0.0f;

	if (m_bNormalize)
	{
		// The limiter makes the loudness non-linear in the gain, so the gain is found by measuring until the target is reached
		if (!RenderPass(Song, Sections, iSection, GainDB, -1, nullptr))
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

				if (!RenderPass(Song, Sections, iSection, NewGainDB, -1, nullptr))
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

	return RenderFile(Song, Sections, iSection, GainDB, -1, Filename);
}

// ----------------------------------------------------------------
// Function:	RenderSectionStems
// Description:	N/A
// ----------------------------------------------------------------
bool ASongFileRenderer::RenderSectionStems(const FModuleSong& Song, const FModuleSections& Sections, const int iSection, const FPath& Filename)
{
	const FPath Directory = Filename.GetDirectories();
	if (!Directory.CreateDirectoriesOnDisk())
		return false;

	const FString Name = Filename.GetFilenameWithoutExtension();

	for (int iChannel = 0; iChannel < Song.GetNumChannels(); iChannel++)
	{
		const FPath StemFilename = Directory + FPath::ConstructFilename(FStringFormat("%s - %02i.wav", Name.GetPtr(), iChannel + 1));
		if (!RenderFile(Song, Sections, iSection, 0.0f, iChannel, StemFilename))
			return false;

		// Delete silent stems
		if (m_Peak == 0.0f)
			FFileSystem::DeleteFile(StemFilename);
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	RenderFile
// Description:	N/A
// ----------------------------------------------------------------
bool ASongFileRenderer::RenderFile(const FModuleSong& Song, const FModuleSections& Sections, const int iSection, const float32 GainDB, const int iSoloChannel, const FPath& Filename)
{
	const FPath TempFilename = FPath::ConstructFilename(FStringFormat("%s.tmp", Filename.GetPtr()));

	FFileWriter File;
	if (!File.Open(TempFilename))
		return false;

	bool bSucceeded = false;

	FWavWriter WavWriter;
	if (WavWriter.Open(File, AAMP_RENDER_CHANNELS, m_SampleRate, m_SampleFormat))
	{
		const bool bRenderPassSucceeded = RenderPass(Song, Sections, iSection, GainDB, iSoloChannel, &WavWriter);
		bSucceeded = WavWriter.Close() && bRenderPassSucceeded;
	}

	File.Close();

	if (bSucceeded && FFileSystem::RenameFile(TempFilename, Filename))
		return true;

	FFileSystem::DeleteFile(TempFilename);

	return false;
}

// ----------------------------------------------------------------
// Function:	RenderPass
// Description:	N/A
// ----------------------------------------------------------------
bool ASongFileRenderer::RenderPass(const FModuleSong& Song, const FModuleSections& Sections, const int iSection, const float32 GainDB, const int iSoloChannel, FWavWriter* pWavWriter)
{
	m_nFrames = 0;
	m_Peak = 0.0f;
	m_PeakDB = FAudioUtil::SILENCE_DB;
	m_IntegratedLUFS = FNumericLimits<float32>::GetNegInf();

	// Create mixer
	FAudioMixer Mixer;
	Mixer.Initialize(AAMP_RENDER_CHANNELS, m_SampleRate);

	// Create mixer DSP
	FArray<FSharedPtr<FMixerDSP>> DSPs;
	const FSharedPtr<FMixerDSP_LoudnessMeter> LoudnessMeter = Mixer.CreateDSP<FMixerDSP_LoudnessMeter>();
	if (iSoloChannel == -1)
		DSPs.PushBack(Mixer.CreateDSP<FMixerDSP_Limiter>(m_LimiterCeilingDB, AAMP_LIMITER_RELEASE_TIME));
	DSPs.PushBack(LoudnessMeter);
	Mixer.GetMasterSubmixVoice().SetDSP(Mixer.CreateDSP<FMixerDSP_Chain>(DSPs));

	// Create module player
	FModuleAudioPlayer Player(Mixer.GetMasterSubmixVoice());
	Player.SetLoopMode(FModuleLoopMode::NEVER);
	Player.SetVolumeDB(AAMP_HEADROOM_MODULE_DB + GainDB);
	Player.SetMono(m_bMono);
	Player.SetInterpolation(m_bInterpolation);

	const bool bPlaying = iSection == -1 ? Player.Play(&Song) : Player.PlaySection(&Song, Sections, iSection);
	if (!bPlaying)
		return false;

	// Mute channels if soloing
	if (iSoloChannel != -1)
	{
		for (int iChannel = 0; iChannel < Player.GetNumChannels(); iChannel++)
			Player.SetChannelMute(iChannel, iChannel != iSoloChannel);
	}

	// The last block is written whole, so the song is followed by up to one block of silence
	alignas(16) float32 aBuffer[AAMP_RENDER_BLOCK_FRAMES * AAMP_RENDER_CHANNELS];

	while (Player.IsPlaying())
	{
		if (IsCancelled())
			return false;

		Mixer.Mix(aBuffer, AAMP_RENDER_BLOCK_FRAMES, true);

		if (pWavWriter != nullptr && !pWavWriter->Write(aBuffer, AAMP_RENDER_BLOCK_FRAMES))
			return false;

		for (const float32 Sample : aBuffer)
			m_Peak = FMax(m_Peak, FMath::Abs(Sample));

		m_nFrames += AAMP_RENDER_BLOCK_FRAMES;
	}

	m_IntegratedLUFS = LoudnessMeter->GetIntegrated();
	m_PeakDB = FAudioUtil::ConvertLinear2dB(m_Peak);

	return true;
}
