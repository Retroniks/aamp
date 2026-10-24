// ----------------------------------------------------------------
// File: mod_instrument.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/audio/base/audiodrv.h>
#include "mod.h"

// ----------------------------------------------------------------
// Function:	FModuleInstrument
// Description:	N/A
// ----------------------------------------------------------------
FModuleInstrument::FModuleInstrument()
{
	// Every note plays itself on the first sample
	for (int i = 0; i < F_MOD_MAX_NOTES; i++)
		m_aKeyboard[i].m_Note = uint8(i);
}

// ----------------------------------------------------------------
// Function:	Prepare
// Description:	N/A
// ----------------------------------------------------------------
void FModuleInstrument::Prepare()
{
	// The song prepares the samples
	if (!m_bValid)
		DestroySamples();
}

// ----------------------------------------------------------------
// Function:	AllocateSamples
// Description:	N/A
// ----------------------------------------------------------------
void FModuleInstrument::AllocateSamples(FArray<FUniquePtr<FModuleSample>>& rSongSamples, int n)
{
	m_Samples.SetNum(n);

	for (int i = 0; i < n; i++)
	{
		m_Samples[i] = new FModuleSample;
		rSongSamples.PushBack(FUniquePtr<FModuleSample>(m_Samples[i]));
	}
}

// ----------------------------------------------------------------
// Function:	DestroySamples
// Description:	N/A
// ----------------------------------------------------------------
void FModuleInstrument::DestroySamples()
{
	m_Samples.ClearAndDeallocate();
}

// ----------------------------------------------------------------
// Function:	AssignSongSamples
// Description:	N/A
// ----------------------------------------------------------------
void FModuleInstrument::AssignSongSamples(const FArray<FUniquePtr<FModuleSample>>& rSongSamples)
{
	m_Samples.SetNum(rSongSamples.GetNum());

	for (int i = 0; i < rSongSamples.GetNum(); i++)
		m_Samples[i] = rSongSamples[i].GetPtr();
}

// ----------------------------------------------------------------
// Function:	IsValidSample
// Description:	N/A
// ----------------------------------------------------------------
bool FModuleInstrument::IsValidSample(int iSample) const
{
	if (!m_Samples.IsValidIndex(iSample))
		return false;

	return m_Samples[iSample]->m_bValid;
}
