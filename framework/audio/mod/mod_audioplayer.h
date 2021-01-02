// ----------------------------------------------------------------
// File: mod_audioplayer.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/concurrency/mutex.h>
#include <framework/audio/base/mixer/voicegroup.h>
#include <framework/audio/base/mixer/submixvoice.h>
#include "replayer/mod_replayer.h"
#include "mod_voice.h"

class FAudioMixer;
class FModuleSong;

// ----------------------------------------------------------------
// Class:		FModuleAudioPlayer
// Description: N/A
// ----------------------------------------------------------------
class FModuleAudioPlayer : protected FMusicCallback
{
public:
	struct LChannelInfo
	{
		LChannelInfo()
			: m_pVoice(nullptr)
			, m_VoiceVolumeL(0.0f)
			, m_VoiceVolumeR(0.0f)
			, m_iVoice(0)
			, m_VolumeL(0)
			, m_VolumeR(0)
			, m_SampleRate(0)
			, m_iInstrument(-1)
			, m_iSample(-1)
			, m_NoteAge(0)
			, m_bMute(false)
		{ }

		FModuleVoice* m_pVoice;
		fp32 m_VoiceVolumeL;
		fp32 m_VoiceVolumeR;
		int m_iVoice;
		int m_VolumeL;
		int m_VolumeR;
		int m_SampleRate;
		int m_iInstrument;
		int m_iSample;
		int m_NoteAge;
		bool m_bMute;
	};

	FModuleAudioPlayer(FSubmixVoice& rSubmix);
	~FModuleAudioPlayer();

	// Play module
	bool Play(const FModuleSong*);
	// Stop module
	void Stop();
	// Toggle pause on/off
	void TogglePause();

	// Lock mutex before accessing voice data
	void Lock() const { m_Mutex.Lock(); }
	// Unlock mutex after locking
	void Unlock() const { m_Mutex.Unlock(); }

	// Set volume in dB
	void SetVolumeDB(float dB);
	// Set mono enabled/disabled
	void SetMono(bool bMono) { m_bMono = bMono; }
	// Set loop mode
	void SetLoopMode(FModuleLoopMode LoopMode) { m_Replayer.SetLoopMode(LoopMode); }
	// Set channel mute on/off
	void SetChannelMute(int iChannel, bool bMute) { m_ChannelInfos[iChannel].m_bMute = bMute;}
	// Set resample interpolation
	void SetInterpolation(FModuleVoice::FInterpolation);

	// Returns true if the specified channel is currently muted
	bool IsChannelMuted(int iChannel) const { return m_ChannelInfos[iChannel].m_bMute; }
	// Returns true if module is playing
	bool IsPlaying() const { return m_bPlaying; }
	// Returns true if module is playing
	bool HasPlayedFirstFrame() const { return m_bPlayedFirstFrame; }
	// Returns the number of channels in the current module
	int GetNumChannels() const { return m_ChannelInfos.GetNum(); }
	// Returns channel info for the specified channel
	const LChannelInfo& GetChannelInfo(int i) const { return m_ChannelInfos[i]; }
	// Returns the last flow state
	const FModuleFlowState& GetFlow() const { return m_Frame.m_FlowState; }
	// Returns a pointer to the song
	const FModuleSong* GetSong() const { return m_Replayer.GetSong(); }

private:
	// Override from FMusicCallback
	virtual void RenderBeat() override { RenderFrame(); }
	// Render module frame
	void RenderFrame();

private:
	FArrayPOD<LChannelInfo> m_ChannelInfos;
	FModuleReplayer m_Replayer;
	FModuleFrame m_Frame;
	FSubmixVoice* m_pSubmix;
	FUniquePtr<FVoiceGroup<FModuleVoice>> m_VoiceGroup;
	FMutex m_Mutex;
	float m_VolumeDB = 0.0f;
	bool m_bPlaying = false;
	bool m_bPlayedFirstFrame = false;
	bool m_bMono = false;
};
