// ----------------------------------------------------------------
// File: delay.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <foo/base/memory.h>
#include <framework/audio/audioserver.h>
#include "delay.h"

using namespace NFramework;

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CDelay::CDelay(int ms)
{
	m_BufferIndex = 0;
	m_DelayMix = 64;
	m_Feedback = 64;

	m_pBuffers[0] = 0x0;
	m_pBuffers[1] = 0x0;

	// Allocate
	m_BufferSize = CAudioServer::GetInstance().GetBufferSizeForTime( fp32(ms) );

	if (CAudioServer::GetInstance().GetSoundFormat().m_FormatChannels == 1)
	{
		m_pBuffers[0] = new int32 [m_BufferSize];

		NFoo::MemorySet(m_pBuffers[0], 0, 4 * m_BufferSize);;
	}
	else
	{
		m_pBuffers[0] = new int32 [m_BufferSize];
		m_pBuffers[1] = new int32 [m_BufferSize];

		NFoo::MemorySet(m_pBuffers[0], 0, 4 * m_BufferSize);
		NFoo::MemorySet(m_pBuffers[1], 0, 4 * m_BufferSize);
	}
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CDelay::~CDelay()
{
	SafeArrayDelete(m_pBuffers[0]);
	SafeArrayDelete(m_pBuffers[1]);
}

// ----------------------------------------------------------------
// Name:		IsDone
// Description: None
// ----------------------------------------------------------------
bool CDelay::IsDone(int Position, int Length)
{
	return false;//Position - m_Delay >= Length;
}

// ----------------------------------------------------------------
// Name:		Reset
// Description: None
// ----------------------------------------------------------------
void CDelay::Reset()
{
	m_BufferIndex = 0;
	NFoo::MemorySet(m_pBuffers[0], 0, 4 * m_BufferSize);

	if (m_pBuffers[1])
		NFoo::MemorySet(m_pBuffers[1], 0, 4 * m_BufferSize);
}

// ----------------------------------------------------------------
// Name:		Process
// Description: None
// ----------------------------------------------------------------
void CDelay::Process(int32 Input, int32 &rOutput)
{
	int32 BufferOutput = m_pBuffers[0][m_BufferIndex];

	rOutput = Input + BufferOutput;

	m_pBuffers[0][m_BufferIndex] = (Input*m_DelayMix >> 8) + (BufferOutput*m_Feedback >> 8);
	m_BufferIndex = (m_BufferIndex + 1) % m_BufferSize;
}

// ----------------------------------------------------------------
// Name:		Process
// Description: None
// ----------------------------------------------------------------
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
