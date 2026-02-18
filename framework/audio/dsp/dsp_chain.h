// ----------------------------------------------------------------
// File: dsp_chain.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/container/array.h>
#include <framework/base/types/sharedptr.h>
#include <framework/audio/base/mixer/dsp.h>

// ----------------------------------------------------------------
// Class:		FMixerDSP_Chain
// Description: N/A
// ----------------------------------------------------------------
class FMixerDSP_Chain : public FMixerDSP
{
public:
	// Add DSP effect to chain
	void AddDSP(const FSharedPtr<FMixerDSP>& DSP);

	// Reset
	virtual void Reset(const FAudioMixInfo&) override final;
	// Process buffer
	virtual void Process(const FAudioMixInfo&) override final;

private:
	FArray<FSharedPtr<FMixerDSP>> m_Chain;
};
