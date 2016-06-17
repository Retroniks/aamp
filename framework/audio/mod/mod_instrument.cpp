// ----------------------------------------------------------------
// File: mod_instrument.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/memory/memory.h>
#include <framework/audio/audiodrv.h>
#include "mod.h"

// ----------------------------------------------------------------
// Function:	FModuleSample
// Description: N/A
// ----------------------------------------------------------------
FModuleSample::FModuleSample()
{
	m_bValid = false;
	m_pData = nullptr;
	m_nSamples = 0;
}

// ----------------------------------------------------------------
// Function:	~FModuleSample
// Description: N/A
// ----------------------------------------------------------------
FModuleSample::~FModuleSample()
{
	F_SAFEARRAYDELETE(m_pData);
}

// ----------------------------------------------------------------
// Function:	Prepare
// Description: N/A
// ----------------------------------------------------------------
void FModuleSample::Prepare()
{
	if (!m_bValid || !m_pData || m_nSamples == 0)
	{
		m_bValid = false;
		return;
	}

	// Sanity checks
	if (m_PlayMode != MOD_PLAYMODE_NORMAL)
	{
		if (m_LoopEnd <= m_LoopStart)
		{
			FLog::Warning("Invalid loop points, disable looping");
			m_PlayMode = MOD_PLAYMODE_NORMAL;
		}

		if (m_LoopEnd > m_nSamples)
		{
			FLog::Warning("'loop end' out of range");
			m_LoopEnd = m_nSamples;
		}
	}

	// This padding is needed by mixer interpolation
	m_pData[m_nSamples] = m_pData[m_nSamples - 1];

	if (m_PlayMode == MOD_PLAYMODE_LOOP)
		m_pData[m_LoopEnd] = m_pData[m_LoopStart];
	else if (m_PlayMode == MOD_PLAYMODE_PINGPONG)
		m_pData[m_LoopEnd] = m_pData[m_LoopEnd - 1];
}

// ----------------------------------------------------------------
// Function:	AllocateData
// Description: N/A
// ----------------------------------------------------------------
bool FModuleSample::AllocateData()
{
	F_ASSERT(m_pData == nullptr);

	if (m_nSamples == 0)
		return true;

	const int Padding = 1;

	m_pData = new int16 [m_nSamples + Padding];

	return m_pData != nullptr;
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
	m_nSamples = 0;
	m_pSamples = nullptr;

	FMemory::Zero(m_SampleTable, sizeof(m_SampleTable));
}

// ----------------------------------------------------------------
// Function:	~FModuleInstrument
// Description: N/A
// ----------------------------------------------------------------
FModuleInstrument::~FModuleInstrument()
{
	F_SAFEARRAYDELETE(m_pSamples);
	F_SAFEARRAYDELETE(m_VolumeEnvelope.m_pTable);
	F_SAFEARRAYDELETE(m_PanningEnvelope.m_pTable);
}

// ----------------------------------------------------------------
// Function:	Prepare
// Description: N/A
// ----------------------------------------------------------------
void FModuleInstrument::Prepare()
{
	if (m_bValid)
	{
		for (int i = 0; i < m_nSamples; i++)
			m_pSamples[i].Prepare();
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
	F_ASSERT(m_pSamples == nullptr);
	F_ASSERT(n > 0 && n <= MOD_MAX_SAMPLES);

	m_nSamples = n;
	m_pSamples = new FModuleSample [n];
}

// ----------------------------------------------------------------
// Function:	DestroySamples
// Description: N/A
// ----------------------------------------------------------------
void FModuleInstrument::DestroySamples()
{
	m_nSamples = 0;
	F_SAFEARRAYDELETE(m_pSamples);
}
