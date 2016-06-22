// ----------------------------------------------------------------
// File: mod_audioplayer.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/concurrency/mutex.h>
#include <framework/audio/mixer/voicegroup.h>
#include <framework/audio/mixer/mixer.h>
#include "mod_replayer.h"

class FSubmixVoice;
class FModuleSong;
class FAudioDriver;

// ----------------------------------------------------------------
// Class:		FModuleAudioReplayer
// Description: N/A
// ----------------------------------------------------------------
class FModuleAudioReplayer : public FMusicCallback
{
	struct LChannelInfo
	{
		LChannelInfo()
			: m_pVoice(nullptr)
			, m_iVoice(0)
			, m_Volume(-1)
			, m_Panning(-1)
			, m_SampleRate(-1)
			, m_iInstrument(-1)
			, m_iSample(-1)
		{ }

		FVoice* m_pVoice;
		int m_iVoice;
		int m_Volume;
		int m_Panning;
		int m_SampleRate;
		int m_iInstrument;
		int m_iSample;
	};

public:
	FModuleAudioReplayer(FAudioDriver*);
	~FModuleAudioReplayer();

	// Play module
	bool Play(const FModuleSong*, int Flags, FSubmixVoice& rSend);
	// Stop module
	void Stop();

	// Lock mutex before accessing voice data
	void Lock() { m_Mutex.Lock(); }
	// Unlock mutex after locking
	void Unlock() { m_Mutex.Unlock(); }

	// Returns true if module is playing
	bool IsPlaying() const { return m_bPlaying; }
	// Returns the voice for the specified channel. Remember to lock beforehand
	const FVoice& GetVoice(int i) const;
	// TEMP
	const FMODFlow* GetFlow() const;

	// Override from FMusic
	virtual int	GetTempo() const override;
	// Override from FMusic
	virtual void RenderTick() override;

private:
	FArrayPOD<LChannelInfo> m_ChannelInfos;
	FModuleReplayer m_Replayer;
	FAudioDriver* m_pAudioDrv;
	FVoiceGroup m_VoiceGroup;
	FMutex m_Mutex;
	bool m_bPlaying;
};
