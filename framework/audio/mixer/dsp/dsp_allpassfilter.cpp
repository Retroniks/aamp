// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: allpassfilter.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifdef FIXME

#include <framework/base/libc.h>
#include <framework/audio/audiodevice.h>
#include "reverb.h"

using namespace NFramework;
using namespace NAudioKit;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CAllPassFilter
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CAllPassFilter::CAllPassFilter()
{
	m_BufferIndex = 0;
	m_pBuffers[0] = 0x0;
	m_pBuffers[1] = 0x0;

	SetFeedback(0.5f);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	~CAllPassFilter
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CAllPassFilter::~CAllPassFilter()
{
	F_SAFEARRAYDELETE(m_pBuffers[0]);
	F_SAFEARRAYDELETE(m_pBuffers[1]);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AllocateBuffers
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CAllPassFilter::AllocateBuffers(CAudioDevice *pAudioDevice, fp32 ms)
{
	m_BufferSize = pAudioDevice->GetFramesFromTime(ms);

	if (pAudioDevice->GetStreamFormat().m_NumChannels == 1)
	{
		m_pBuffers[0] = new int32 [m_BufferSize];
		m_pBuffers[1] = 0x0;

		MemFill(m_pBuffers[0], 0, 4 * m_BufferSize);
	}
	else
	{
		m_pBuffers[0] = new int32 [m_BufferSize];
		m_pBuffers[1] = new int32 [m_BufferSize];

		MemFill(m_pBuffers[0], 0, 4 * m_BufferSize);
		MemFill(m_pBuffers[1], 0, 4 * m_BufferSize);
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Reset
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CAllPassFilter::Reset()
{
	m_BufferIndex = 0;

	if (m_pBuffers[0])
		MemFill(m_pBuffers[0], 0, 4 * m_BufferSize);
	
	if (m_pBuffers[1])
		MemFill(m_pBuffers[1], 0, 4 * m_BufferSize);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Process
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CAllPassFilter::Process(int32 Input, int32 &rOutput)
{
	int32 BufferOutput = m_pBuffers[0][m_BufferIndex];
	
	rOutput = -Input + BufferOutput;

	m_pBuffers[0][m_BufferIndex] = Input + (BufferOutput*m_Feedback>>8);

	if (++m_BufferIndex >= m_BufferSize)
		m_BufferIndex = 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Process
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CAllPassFilter::Process(int32 InputL, int32 InputR, int32 &rOutputL, int32 &rOutputR)
{
	int32 LTemp = m_pBuffers[0][m_BufferIndex];
	int32 RTemp = m_pBuffers[1][m_BufferIndex];

	m_pBuffers[0][m_BufferIndex] = (LTemp*m_Feedback>>8) + InputL;
	m_pBuffers[1][m_BufferIndex] = (RTemp*m_Feedback>>8) + InputR;

	rOutputL = LTemp - (m_pBuffers[0][m_BufferIndex]*m_Feedback>>8);
	rOutputR = RTemp - (m_pBuffers[1][m_BufferIndex]*m_Feedback>>8);

	if (++m_BufferIndex >= m_BufferSize)
		m_BufferIndex = 0;
}
#endif
