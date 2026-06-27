// ----------------------------------------------------------------
// File: dsp_monodownmix.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/base.h>
#include <framework/audio/base/mixer/dsp.h>

// ----------------------------------------------------------------
// Class:		FMixerDSP_MonoDownmix
// Description:	Sums selected input channels to mono and duplicates
//				the result across all output channels. Excludes LFE
//				by default
// ----------------------------------------------------------------
class FMixerDSP_MonoDownmix : public FMixerDSP
{
public:
	// Construct with the specified channel mask (1 = include, 0 = exclude)
	FMixerDSP_MonoDownmix(uint32 ChannelMask) : m_ChannelMask(ChannelMask) { }
	// Default destructor
	~FMixerDSP_MonoDownmix() = default;

	// Reset
	virtual void Reset(const FAudioMixInfo&) override final;
	// Process buffer
	virtual void Process(const FAudioMixInfo&) override final;

	// Get current channel mask
	uint32 GetChannelMask() const { return m_ChannelMask; }

private:
	// Bitmask of channels to include in mix
	uint32 m_ChannelMask;
};
