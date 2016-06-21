// ----------------------------------------------------------------
// File: waveform.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/memory/memory.h>
#include "waveform.h"

// ----------------------------------------------------------------
// Function:	FWaveform
// Description: N/A
// ----------------------------------------------------------------
FWaveform::FWaveform()
	: m_pPCM(nullptr)
	, m_nSamples(0)
	, m_LoopStart(0)
	, m_LoopEnd(0)
	, m_PlayMode(PLAYMODE_ONE_SHOT)
{
}

// ----------------------------------------------------------------
// Function:	~FWaveform
// Description: N/A
// ----------------------------------------------------------------
FWaveform::~FWaveform()
{
	Destroy();
}

// ----------------------------------------------------------------
// Function:	Allocate
// Description: N/A
// ----------------------------------------------------------------
void FWaveform::Allocate(const int8* pPCM, uint nSamples)
{
	Destroy();

	if (nSamples > 0)
	{
		m_pPCM = new int16 [nSamples + 1];
		m_nSamples = nSamples;

		for (int i = 0; i < nSamples; i++)
			m_pPCM[i] = pPCM[i] << 8;
	}
}

// ----------------------------------------------------------------
// Function:	Allocate
// Description: N/A
// ----------------------------------------------------------------
void FWaveform::Allocate(const int16* pPCM, uint nSamples)
{
	Destroy();

	if (nSamples > 0)
	{
		m_pPCM = new int16 [nSamples + 1];
		m_nSamples = nSamples;

		FMemory::Copy(m_pPCM, pPCM, nSamples * 2);
	}
}

// ----------------------------------------------------------------
// Function:	Create
// Description: N/A
// ----------------------------------------------------------------
void FWaveform::Create(LPlayMode PlayMode, uint LoopStart, uint LoopEnd)
{
	F_ASSERT(m_pPCM != nullptr);

	if (PlayMode != PLAYMODE_ONE_SHOT)
		F_ASSERT(LoopStart < LoopEnd);

	m_LoopStart = LoopStart;
	m_LoopEnd = LoopEnd;
	m_PlayMode = PlayMode;

	// Padding needed by linear interpolation
	m_pPCM[m_nSamples] = m_pPCM[m_nSamples - 1];

	if (PlayMode == PLAYMODE_LOOP_FORWARD)
	{
		F_ASSERT(LoopStart < LoopEnd && LoopStart < m_nSamples && LoopEnd < m_nSamples + 1);
		m_pPCM[LoopEnd] = m_pPCM[LoopStart];
	}
	else if (PlayMode == PLAYMODE_LOOP_PINGPONG)
	{
		F_ASSERT(LoopStart < LoopEnd && LoopStart < m_nSamples && LoopEnd < m_nSamples + 1);
		m_pPCM[LoopEnd] = m_pPCM[LoopEnd - 1];
	}
}

// ----------------------------------------------------------------
// Function:	Destroy
// Description: N/A
// ----------------------------------------------------------------
void FWaveform::Destroy()
{
	delete [] m_pPCM;
	m_pPCM = nullptr;
	m_nSamples = 0;
}
