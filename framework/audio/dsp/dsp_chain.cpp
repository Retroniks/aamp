// ----------------------------------------------------------------
// File: dsp_chain.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include "dsp_chain.h"

// ----------------------------------------------------------------
// Class:		AddDSP
// Description: N/A
// ----------------------------------------------------------------
void FMixerDSP_Chain::AddDSP(const FSharedPtr<FMixerDSP>& DSP)
{
	m_Chain.PushBack(DSP);
}

// ----------------------------------------------------------------
// Class:		Reset
// Description: N/A
// ----------------------------------------------------------------
void FMixerDSP_Chain::Reset(const FMixerContext& Context)
{
	for (const auto& DSP : m_Chain)
	{
		DSP->Reset(Context);
	}
}

// ----------------------------------------------------------------
// Class:		Process
// Description: N/A
// ----------------------------------------------------------------
void FMixerDSP_Chain::Process(const FMixerContext& Context)
{
	for (const auto& DSP : m_Chain)
	{
		if (DSP->IsEnabled())
			DSP->Process(Context);
	}
}
