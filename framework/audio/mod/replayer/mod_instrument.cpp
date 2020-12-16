// ----------------------------------------------------------------
// File: mod_instrument.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/memory/memory.h>
#include <framework/audio/base/audiodrv.h>
#include "mod.h"

// ----------------------------------------------------------------
// Function:	FModuleSample
// Description: N/A
// ----------------------------------------------------------------
FModuleSample::FModuleSample()
{
	m_LoopMode = FModuleWaveform::LOOP_NONE;
	m_nSamples = 0;
	m_LoopStart = 0;
	m_LoopEnd = 0;
	m_FineTune = 0;
	m_Volume = 0;
	m_Panning = 0;
	m_RelativeNote = 0;
	m_bValid = false;
}

// ----------------------------------------------------------------
// Function:	~FModuleSample
// Description: N/A
// ----------------------------------------------------------------
FModuleSample::~FModuleSample()
{
}

// ----------------------------------------------------------------
// Function:	Prepare
// Description: N/A
// ----------------------------------------------------------------
void FModuleSample::Prepare()
{
	if (!m_bValid || m_nSamples == 0)
	{
		m_bValid = false;
		return;
	}

	// Sanity checks
	if (m_LoopMode != FModuleWaveform::LOOP_NONE)
	{
		if (m_LoopEnd > m_nSamples)
		{
			FLog::Warning("Loop end out of range, clamping");
			m_LoopEnd = m_nSamples;
		}

		if (m_LoopEnd <= m_LoopStart)
		{
			FLog::Warning("Invalid loop points, disable looping");
			m_LoopMode = FModuleWaveform::LOOP_NONE;
		}
	}

	m_Waveform.Create(m_LoopMode, m_LoopStart, m_LoopEnd);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	LEnvelope
// Description: N/A
// ----------------------------------------------------------------
FModuleInstrument::LEnvelope::LEnvelope()
{
	m_pTable = nullptr;
	m_TableSize = 0;
	m_SustainPoint = 0;
	m_LoopStart = 0;
	m_LoopEnd = 0;
	m_Flags = 0;
}

// ----------------------------------------------------------------
// Function:	~LEnvelope
// Description: N/A
// ----------------------------------------------------------------
FModuleInstrument::LEnvelope::~LEnvelope()
{
	delete [] m_pTable;
}

// ----------------------------------------------------------------
// Function:	LVibrato
// Description: N/A
// ----------------------------------------------------------------
FModuleInstrument::LVibrato::LVibrato()
{
	m_Type = 0;
	m_Rate = 0;
	m_Depth = 0;
	m_Sweep = 0;
}

// ----------------------------------------------------------------
// Function:	FModuleInstrument
// Description: N/A
// ----------------------------------------------------------------
FModuleInstrument::FModuleInstrument()
{
	m_bValid = false;
	m_FadeOut = 0;

	FMemory::Zero(m_aNoteToSample, sizeof(m_aNoteToSample));
}

// ----------------------------------------------------------------
// Function:	~FModuleInstrument
// Description: N/A
// ----------------------------------------------------------------
FModuleInstrument::~FModuleInstrument()
{
	DestroySamples();
}

// ----------------------------------------------------------------
// Function:	Prepare
// Description: N/A
// ----------------------------------------------------------------
void FModuleInstrument::Prepare()
{
	if (m_bValid)
	{
		for (FModuleSample& rSample : m_Samples)
			rSample.Prepare();
	}
	else
		DestroySamples();
}

// ----------------------------------------------------------------
// Function:	AllocateSamples
// Description: N/A
// ----------------------------------------------------------------
void FModuleInstrument::AllocateSamples(int n)
{
	m_Samples.SetNum(n);
}

// ----------------------------------------------------------------
// Function:	DestroySamples
// Description: N/A
// ----------------------------------------------------------------
void FModuleInstrument::DestroySamples()
{
	m_Samples.ClearAndDeallocate();
}

// ----------------------------------------------------------------
// Function:	IsValidSample
// Description: N/A
// ----------------------------------------------------------------
bool FModuleInstrument::IsValidSample(int iSample) const
{
	if (!m_Samples.IsValidIndex(iSample))
		return false;

	return m_Samples[iSample].m_bValid;
}
