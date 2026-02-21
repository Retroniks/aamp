// ----------------------------------------------------------------
// File: dsp.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <atomic>

struct FAudioMixInfo;

// ----------------------------------------------------------------
// Class:		FMixerDSP
// Description: N/A
// ----------------------------------------------------------------
class alignas(16) FMixerDSP
{
public:
	virtual ~FMixerDSP() { }
	// Reset
	virtual void Reset(const FAudioMixInfo&) pure;
	// Process buffer
	virtual void Process(const FAudioMixInfo&) pure;

    // Set DSP enabled
    F_INLINE void SetEnabled(bool bEnabled) { m_bEnabled.store(bEnabled, std::memory_order_relaxed); }
    // Returns true if enabled
    F_INLINE bool IsEnabled() const { return m_bEnabled.load(std::memory_order_relaxed); }

private:
    std::atomic<bool> m_bEnabled{ true };
};
