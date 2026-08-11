// ----------------------------------------------------------------
// File: dsp_channelgain.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <atomic>
#include <framework/base/base.h>
#include <framework/audio/base/audioconstants.h>
#include <framework/audio/base/mixer/dsp.h>

// ----------------------------------------------------------------
// Class:		FMixerDSP_ChannelGain
// Description:	Applies independent gain to each channel. Useful for
//				channel balancing, muting specific channels, or
//				gain staging before sidechain effects.
// ----------------------------------------------------------------
class FMixerDSP_ChannelGain : public FMixerDSP
{
public:
	FMixerDSP_ChannelGain();
	~FMixerDSP_ChannelGain() = default;

	// Reset
	virtual void Reset(const FAudioMixInfo&) override final;
	// Process buffer
	virtual void Process(const FAudioMixInfo&) override final;

	// Set gain for a specific channel (0.0 = mute, 1.0 = unity)
	void SetChannelGain(int iChannel, float32 Gain);
	// Get gain for a specific channel
	float32 GetChannelGain(int iChannel) const;
	// Set all channels to the same gain
	void SetAllChannels(float32 Gain);
	// Mute a specific channel (set gain to 0)
	void MuteChannel(int iChannel);
	// Unmute a specific channel (set gain to 1)
	void UnmuteChannel(int iChannel);

private:
	// Per-channel gain multipliers
	std::atomic<float32> m_aGains[F_AUDIO_MAX_CHANNELS];
};
