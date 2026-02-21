// ----------------------------------------------------------------
// File: dsp_chain.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include "dsp_chain.h"

// ----------------------------------------------------------------
// Function:	Reset
// Description: N/A
// ----------------------------------------------------------------
void FMixerDSP_Chain::Reset(const FAudioMixInfo& Context)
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
void FMixerDSP_Chain::Process(const FAudioMixInfo& Context)
{
	for (const auto& DSP : m_Chain)
	{
		if (DSP->IsEnabled())
			DSP->Process(Context);
	}
}
