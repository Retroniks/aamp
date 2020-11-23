// ----------------------------------------------------------------
// File: dsp_chain.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include "dsp_chain.h"

// ----------------------------------------------------------------
// Function:	AddDSP
// Description: N/A
// ----------------------------------------------------------------
void FMixerDSP_Chain::AddDSP(const FSharedPtr<FMixerDSP>& DSP)
{
	m_Chain.PushBack(DSP);
}

// ----------------------------------------------------------------
// Function:	Reset
// Description: N/A
// ----------------------------------------------------------------
void FMixerDSP_Chain::Reset(const FAudioMixerContext& Context)
{
	for (const auto& DSP : m_Chain)
	{
		DSP->Reset(Context);
	}
}

// ----------------------------------------------------------------
// Function:	Process
// Description: N/A
// ----------------------------------------------------------------
void FMixerDSP_Chain::Process(const FAudioMixerContext& Context)
{
	for (const auto& DSP : m_Chain)
	{
		if (DSP->IsEnabled())
			DSP->Process(Context);
	}
}
