// ----------------------------------------------------------------
// File: mod_audioplayer.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/concurrency/mutex.h>
#include <framework/audio/audiodrv.h>
#include "mod_replayer.h"

class FModuleSong;
class FVoicePool;

// ----------------------------------------------------------------
// Class:		FModuleAudioReplayer
// Description: N/A
// ----------------------------------------------------------------
class FModuleAudioReplayer : public FMusic
{
public:
	FModuleAudioReplayer(FAudioDriver*);
	~FModuleAudioReplayer();

	// Play module
	void Play(const FModuleSong*, int Flags);
	// Stop module
	void Stop();

	// Lock mutex before accessing voice data
	void Lock() { m_Mutex.Lock(); }
	// Unlock mutex after locking
	void Unlock() { m_Mutex.Unlock(); }

	// Returns true if module is playing
	bool IsPlaying() const { return m_bPlaying; }
	// Returns the voice for the specified channel. Remember to lock beforehand
	const FVoice* GetVoice(int i) const;
	// TEMP
	const FMODFlow* GetFlow() const;

	// Override from FMusic
	virtual int	GetBPM() const override;
	// Override from FMusic
	virtual void Tick() override;

private:
	FModuleReplayer m_Replayer;
	FAudioDriver* m_pAudioDrv;
	FVoicePool* m_pVoicePool;
	FMutex m_Mutex;
	bool m_bPlaying;
};
