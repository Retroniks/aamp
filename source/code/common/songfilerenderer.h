// ----------------------------------------------------------------
// File: songfilerenderer.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <atomic>
#include <framework/base/base.h>
#include <framework/base/container/array.h>
#include <framework/base/container/path.h>
#include <framework/audio/encoder/wavwriter.h>

class FModuleSong;
class FModuleSections;

// Range of mixing sample rates in Hz that a renderer accepts
inline constexpr int AAMP_RENDER_SAMPLE_RATE_MIN = 8000;
inline constexpr int AAMP_RENDER_SAMPLE_RATE_MAX = 192000;
inline constexpr int AAMP_RENDER_SAMPLE_RATE_DEFAULT = 48000;
inline constexpr float32 AAMP_RENDER_CEILING_DB_MIN = -6.0f;
inline constexpr float32 AAMP_RENDER_CEILING_DB_MAX = 0.0f;

// ----------------------------------------------------------------
// Class:		ASongFileRenderer
// Description:	Renders songs to WAV files
// ----------------------------------------------------------------
class ASongFileRenderer
{
	F_DELETE_COPY_MOVE_ASSIGN(ASongFileRenderer);

public:
	ASongFileRenderer(int SampleRate, FWavSampleFormat SampleFormat, bool bMono, bool bInterpolation, bool bNormalize, float32 TargetLUFS, float32 LimiterCeilingDB);
	~ASongFileRenderer() = default;

	// Render the song to a file until the song ends and replace any existing file, a failed render leaves the file untouched
	bool Render(const FModuleSong& Song, const FPath& Filename);
	// Render each channel of the song to its own file named after the filename with the channel number added
	bool RenderStems(const FModuleSong& Song, const FPath& Filename);
	// Render each section of a song with more than one to its own file named after the filename with the section number added, in the directory named after the filename unless it renders stems
	bool RenderSections(const FModuleSong& Song, bool bStems, const FPath& Filename);

	// Make the renders fail at the next block once the flag is set, the flag can be set from any thread and must outlive the renderer
	void SetCancelFlag(const std::atomic<bool>* pCancel) { m_pCancel = pCancel; }
	// Returns true if the cancel flag is set
	bool IsCancelled() const { return m_pCancel != nullptr && m_pCancel->load(std::memory_order_relaxed); }

	// Returns the mixing sample rate
	uint GetSampleRate() const { return m_SampleRate; }
	// Returns the number of frames written by the last render
	uint64 GetNumFrames() const { return m_nFrames; }
	// Returns the integrated loudness of the last render in LUFS
	float32 GetIntegratedLUFS() const { return m_IntegratedLUFS; }
	// Returns the sample peak of the last render in dBFS, FAudioUtil::SILENCE_DB for silence
	float32 GetPeakDB() const { return m_PeakDB; }
	// Returns the number of sections the last RenderSections split the song into, 1 when it was not split
	int GetNumSections() const { return m_nSections; }

	// Returns the WAV file of each song in the directory named after the filename of the song, with a number added when songs share a name so no two files collide
	static FArray<FPath> MakeOutputFilenames(const FPath& OutputDirectory, const FArray<FPath>& Songs, bool bStems);
	// Returns true if the song with the WAV file from MakeOutputFilenames has been rendered with the same stems and sections settings
	static bool IsRendered(const FPath& Filename, bool bStems, bool bSections);

private:
	// Render a section of the song to a file, normalized if enabled, or the whole song if the section is -1
	bool RenderSection(const FModuleSong& Song, const FModuleSections& Sections, int iSection, const FPath& Filename);
	// Render each channel of a section of the song to its own file, or of the whole song if the section is -1
	bool RenderSectionStems(const FModuleSong& Song, const FModuleSections& Sections, int iSection, const FPath& Filename);
	// Render a section of the song to a temporary file that replaces the file only when the render succeeds
	bool RenderFile(const FModuleSong& Song, const FModuleSections& Sections, int iSection, float32 GainDB, int iSoloChannel, const FPath& Filename);
	// Render a section of the song with a gain in dB into the WAV writer and set the results, only measures the song if the writer is null and only plays the solo channel unless it is -1
	bool RenderPass(const FModuleSong& Song, const FModuleSections& Sections, int iSection, float32 GainDB, int iSoloChannel, FWavWriter* pWavWriter);

private:
	uint64 m_nFrames = 0;
	float32 m_Peak = 0.0f;
	float32 m_IntegratedLUFS = 0.0f;
	float32 m_PeakDB = 0.0f;
	float32 m_TargetLUFS;
	float32 m_LimiterCeilingDB;
	int m_nSections = 1;
	uint m_SampleRate;
	FWavSampleFormat m_SampleFormat;
	bool m_bMono;
	bool m_bInterpolation;
	bool m_bNormalize;
	const std::atomic<bool>* m_pCancel = nullptr;
};
