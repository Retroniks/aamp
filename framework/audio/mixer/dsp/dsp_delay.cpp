// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: dsp_delay.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/libc.h>
#include <framework/audio/audiodevice.h>
#include "dsp_delay.h"

using namespace NFramework;
using namespace NAudioKit;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CDelay
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CDelay::CDelay(CAudioDevice *pAudioDevice, int ms) : CMixerDSP(pAudioDevice)
{
	m_BufferIndex = 0;
	m_DelayMix = 96;
	m_Feedback = 64;

	m_pBuffers[0] = 0x0;
	m_pBuffers[1] = 0x0;

	// Allocate
	m_BufferSize = m_pAudioDevice->GetFramesFromTime(ms);

	if (m_pAudioDevice->GetFormat() == FMT_STEREO)
	{
		m_pBuffers[0] = new int32 [m_BufferSize];
		m_pBuffers[1] = new int32 [m_BufferSize];

		MemFill(m_pBuffers[0], 0, 4 * m_BufferSize);
		MemFill(m_pBuffers[1], 0, 4 * m_BufferSize);
	}
	else
		F_BREAKPOINT();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	~CDelay
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CDelay::~CDelay()
{
	F_SAFEARRAYDELETE(m_pBuffers[0]);
	F_SAFEARRAYDELETE(m_pBuffers[1]);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	IsDone
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CDelay::IsDone(int Position, int Length)
{
	return false;//Position - m_Delay >= Length;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Reset
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CDelay::Reset()
{
	m_BufferIndex = 0;
	MemFill(m_pBuffers[0], 0, 4 * m_BufferSize);

	if (m_pBuffers[1])
		MemFill(m_pBuffers[1], 0, 4 * m_BufferSize);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Process
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CDelay::Process(int32 Input, int32 &rOutput)
{
	int32 BufferOutput = m_pBuffers[0][m_BufferIndex];

	rOutput = Input + BufferOutput;

	m_pBuffers[0][m_BufferIndex] = (Input*m_DelayMix >> 8) + (BufferOutput*m_Feedback >> 8);
	m_BufferIndex = (m_BufferIndex + 1) % m_BufferSize;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Process
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CDelay::Process(int32 InputL, int32 InputR, int32 &rOutputL, int32 &rOutputR)
{
	int32 LBufferOutput = m_pBuffers[0][m_BufferIndex];
	int32 RBufferOutput = m_pBuffers[1][m_BufferIndex];

	rOutputL = InputL + LBufferOutput;
	rOutputR = InputR + RBufferOutput;

	m_pBuffers[0][m_BufferIndex] = (InputL*m_DelayMix >> 8) + (LBufferOutput*m_Feedback >> 8);
	m_pBuffers[1][m_BufferIndex] = (InputR*m_DelayMix >> 8) + (RBufferOutput*m_Feedback >> 8);
	m_BufferIndex = (m_BufferIndex + 1) % m_BufferSize;
}
