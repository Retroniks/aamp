// ----------------------------------------------------------------
// File: mod_audioplayer.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <atomic>
#include <framework/base/container/ringbuffer.h>
#include <framework/base/concurrency/mutex.h>
#include <framework/audio/base/mixer/voicegroup.h>
#include <framework/audio/base/mixer/submixvoice.h>
#include "replayer/mod_replayer.h"
#include "mod_voice.h"

class FModuleSong;

// ----------------------------------------------------------------
// Struct:		FModuleVisFrame
// Description:	N/A
// ----------------------------------------------------------------
struct FModuleVisFrame
{
	bool m_bValid;
	uint64 m_SampleClock;
	FModuleState m_State;

	struct
	{
		int m_NoteAge;
		bool m_bMuted;
		bool m_bPlaying;
		float32 m_aOutput[2];
	} m_aChannels[F_MOD_MAX_CHANNELS];
};

// ----------------------------------------------------------------
// Class:		FModuleAudioPlayer
// Description:	N/A
// ----------------------------------------------------------------
class FModuleAudioPlayer : protected FMusicCallback
{
	struct LVirtualChannelInfo
	{
		int m_iChannel = 0;
		int m_iVoice = 0;
		int m_iSample = -1;
		int m_iInstrument = -1;
		int m_SampleRate = 0;
		int m_NoteAge = 0;
		int m_FilterCutoff = -1;
		int m_FilterResonance = 0;
		int m_aVolume[2] = { };
		float32 m_aVoiceVolume[2] = { };
		FModuleVoice* m_pVoice = nullptr;
	};

	struct LChannelInfo
	{
		bool m_bMute = false;
	};

public:
	FModuleAudioPlayer(FSubmixVoice& rSubmix);
	~FModuleAudioPlayer();

	// Play module
	bool Play(const FModuleSong*);
	// Stop module
	void Stop();
	// Dump and slow seek
	void DumbSeek(float32 TargetPosition);
	// Read visualization data for the given sample clock or return false if not playing (thread-safe)
	bool UpdateVisualization(uint64 SampleClock, FModuleVisFrame& rData);

	// Set volume in dB (thread-safe)
	void SetVolumeDB(float dB);
	// Set mono enabled/disabled (thread-safe)
	void SetMono(bool bMono);
	// Set visualization enabled/disabled (thread-safe)
	void SetVisualize(bool bVisualize);
	// Set loop mode (thread-safe)
	void SetLoopMode(FModuleLoopMode LoopMode);
	// Set channel mute on/off (thread-safe)
	void SetChannelMute(int iChannel, bool bMute);
	// Set resample interpolation (thread-safe)
	void SetInterpolation(bool bInterpolation);

	// Returns true if module is playing
	bool IsPlaying() const { return m_bPlaying; }
	// Returns the number of channels in the current module
	int GetNumChannels() const;
	// Returns a pointer to the song
	const FModuleSong* GetSong() const { return m_Replayer.GetSong(); }

private:
	// Override from FMusicCallback
	virtual void RenderBeat(uint64 SampleClock) override { RenderFrame(SampleClock, false); }
	// Render module frame
	void RenderFrame(uint64 SampleClock, bool bSeek);
	// Clear visualization data
	void ClearVisualizationData();
	// Produce visualization data for this frame
	void ProduceVisualizationData(uint64 SampleClock);

private:
	FArray<LChannelInfo> m_ChannelInfos;
	FArray<LVirtualChannelInfo> m_VirtualChannelInfos;
	FRingBufferHeap<FModuleVisFrame> m_VisFrames;
	FModuleVisFrame m_CurrentVisFrame;
	FModuleReplayer m_Replayer;
	FModuleFrame m_Frame;
	FSubmixVoice* m_pSubmix;
	FUniquePtr<FVoiceGroup<FModuleVoice>> m_VoiceGroup;
	FMutex m_Mutex;
	FMutex m_MutexVisFrames;
	std::atomic<bool> m_bPlaying = false;
	float m_VolumeDB = 0.0f;
	float m_SongVolumeDB = 0.0f;			// Output gain of the mix volume of the song, 0 dB for all but IT
	bool m_bVisualize = false;
	bool m_bMono = false;
};
