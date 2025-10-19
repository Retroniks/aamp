// ----------------------------------------------------------------
// File: mod_waveform.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/memory/memory.h>
#include "mod_waveform.h"

// ----------------------------------------------------------------
// Function:	FModuleWaveform
// Description: N/A
// ----------------------------------------------------------------
FModuleWaveform::FModuleWaveform()
	: m_pPCM(nullptr)
	, m_nSamples(0)
	, m_LoopStart(0)
	, m_LoopEnd(0)
	, m_LoopMode(LOOP_NONE)
{
}

// ----------------------------------------------------------------
// Function:	~FModuleWaveform
// Description: N/A
// ----------------------------------------------------------------
FModuleWaveform::~FModuleWaveform()
{
	Destroy();
}

// ----------------------------------------------------------------
// Function:	Allocate
// Description: N/A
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
// Description: N/A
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
// Description: N/A
// ----------------------------------------------------------------
void FModuleWaveform::Create(LLoopMode LoopMode, uint LoopStart, uint LoopEnd)
{
	F_ASSERT(m_pPCM != nullptr);

	if (LoopMode != LOOP_NONE)
		F_ASSERT(LoopStart < LoopEnd);

	m_LoopStart = LoopStart;
	m_LoopEnd = LoopEnd;
	m_LoopMode = LoopMode;

	// Padding needed by interpolation
	m_pPCM[m_nSamples] = m_pPCM[m_nSamples - 1];
	m_pPCM[m_nSamples + 1] = m_pPCM[m_nSamples - 1];

	if (LoopMode == LOOP_FORWARD)
	{
		F_ASSERT(LoopStart < LoopEnd && LoopStart < m_nSamples && LoopEnd < m_nSamples + 1);
		m_pPCM[LoopEnd] = m_pPCM[LoopStart];
	}
	else if (LoopMode == LOOP_BIDIRECTIONAL)
	{
		F_ASSERT(LoopStart < LoopEnd && LoopStart < m_nSamples && LoopEnd < m_nSamples + 1);
		m_pPCM[LoopEnd] = m_pPCM[LoopEnd - 1];
	}
}

// ----------------------------------------------------------------
// Function:	Destroy
// Description: N/A
// ----------------------------------------------------------------
void FModuleWaveform::Destroy()
{
	delete [] m_pPCM;
	m_pPCM = nullptr;
	m_nSamples = 0;
}
