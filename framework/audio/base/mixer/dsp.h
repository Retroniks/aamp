// ----------------------------------------------------------------
// File: dsp.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

struct FAudioMixInfo;

// ----------------------------------------------------------------
// Class:		FMixerDSP
// Description: N/A
// ----------------------------------------------------------------
class FMixerDSP
{
public:
	virtual ~FMixerDSP() { }
	// Reset
	virtual void Reset(const FAudioMixInfo&) pure;
	// Process buffer
	virtual void Process(const FAudioMixInfo&) pure;

	// Set DSP enabled
	void SetEnabled(bool bEnabled) { m_bEnabled = bEnabled; }
	// Returns true if enabled
	bool IsEnabled() const { return m_bEnabled; }

private:
	bool m_bEnabled = true;
};
