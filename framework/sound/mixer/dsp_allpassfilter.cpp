// ----------------------------------------------------------------
// File: dsp_allpassfilter.cpp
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
CAllPassFilter::CAllPassFilter()
{
	m_BufferIndex = 0;
	m_pBuffers[0] = 0x0;
	m_pBuffers[1] = 0x0;

	SetFeedback(0.5f);
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CAllPassFilter::~CAllPassFilter()
{
	SafeArrayDelete(m_pBuffers[0]);
	SafeArrayDelete(m_pBuffers[1]);
}

// ----------------------------------------------------------------
// Name:		AllocateBuffers
// Description: None
// ----------------------------------------------------------------
void CAllPassFilter::AllocateBuffers(fp32 ms)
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
void CAllPassFilter::Reset()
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
void CAllPassFilter::Process(int32 Input, int32 &rOutput)
{
	int32 BufferOutput = m_pBuffers[0][m_BufferIndex];
	
	rOutput = -Input + BufferOutput;

	m_pBuffers[0][m_BufferIndex] = Input + (BufferOutput*m_Feedback>>8);

	if (++m_BufferIndex >= m_BufferSize)
		m_BufferIndex = 0;
}

// ----------------------------------------------------------------
// Name:		Process
// Description: None
// ----------------------------------------------------------------
void CAllPassFilter::Process(int32 LInput, int32 RInput, int32 &rLOutput, int32 &rROutput)
{
	int32 LTemp = m_pBuffers[0][m_BufferIndex];
	int32 RTemp = m_pBuffers[1][m_BufferIndex];

	m_pBuffers[0][m_BufferIndex] = (LTemp*m_Feedback>>8) + LInput;
	m_pBuffers[1][m_BufferIndex] = (RTemp*m_Feedback>>8) + RInput;

	rLOutput = LTemp - (m_pBuffers[0][m_BufferIndex]*m_Feedback>>8);
	rROutput = RTemp - (m_pBuffers[1][m_BufferIndex]*m_Feedback>>8);

	if (++m_BufferIndex >= m_BufferSize)
		m_BufferIndex = 0;
}
