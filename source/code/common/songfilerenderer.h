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
inline constexpr int A_RENDER_SAMPLE_RATE_MIN = 8000;
inline constexpr int A_RENDER_SAMPLE_RATE_MAX = 192000;
inline constexpr int A_RENDER_SAMPLE_RATE_DEFAULT = 48000;
inline constexpr float32 A_RENDER_CEILING_DB_MIN = -6.0f;
inline constexpr float32 A_RENDER_CEILING_DB_MAX = 0.0f;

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

	// Render song to a file until it ends and replace any existing file, a failed render leaves the file untouched
	bool Render(const FModuleSong& Song, const FPath& Filename);
	// Render each channel to a separate file named after the filename with channel number added
	bool RenderStems(const FModuleSong& Song, const FPath& Filename);
	// Render each section of a song with several to a file with section number added, in a directory named after the filename unless it renders stems
	bool RenderSections(const FModuleSong& Song, bool bStems, const FPath& Filename);

	// Make renders fail at next block once flag is set from any thread, flag must outlive the renderer
	void SetCancelFlag(const std::atomic<bool>* pCancel) { m_pCancel = pCancel; }
	// Returns true if the cancel flag is set
	bool IsCancelled() const { return m_pCancel != nullptr && m_pCancel->load(std::memory_order_relaxed); }

	// Returns the mixing sample rate
	uint GetSampleRate() const { return m_SampleRate; }
	// Returns number of frames written by the last render
	uint64 GetNumFrames() const { return m_nFrames; }
	// Returns integrated loudness of the last render in LUFS
	float32 GetIntegratedLUFS() const { return m_IntegratedLUFS; }
	// Returns sample peak of the last render in dBFS, FAudioUtil::SILENCE_DB for silence
	float32 GetPeakDB() const { return m_PeakDB; }
	// Returns number of sections the last RenderSections split song into, 1 when it was not split
	int GetNumSections() const { return m_nSections; }

	// Returns WAV file named after each song with a number added when names collide, in a directory of the same name for stems
	static FArray<FPath> MakeOutputFilenames(const FPath& OutputDirectory, const FArray<FPath>& Songs, bool bStems);
	// Returns true if song with the WAV file from MakeOutputFilenames has been rendered with same stems and sections settings
	static bool IsRendered(const FPath& Filename, bool bStems, bool bSections);

private:
	// Render a section to a file, normalized if enabled, or the whole song if section is -1
	bool RenderSection(const FModuleSong& Song, const FModuleSections& Sections, int iSection, const FPath& Filename);
	// Render each channel of a section to a separate file, or of the whole song if section is -1
	bool RenderSectionStems(const FModuleSong& Song, const FModuleSections& Sections, int iSection, const FPath& Filename);
	// Render a section to a temporary file that replaces the file only when render succeeds
	bool RenderFile(const FModuleSong& Song, const FModuleSections& Sections, int iSection, float32 GainDB, int iSoloChannel, const FPath& Filename);
	// Render a section with a gain in dB into WAV writer, or only measure it without one, and set the results, solo channel -1 plays every channel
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
