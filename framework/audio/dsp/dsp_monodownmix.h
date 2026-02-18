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
//				the result across all output channels. By default,
//				excludes LFE from the mix. Useful for mono
//				compatibility testing, analyzing phase issues, or
//				feeding mono-only effects.
// ----------------------------------------------------------------
class FMixerDSP_MonoDownmix : public FMixerDSP
{
public:
	FMixerDSP_MonoDownmix();
	~FMixerDSP_MonoDownmix() = default;

	// Reset
	virtual void Reset(const FAudioMixInfo&) override final;
	// Process buffer
	virtual void Process(const FAudioMixInfo&) override final;

	// Channel mask control (bit per channel, 0 = exclude, 1 = include)
	void SetChannelMask(uint32 nMask);
	// Get current channel mask
	uint32 GetChannelMask() const;

private:
	uint32 m_nChannelMask;	// Bitmask of channels to include in mix
};
