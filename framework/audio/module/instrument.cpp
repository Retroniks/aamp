// ----------------------------------------------------------------
// File: module_instrument.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <foo/base/math.h>
#include <foo/base/memory.h>
#include <framework/base/log.h>
#include <framework/audio/audiokit.h>
#include "module.h"

using namespace NFramework;

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CModule::CSample::CSample()
{
	m_Valid = false;
	m_pData = 0x0;
	m_DataLength = 0;
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CModule::CSample::~CSample()
{
	SafeArrayDelete(m_pData);
}

// ----------------------------------------------------------------
// Name:		Prepare
// Description: None
// ----------------------------------------------------------------
void CModule::CSample::Prepare()
{
	if (!m_Valid || !m_pData || m_DataLength == 0)
	{
		m_Valid = false;
		return;
	}

	// Sanity checks
	if (m_PlayMode != CMixerVoice::PLAYMODE_NORMAL)
	{
		if (m_LoopEnd <= m_LoopStart)
		{
			CLog::Write("DEBUG: invalid loop\n");
			m_PlayMode = CMixerVoice::PLAYMODE_NORMAL;
		}

		if (m_LoopEnd > m_DataLength)
		{
			CLog::Write("DEBUG: 'loop end' out of range\n");
			m_LoopEnd = m_DataLength;
		}
	}

	// This padding is needed by mixer interpolation
	m_pData[m_DataLength] = m_pData[m_DataLength - 1];

	if (m_PlayMode == CMixerVoice::PLAYMODE_LOOP)
		m_pData[m_LoopEnd] = m_pData[m_LoopStart];
	else if (m_PlayMode == CMixerVoice::PLAYMODE_PINGPONG)
		m_pData[m_LoopEnd] = m_pData[m_LoopEnd - 1];
}

// ----------------------------------------------------------------
// Name:		AllocateData
// Description: None
// ----------------------------------------------------------------
bool CModule::CSample::AllocateData()
{
	Assert(m_pData == 0x0);

	if (m_DataLength == 0)
		return true;

	const int Padding = 1;

	m_pData = new int16 [m_DataLength + Padding];

	return m_pData != 0x0;
}




// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CModule::CInstrument::CInstrument()
{
	m_Valid				= false;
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

	NFoo::MemorySet(m_SampleTable, 0, 96);
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CModule::CInstrument::~CInstrument()
{
	SafeArrayDelete(m_pSamples);
	SafeArrayDelete(m_pVolEnvelopeTable);
	SafeArrayDelete(m_pPanEnvelopeTable);
}

// ----------------------------------------------------------------
// Name:		Prepare
// Description: None
// ----------------------------------------------------------------
void CModule::CInstrument::Prepare()
{
	if (m_Valid)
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
	Assert(m_pSamples == 0x0);
	Assert(n > 0 && n <= MAX_SAMPLES);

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
	SafeArrayDelete(m_pSamples);
}
