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
public:
	struct LChannelInfo
	{
		LChannelInfo()
			: m_pVoice(nullptr)
			, m_VolumeL(0.0f)
			, m_VolumeR(0.0f)
			, m_iVoice(0)
			, m_Volume(-1)
			, m_Panning(-1)
			, m_SampleRate(-1)
			, m_iInstrument(-1)
			, m_iSample(-1)
		{ }

		FVoice* m_pVoice;
		fp32 m_VolumeL;
		fp32 m_VolumeR;
		int m_iVoice;
		int m_Volume;
		int m_Panning;
		int m_SampleRate;
		int m_iInstrument;
		int m_iSample;
	};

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
	// Returns channel info for the specified channel
	LChannelInfo GetChannelInfo(int i) const;
	// Returns the last flow state
	const FModuleFlowState& GetFlow() const { return m_Frame.m_FlowState; }

	// Override from FMusic
	virtual int	GetTempo() const override;
	// Override from FMusic
	virtual void OnBeat() override;

private:
	FArrayPOD<LChannelInfo> m_ChannelInfos;
	FModuleReplayer m_Replayer;
	FModuleFrame m_Frame;
	FAudioDriver* m_pAudioDrv;
	FVoiceGroup m_VoiceGroup;
	FMutex m_Mutex;
	bool m_bPlaying;
};
