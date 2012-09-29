// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: mod_instrument.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/libc.h>
#include <framework/base/sys/sys.h>
#include <framework/audio/audiodrv.h>
#include "mod.h"

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	LSample
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FMODSong::LSample::LSample()
{
	m_bValid = false;
	m_pData = nullptr;
	m_nSamples = 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	~LSample
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FMODSong::LSample::~LSample()
{
	F_SAFEARRAYDELETE(m_pData);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Prepare
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FMODSong::LSample::Prepare()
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
			FTraceMessage("DEBUG: invalid loop\n");
			m_PlayMode = MOD_PLAYMODE_NORMAL;
		}

		if (m_LoopEnd > m_nSamples)
		{
			FTraceMessage("DEBUG: 'loop end' out of range\n");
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

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AllocateData
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FMODSong::LSample::AllocateData()
{
	F_ASSERT(m_pData == nullptr);

	if (m_nSamples == 0)
		return true;

	const int Padding = 1;

	m_pData = FNew int16 [m_nSamples + Padding];

	return m_pData != nullptr;
}




// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	LInstrument
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FMODSong::LInstrument::LInstrument()
{
	m_bValid			= false;
	m_VolEnvelopeFlags	= 0;
	m_PanEnvelopeFlags	= 0;
	m_VibType			= 0;
	m_VibRate			= 0;
	m_VibDepth			= 0;
	m_VibSweep			= 0;
	m_FadeOut			= 0;
	m_nSamples			= 0;

	m_pSamples = nullptr;
	m_pVolEnvelopeTable = nullptr;
	m_pPanEnvelopeTable = nullptr;
	m_VolEnvelopeTableSize = 0;
	m_PanEnvelopeTableSize = 0;

	FMemZero(m_SampleTable, sizeof(m_SampleTable));
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	~LInstrument
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FMODSong::LInstrument::~LInstrument()
{
	F_SAFEARRAYDELETE(m_pSamples);
	F_SAFEARRAYDELETE(m_pVolEnvelopeTable);
	F_SAFEARRAYDELETE(m_pPanEnvelopeTable);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Prepare
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FMODSong::LInstrument::Prepare()
{
	if (m_bValid)
	{
		for (int i = 0; i < m_nSamples; i++)
			m_pSamples[i].Prepare();
	}
	else
		DestroySamples();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AllocateSamples
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FMODSong::LInstrument::AllocateSamples(int n)
{
	F_ASSERT(m_pSamples == nullptr);
	F_ASSERT(n > 0 && n <= MOD_MAX_SAMPLES);

	m_nSamples = n;
	m_pSamples = FNew LSample [n];
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	DestroySamples
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FMODSong::LInstrument::DestroySamples()
{
	m_nSamples = 0;
	F_SAFEARRAYDELETE(m_pSamples);
}
