// ----------------------------------------------------------------
// File: mod_audioplayer.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/container/ringbuffer.h>
#include <framework/base/concurrency/mutex.h>
#include <framework/base/concurrency/atomic.h>
#include <framework/audio/base/mixer/voicegroup.h>
#include <framework/audio/base/mixer/submixvoice.h>
#include "replayer/mod_replayer.h"
#include "mod_voice.h"

class FModuleSong;

// ----------------------------------------------------------------
// Struct:		FModuleFrameVis
// Description: N/A
// ----------------------------------------------------------------
struct FModuleFrameVis
{
	bool m_bValid;
	uint64 m_SampleClock;
	FModuleState m_State;

	struct
	{
		int m_NoteAge;
		bool m_bPlaying;
		fp32 m_aOutput[2];
	} m_aChannels[F_MOD_MAX_CHANNELS];
};

// ----------------------------------------------------------------
// Class:		FModuleAudioPlayer
// Description: N/A
// ----------------------------------------------------------------
class FModuleAudioPlayer : protected FMusicCallback
{
	struct LChannelInfo
	{
		int m_iVoice = 0;
		int m_iSample = -1;
		int m_iInstrument = -1;
		int m_SampleRate = 0;
		int m_NoteAge = 0;
		int m_aVolume[2] = { };
		bool m_bMute = false;
		fp32 m_aVoiceVolume[2] = { };
		FModuleVoice* m_pVoice = nullptr;
	};

public:
	FModuleAudioPlayer(FSubmixVoice& rSubmix);
	~FModuleAudioPlayer();

	// Play module
	bool Play(const FModuleSong*);
	// Stop module
	void Stop();
	// Read visualization data for the given sample clock or return false if not playing
	bool UpdateVisualization(uint64 SampleClock, FModuleFrameVis& rData);

	// Set volume in dB
	void SetVolumeDB(float dB);
	// Set mono enabled/disabled
	void SetMono(bool bMono);
	// Set mono enabled/disabled
	void SetVisualize(bool bVisualize);
	// Set loop mode
	void SetLoopMode(FModuleLoopMode LoopMode);
	// Set channel mute on/off
	void SetChannelMute(int iChannel, bool bMute);
	// Set resample interpolation
	void SetInterpolation(FModuleVoice::FInterpolation);

	// Returns true if module is playing
	bool IsPlaying() const { return m_bPlaying; }
	// Returns true if the specified channel is currently muted
	bool IsChannelMuted(int iChannel) const { return m_ChannelInfos[iChannel].m_bMute; }
	// Returns the number of channels in the current module
	int GetNumChannels() const { return m_ChannelInfos.GetNum(); }
	// Returns a pointer to the song
	const FModuleSong* GetSong() const { return m_Replayer.GetSong(); }

private:
	// Override from FMusicCallback
	virtual void RenderBeat(uint64 SampleClock) override { RenderFrame(SampleClock); }
	// Render module frame
	void RenderFrame(uint64 SampleClock);
	// Clear visualization data
	void ClearVisualizationData();
	// Produce visualization data for this frame
	void ProduceVisualizationData(uint64 SampleClock);

private:
	FArrayPOD<LChannelInfo> m_ChannelInfos;
	FRingBuffer<int, FModuleFrameVis, 32> m_VisFrames;
	FModuleFrameVis m_CurrentVisFrame;
	FModuleReplayer m_Replayer;
	FModuleFrame m_Frame;
	FSubmixVoice* m_pSubmix;
	FUniquePtr<FVoiceGroup<FModuleVoice>> m_VoiceGroup;
	FMutex m_Mutex;
	FMutex m_MutexVisFrames;
	atomic<bool> m_bPlaying = false;
	float m_VolumeDB = 0.0f;
	bool m_bVisualize = false;
	bool m_bMono = false;
};
