// ----------------------------------------------------------------
// File: module_instrument.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/log.h>
#include <framework/base/libc.h>
#include <framework/audio/audiodevice.h>
#include "module.h"

using namespace NFramework;
using namespace NAudioKit;

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CModule::CSample::CSample()
{
	m_bValid = false;
	m_pData = 0x0;
	m_NumSamples = 0;
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CModule::CSample::~CSample()
{
	FW_SAFEARRAYDELETE(m_pData);
}

// ----------------------------------------------------------------
// Name:		Prepare
// Description: None
// ----------------------------------------------------------------
void CModule::CSample::Prepare()
{
	if (!m_bValid || !m_pData || m_NumSamples == 0)
	{
		m_bValid = false;
		return;
	}

	// Sanity checks
	if (m_PlayMode != MOD_PLAYMODE_NORMAL)
	{
		if (m_LoopEnd <= m_LoopStart)
		{
			CLog::Write("DEBUG: invalid loop\n");
			m_PlayMode = MOD_PLAYMODE_NORMAL;
		}

		if (m_LoopEnd > m_NumSamples)
		{
			CLog::Write("DEBUG: 'loop end' out of range\n");
			m_LoopEnd = m_NumSamples;
		}
	}

	// This padding is needed by mixer interpolation
	m_pData[m_NumSamples] = m_pData[m_NumSamples - 1];

	if (m_PlayMode == MOD_PLAYMODE_LOOP)
		m_pData[m_LoopEnd] = m_pData[m_LoopStart];
	else if (m_PlayMode == MOD_PLAYMODE_PINGPONG)
		m_pData[m_LoopEnd] = m_pData[m_LoopEnd - 1];
}

// ----------------------------------------------------------------
// Name:		AllocateData
// Description: None
// ----------------------------------------------------------------
bool CModule::CSample::AllocateData()
{
	FW_ASSERT(m_pData == 0x0);

	if (m_NumSamples == 0)
		return true;

	const int Padding = 1;

	m_pData = new int16 [m_NumSamples + Padding];

	return m_pData != 0x0;
}




// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CModule::CInstrument::CInstrument()
{
	m_bValid				= false;
	m_VolEnvelopeFlags	= 0;
	m_PanEnvelopeFlags	= 0;
	m_VibType			= 0;
	m_VibRate			= 0;
	m_VibDepth			= 0;
	m_VibSweep			= 0;
	m_FadeOut			= 0;
	m_NumSamples		= 0;

	m_pSamples = 0x0;
	m_pVolEnvelopeTable = 0x0;
	m_pPanEnvelopeTable = 0x0;
	m_VolEnvelopeTableSize = 0;
	m_PanEnvelopeTableSize = 0;

	MemFill(m_SampleTable, 0, 96);
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CModule::CInstrument::~CInstrument()
{
	FW_SAFEARRAYDELETE(m_pSamples);
	FW_SAFEARRAYDELETE(m_pVolEnvelopeTable);
	FW_SAFEARRAYDELETE(m_pPanEnvelopeTable);
}

// ----------------------------------------------------------------
// Name:		Prepare
// Description: None
// ----------------------------------------------------------------
void CModule::CInstrument::Prepare()
{
	if (m_bValid)
	{
		for (int i = 0; i < m_NumSamples; i++)
			m_pSamples[i].Prepare();
	}
	else
		DestroySamples();
}

// ----------------------------------------------------------------
// Name:		AllocateSamples
// Description: None
// ----------------------------------------------------------------
void CModule::CInstrument::AllocateSamples(int n)
{
	FW_ASSERT(m_pSamples == 0x0);
	FW_ASSERT(n > 0 && n <= MOD_MAX_SAMPLES);

	m_NumSamples = n;
	m_pSamples = new CSample [n];
}

// ----------------------------------------------------------------
// Name:		DestroySamples
// Description: None
// ----------------------------------------------------------------
void CModule::CInstrument::DestroySamples()
{
	m_NumSamples = 0;
	FW_SAFEARRAYDELETE(m_pSamples);
}
