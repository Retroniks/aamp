// ----------------------------------------------------------------
// File: mod_audioplayer.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/concurrency/mutex.h>
#include <framework/audio/audiodrv.h>
#include "mod_replayer.h"

class FMODSong;
class FVoicePool;

// ----------------------------------------------------------------
// Class:		FModuleAudioPlayer
// Description: N/A
// ----------------------------------------------------------------
class FModuleAudioPlayer : public FMusic
{
public:
	FModuleAudioPlayer(FAudioDriver*);
	~FModuleAudioPlayer();

	// Play module
	void Play(const FMODSong*, int Flags);
	// Stop module
	void Stop();

	// Lock mutex before accessing voice data
	void Lock() { m_Mutex.Lock(); }
	// Unlock mutex after locking
	void Unlock() { m_Mutex.Unlock(); }

	// Returns true if module is playing
	bool IsPlaying() const;
	// Returns the voice for the specified channel. Remember to lock beforehand
	const FVoice* GetVoice(int i) const;
	// TEMP
	const FMODFlow* GetFlow() const;

	// Override from FMusic
	virtual int	GetBPM() const override;
	// Override from FMusic
	virtual void Tick() override;

private:
	FAudioDriver* m_pAudioDrv;
	FMODReplayer m_Player;
	FVoicePool* m_pVoicePool;

	FMutex m_Mutex;
};
