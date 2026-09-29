// ----------------------------------------------------------------
// File: mod_waveform.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/memory/memory.h>
#include "mod_waveform.h"

// ----------------------------------------------------------------
// Function:	FModuleWaveform
// Description:	N/A
// ----------------------------------------------------------------
FModuleWaveform::FModuleWaveform()
	: m_pPCM(nullptr)
	, m_nSamples(0)
	, m_LoopStart(0)
	, m_LoopEnd(0)
	, m_SustainLoopStart(0)
	, m_SustainLoopEnd(0)
	, m_LoopMode(LOOP_NONE)
	, m_SustainLoopMode(LOOP_NONE)
{
}

// ----------------------------------------------------------------
// Function:	~FModuleWaveform
// Description:	N/A
// ----------------------------------------------------------------
FModuleWaveform::~FModuleWaveform()
{
	Destroy();
}

// ----------------------------------------------------------------
// Function:	Allocate
// Description:	N/A
// ----------------------------------------------------------------
void FModuleWaveform::Allocate(const int8* pPCM, uint nSamples)
{
	Destroy();

	if (nSamples > 0)
	{
		m_pPCM = new int16 [nSamples + 2];
		m_nSamples = nSamples;

		for (uint i = 0; i < nSamples; i++)
			m_pPCM[i] = pPCM[i] << 8;
	}
}

// ----------------------------------------------------------------
// Function:	Allocate
// Description:	N/A
// ----------------------------------------------------------------
void FModuleWaveform::Allocate(const int16* pPCM, uint nSamples)
{
	Destroy();

	if (nSamples > 0)
	{
		m_pPCM = new int16 [nSamples + 2];
		m_nSamples = nSamples;

		FMemory::Copy(m_pPCM, pPCM, nSamples * 2);
	}
}

// ----------------------------------------------------------------
// Function:	Create
// Description:	N/A
// ----------------------------------------------------------------
void FModuleWaveform::Create(LLoopMode LoopMode, uint LoopStart, uint LoopEnd, LLoopMode SustainLoopMode, uint SustainLoopStart, uint SustainLoopEnd)
{
	F_ASSERT(m_pPCM != nullptr);

	if (LoopMode != LOOP_NONE)
		F_ASSERT(LoopStart < LoopEnd && LoopEnd <= m_nSamples);
	if (SustainLoopMode != LOOP_NONE)
		F_ASSERT(SustainLoopStart < SustainLoopEnd && SustainLoopEnd <= m_nSamples);

	m_LoopStart = LoopStart;
	m_LoopEnd = LoopEnd;
	m_LoopMode = LoopMode;
	m_SustainLoopStart = SustainLoopStart;
	m_SustainLoopEnd = SustainLoopEnd;
	m_SustainLoopMode = SustainLoopMode;

	// Padding needed by interpolation at the waveform end as the mixer reads the taps past a loop from inside the loop so both loops play from the PCM as loaded
	m_pPCM[m_nSamples] = m_pPCM[m_nSamples - 1];
	m_pPCM[m_nSamples + 1] = m_pPCM[m_nSamples - 1];
}

// ----------------------------------------------------------------
// Function:	Destroy
// Description:	N/A
// ----------------------------------------------------------------
void FModuleWaveform::Destroy()
{
	delete [] m_pPCM;
	m_pPCM = nullptr;
	m_nSamples = 0;
}
