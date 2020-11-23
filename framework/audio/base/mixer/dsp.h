// ----------------------------------------------------------------
// File: dsp.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/types/sharedptr.h>

struct FAudioMixerContext;

// ----------------------------------------------------------------
// Class:		FMixerDSP
// Description: N/A
// ----------------------------------------------------------------
class FMixerDSP
{
public:
	virtual ~FMixerDSP() { }
	// Reset
	virtual void Reset(const FAudioMixerContext&) pure;
	// Process buffer
	virtual void Process(const FAudioMixerContext&) pure;

	// Set DSP enabled
	void SetEnabled(bool bEnabled) { m_bEnabled = bEnabled; }
	// Returns true if enabled
	bool IsEnabled() const { return m_bEnabled; }

private:
	bool m_bEnabled = true;
};
