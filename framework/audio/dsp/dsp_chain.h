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
// Description:	N/A
// ----------------------------------------------------------------
class FMixerDSP_Chain : public FMixerDSP
{
public:
	FMixerDSP_Chain(const FArray<FSharedPtr<FMixerDSP>>& Chain) : m_Chain(Chain) {}
	~FMixerDSP_Chain() = default;

	// Reset
	virtual void Reset(const FAudioMixInfo&) override final;
	// Process buffer
	virtual void Process(const FAudioMixInfo&) override final;

private:
	FArray<FSharedPtr<FMixerDSP>> m_Chain;
};
