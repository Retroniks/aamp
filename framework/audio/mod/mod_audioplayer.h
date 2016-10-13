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
// Class:		FModuleAudioPlayer
// Description: N/A
// ----------------------------------------------------------------
class FModuleAudioPlayer : public FMixCallback
{
public:
	struct LChannelInfo
	{
		LChannelInfo()
			: m_pVoice(nullptr)
			, m_VoiceVolumeL(0.0f)
			, m_VoiceVolumeR(0.0f)
			, m_iVoice(0)
			, m_Volume(0)
			, m_Panning(0)
			, m_SampleRate(0)
			, m_iInstrument(-1)
			, m_iSample(-1)
		{ }

		FVoice* m_pVoice;
		fp32 m_VoiceVolumeL;
		fp32 m_VoiceVolumeR;
		int m_iVoice;
		int m_Volume;
		int m_Panning;
		int m_SampleRate;
		int m_iInstrument;
		int m_iSample;
	};

	FModuleAudioPlayer(FAudioDriver*);
	~FModuleAudioPlayer();

	// Play module
	bool Play(const FModuleSong*, int ReplayerFlags, FSubmixVoice& rSend);
	// Stop module
	void Stop();
	// Toggle pause on/off
	void TogglePause();

	// Lock mutex before accessing voice data
	void Lock() const { m_Mutex.Lock(); }
	// Unlock mutex after locking
	void Unlock() const { m_Mutex.Unlock(); }

	// Set stereo enabled/disabled
	void SetStereo(bool bStereo) { m_bStereo = bStereo; }

	// Returns true if module is playing
	bool IsPlaying() const { return m_bPlaying; }
	// Returns the number of channels in the current module
	int GetNumChannels() const { return m_ChannelInfos.GetNum(); }
	// Returns channel info for the specified channel
	const LChannelInfo& GetChannelInfo(int i) const { return m_ChannelInfos[i]; }
	// Returns the last flow state
	const FModuleFlowState& GetFlow() const { return m_Frame.m_FlowState; }
	// Returns a pointer to the song
	const FModuleSong* GetSong() const { return m_Replayer.GetSong(); }

private:
	// Override from FMixCallback
	virtual void MixCallback(int nFrames, int SampleRate) override;
	// Render module frame
	void RenderFrame();

private:
	FArrayPOD<LChannelInfo> m_ChannelInfos;
	FModuleReplayer m_Replayer;
	FModuleFrame m_Frame;
	FAudioDriver* m_pAudioDrv;
	FSubmixVoice* m_pSend;
	FVoiceGroup m_VoiceGroup;
	FMutex m_Mutex;
	uint m_Flags;
	uint m_SampleCounter;
	bool m_bPlaying;
	bool m_bStereo;
};
