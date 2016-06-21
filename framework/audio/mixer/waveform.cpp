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
FWaveform::FWaveform() : m_pPCM(nullptr), m_nSamples(0)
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
// Function:	Create
// Description: N/A
// ----------------------------------------------------------------
void FWaveform::Create(const int8* pPCM, int nSamples)
{
	Destroy();

	if (nSamples > 0)
	{
		m_pPCM = new int16 [nSamples + 1];
		m_nSamples = nSamples;

		for (int i = 0; i < nSamples; i++)
			m_pPCM[i] = pPCM[i] << 8;

		// Needed by linear interpolation
		m_pPCM[nSamples] = m_pPCM[nSamples - 1];
	}
}

// ----------------------------------------------------------------
// Function:	Create
// Description: N/A
// ----------------------------------------------------------------
void FWaveform::Create(const int16* pPCM, int nSamples)
{
	Destroy();

	if (nSamples > 0)
	{
		m_pPCM = new int16 [nSamples + 1];
		m_nSamples = nSamples;

		FMemory::Copy(m_pPCM, pPCM, nSamples * 2);

		// Needed by linear interpolation
		m_pPCM[nSamples] = m_pPCM[nSamples - 1];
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

// ----------------------------------------------------------------
// Function:	PrepareForwardLoop
// Description: N/A
// ----------------------------------------------------------------
void FWaveform::PrepareForwardLoop(uint LoopStart, uint LoopEnd)
{
	F_ASSERT(LoopStart < LoopEnd && LoopStart < m_nSamples && LoopEnd < m_nSamples + 1);
	m_pPCM[LoopEnd] = m_pPCM[LoopStart];
}

// ----------------------------------------------------------------
// Function:	PreparePingPongLoop
// Description: N/A
// ----------------------------------------------------------------
void FWaveform::PreparePingPongLoop(uint LoopStart, uint LoopEnd)
{
	F_ASSERT(LoopStart < LoopEnd && LoopStart < m_nSamples && LoopEnd < m_nSamples + 1);
	m_pPCM[LoopEnd] = m_pPCM[LoopEnd - 1];
}
