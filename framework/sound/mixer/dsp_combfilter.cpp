// ----------------------------------------------------------------
// File: dsp_combfilter.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <foo/base/memory.h>
#include <framework/sound/soundserver.h>
#include "dsp.h"

using namespace NFramework;

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CCombFilter::CCombFilter()
{
	m_BufferIndex = 0;
	m_pBuffers[0] = 0x0;
	m_pBuffers[1] = 0x0;

//	SetDamp(0.25f);
	SetFeedback(0.4f);
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CCombFilter::~CCombFilter()
{
	SafeArrayDelete(m_pBuffers[0]);
	SafeArrayDelete(m_pBuffers[1]);
}

// ----------------------------------------------------------------
// Name:		AllocateBuffers
// Description: None
// ----------------------------------------------------------------
void CCombFilter::AllocateBuffers(fp32 ms)
{
	m_BufferSize = ISoundServer::GetInstance().GetBufferSizeForTime(ms);

	if (ISoundServer::GetInstance().GetSoundFormat().m_FormatChannels == 1)
	{
		m_pBuffers[0] = new int32 [m_BufferSize];
		m_pBuffers[1] = 0x0;

		NFoo::MemorySet(m_pBuffers[0], 0, 4 * m_BufferSize);;
	}
	else
	{
		m_pBuffers[0] = new int32 [m_BufferSize];
		m_pBuffers[1] = new int32 [m_BufferSize];

		NFoo::MemorySet(m_pBuffers[0], 0, 4 * m_BufferSize);;
		NFoo::MemorySet(m_pBuffers[1], 0, 4 * m_BufferSize);;
	}
}

// ----------------------------------------------------------------
// Name:		Reset
// Description: None
// ----------------------------------------------------------------
void CCombFilter::Reset()
{
	m_BufferIndex = 0;

	if (m_pBuffers[0])
		NFoo::MemorySet(m_pBuffers[0], 0, 4 * m_BufferSize);
	
	if (m_pBuffers[1])
		NFoo::MemorySet(m_pBuffers[1], 0, 4 * m_BufferSize);
}

// ----------------------------------------------------------------
// Name:		Process
// Description: None
// ----------------------------------------------------------------
void CCombFilter::Process(int32 Input, int32 &rOutput)
{
	rOutput = m_pBuffers[0][m_BufferIndex];

	m_pBuffers[0][m_BufferIndex] = Input + (rOutput*m_Feedback>>8);

	if (++m_BufferIndex >= m_BufferSize)
		m_BufferIndex = 0;
}

// ----------------------------------------------------------------
// Name:		Process
// Description: None
// ----------------------------------------------------------------
void CCombFilter::Process(int32 LInput, int32 RInput, int32 &rLOutput, int32 &rROutput)
{
	rLOutput = m_pBuffers[0][m_BufferIndex];
	rROutput = m_pBuffers[1][m_BufferIndex];

	m_pBuffers[0][m_BufferIndex] = LInput;// + (rLOutput*m_Feedback>>8);
	m_pBuffers[1][m_BufferIndex] = RInput;// + (rROutput*m_Feedback>>8);

	if (++m_BufferIndex >= m_BufferSize)
		m_BufferIndex = 0;
}
