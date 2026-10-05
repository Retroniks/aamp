// ----------------------------------------------------------------
// File: songfilerenderer.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/base.h>

class FAudioMixer;
class FModuleAudioPlayer;
class FModuleSong;
class FPath;
class FWriter;

// ----------------------------------------------------------------
// Class:		ASongFileRenderer
// Description:	Renders songs to files in the format of the file extension
// ----------------------------------------------------------------
class ASongFileRenderer
{
	F_DELETE_COPY_MOVE_ASSIGN(ASongFileRenderer);

	// ----------------------------------------------------------------
	// Struct:		LNullEncoder
	// Description:	Encoder that discards the blocks, used to measure a song without writing it
	// ----------------------------------------------------------------
	struct LNullEncoder
	{
		bool Write(const float32*, uint) { return true; }
	};

public:
	// F_AUDIO_DEFAULT_RATE renders at 48000 Hz since there is no device rate
	// A normalizing renderer renders each song at the target integrated loudness in LUFS
	ASongFileRenderer(int SampleRate, bool bMono, bool bInterpolation, bool bNormalize, float32 TargetLUFS);

	// Render the song to a file until the song ends and replace any existing file, a failed render leaves the file untouched
	bool Render(const FModuleSong& Song, const FPath& Filename);

	// Returns the mixing sample rate
	uint GetSampleRate() const { return m_SampleRate; }
	// Returns the number of frames written by the last render
	uint64 GetNumFrames() const { return m_nFrames; }
	// Returns the integrated loudness of the last render in LUFS
	float32 GetIntegratedLUFS() const { return m_IntegratedLUFS; }
	// Returns the sample peak of the last render in dBFS, -inf for silence
	float32 GetPeakDB() const { return m_PeakDB; }

private:
	// Render the song with a gain in dB before the limiter and set the results, only measures the song if the filename is null
	bool RenderPass(const FModuleSong& Song, float32 GainDB, const FPath* pFilename);
	// Mix blocks into the encoder until the song ends, fails if the encoder fails
	template <typename TEncoder>
	bool MixToEncoder(FAudioMixer& rMixer, const FModuleAudioPlayer& Player, TEncoder& rEncoder);
	// Mix the song into a WAV file
	bool EncodeWav(FAudioMixer& rMixer, const FModuleAudioPlayer& Player, FWriter& rWriter);

private:
	uint64 m_nFrames = 0;
	float32 m_Peak = 0.0f;
	float32 m_IntegratedLUFS = 0.0f;
	float32 m_PeakDB = 0.0f;
	float32 m_TargetLUFS;
	uint m_SampleRate;
	bool m_bMono;
	bool m_bInterpolation;
	bool m_bNormalize;
};
