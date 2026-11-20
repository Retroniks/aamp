// ----------------------------------------------------------------
// File: decodervoice.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <atomic>
#include "decoder.h"

struct FAudioMixInfo;

// ----------------------------------------------------------------
// Class:		FAudioDecoderVoice
// Description:	N/A
// ----------------------------------------------------------------
class FAudioDecoderVoice
{
public:
	// Create a voice that decodes on the specified thread pool
	explicit FAudioDecoderVoice(FThreadPool* pThreadPool) : m_pThreadPool(pThreadPool) { }

	// Start voice at the specified offset
	bool Start(FUniquePtr<FReader> Reader);
	// Stop voice with a short fade out
	bool Stop();
	// Resume a stopped voice
	bool Resume();
	// Seek to a normalized position (0 - 1), returns true on success
	bool Seek(float32 NormalizedPosition);

	// Returns the normalized playback position (0 - 1) or 0 if the length is unknown
	float32 GetNormalizedPosition() const;
	// Returns true if currently playing
	bool IsPlaying() const { return m_bPlaying; }

	// Reset audio
	void Reset(const FAudioMixInfo& MixInfo);
	// Mix audio
	void Mix(const FAudioMixInfo& MixInfo, float32 OuterVolume);

private:
	FMutex m_Mutex;
	FAudioDecoder m_Decoder;
	FThreadPool* m_pThreadPool = nullptr;

	int m_SampleRate = 0;
	int m_nChannels = 0;

	std::atomic<bool> m_bPlaying = false;
};
