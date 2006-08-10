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
// Name:		None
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
	if (m_PlayMode != CMixerVoice::EPlayMode_Normal)
	{
		if (m_LoopEnd <= m_LoopStart)
		{
			CLog::Write("DEBUG: invalid loop\n");
			m_PlayMode = CMixerVoice::EPlayMode_Normal;
		}

		if (m_LoopEnd > m_DataLength)
		{
			CLog::Write("DEBUG: 'loop end' out of range\n");
			m_LoopEnd = m_DataLength;
		}
	}

	// This padding is needed by mixer interpolation
	m_pData[m_DataLength] = m_pData[m_DataLength - 1];

	if (m_PlayMode == CMixerVoice::EPlayMode_Loop)
		m_pData[m_LoopEnd] = m_pData[m_LoopStart];
	else if (m_PlayMode == CMixerVoice::EPlayMode_PingPong)
		m_pData[m_LoopEnd] = m_pData[m_LoopEnd - 1];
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

	NFoo::MemorySet(m_SampleTable, 0, 96);
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CModule::CInstrument::~CInstrument()
{
	m_Samples.DeleteAndClear();
}
