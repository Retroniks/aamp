// ----------------------------------------------------------------
// File: decodervoice.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/concurrency/atomic.h>
#include "decoder.h"

struct FAudioMixInfo;

// ----------------------------------------------------------------
// Class:		FAudioDecoderVoice
// Description:	N/A
// ----------------------------------------------------------------
class FAudioDecoderVoice
{
public:
	// Start voice at the specified offset
	bool Start(FUniquePtr<FReader> Reader);
	// Stop voice with a short fade out
	bool Stop();
	// Resume a stopped voice
	bool Resume();

	// Returns true if currently playing
	bool IsPlaying() const { return m_bPlaying; }

	// Reset audio
	void Reset(const FAudioMixInfo& MixInfo);
	// Mix audio
	void Mix(const FAudioMixInfo& MixInfo, fp32 OuterVolume);

private:
	FMutex m_Mutex; // TODO: So wasteful that each voice has its own mutex
	FAudioDecoder m_Decoder;

	int m_SampleRate = 0;
	int m_nChannels = 0;

	std::atomic<bool> m_bPlaying = false;
};
