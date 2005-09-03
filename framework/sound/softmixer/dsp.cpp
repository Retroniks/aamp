// ----------------------------------------------------------------
// File: dspeffect.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <foo/base/memory.h>
#include <framework/sound/soundserver.h>
#include "dsp.h"

using namespace NFramework;
/*
// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CCombFilter::CCombFilter()
{
	m_BufferIndex = 0;
	m_FilterStore = 0;
	m_BufferSize = ISoundServer::Instance().GetBufferSizeForTime(200);
	m_pBuffer = new int32 [m_BufferSize];

	NFoo::MemorySet(m_pBuffer, 0, 4 * m_BufferSize);;

	SetDamp(64);
	SetFeedback(128);
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CCombFilter::~CCombFilter()
{
	SafeArrayDelete(m_pBuffer);
}

// ----------------------------------------------------------------
// Name:		SetDamp
// Description: None
// ----------------------------------------------------------------
void CCombFilter::SetDamp(int Damp)
{
	m_Damp0 = Damp;
	m_Damp1 = 256 - Damp;
}

// ----------------------------------------------------------------
// Name:		IsDone
// Description: None
// ----------------------------------------------------------------
bool CCombFilter::IsDone(int Position, int Length)
{
	return false;//Position - m_Delay >= Length;
}

// ----------------------------------------------------------------
// Name:		Reset
// Description: None
// ----------------------------------------------------------------
void CCombFilter::Reset()
{
	m_BufferIndex = 0;
	m_FilterStore = 0;

	NFoo::MemorySet(m_pBuffer, 0, 4 * m_BufferSize);;
}

// ----------------------------------------------------------------
// Name:		Process
// Description: None
// ----------------------------------------------------------------
int32 CCombFilter::Process(int16 Input)
{
	int32 Output = m_pBuffer[m_BufferIndex];

	m_FilterStore = (Output*m_Damp0 >> 8) + (m_FilterStore*m_Damp1 >> 8);

	m_pBuffer[m_BufferIndex] = Input + (m_FilterStore*m_Feedback >> 8);

	if (++m_BufferIndex >= m_BufferSize)
		m_BufferIndex = 0;

	return Output;
}







// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CAllPassFilter::CAllPassFilter()
{
	m_BufferIndex = 0;
	m_BufferSize = ISoundServer::Instance().GetBufferSizeForTime(200);
	m_pBuffer = new int32 [m_BufferSize];

	NFoo::MemorySet(m_pBuffer, 0, 4 * m_BufferSize);;

	SetFeedback(190);
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CAllPassFilter::~CAllPassFilter()
{
	SafeArrayDelete(m_pBuffer);
}

// ----------------------------------------------------------------
// Name:		IsDone
// Description: None
// ----------------------------------------------------------------
bool CAllPassFilter::IsDone(int Position, int Length)
{
	return false;//Position - m_Delay >= Length;
}

// ----------------------------------------------------------------
// Name:		Reset
// Description: None
// ----------------------------------------------------------------
void CAllPassFilter::Reset()
{
	m_BufferIndex = 0;
	NFoo::MemorySet(m_pBuffer, 0, 4 * m_BufferSize);;
}

// ----------------------------------------------------------------
// Name:		Process
// Description: None
// ----------------------------------------------------------------
int32 CAllPassFilter::Process(int16 Input)
{
	int32 BufOut = m_pBuffer[m_BufferIndex];
	int32 Output = -Input + BufOut;

	m_pBuffer[m_BufferIndex] = Input + (BufOut*m_Feedback >> 8);

	if (++m_BufferIndex >= m_BufferSize)
		m_BufferIndex = 0;

	return Output;
}



*/

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CDelay::CDelay()
{
	m_BufferIndex = 0;
	m_BufferSize = ISoundServer::Instance().GetBufferSizeForTime(1000);

	if (ISoundServer::Instance().SoundFormat().m_Channels == 1)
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

	m_DelayMix = 64;
	m_Feedback = 16;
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
	
	if (m_pBuffers[0])
		NFoo::MemorySet(m_pBuffers[0], 0, 4 * m_BufferSize);;
	
	if (m_pBuffers[1])
		NFoo::MemorySet(m_pBuffers[1], 0, 4 * m_BufferSize);;
}

// ----------------------------------------------------------------
// Name:		Process
// Description: None
// ----------------------------------------------------------------
void CDelay::Process(int32 Input, int32 &Output)
{
	int32 BufferOutput = m_pBuffers[0][m_BufferIndex];
	Output = Input + BufferOutput;
	m_pBuffers[0][m_BufferIndex] = (Input*m_DelayMix >> 8) + (BufferOutput*m_Feedback >> 8);

	if (++m_BufferIndex >= m_BufferSize)
		m_BufferIndex = 0;
}

// ----------------------------------------------------------------
// Name:		Process
// Description: None
// ----------------------------------------------------------------
void CDelay::Process(int32 LInput, int32 RInput, int32 &LOutput, int32 &ROutput)
{
	int32 LBufferOutput = m_pBuffers[0][m_BufferIndex];
	int32 RBufferOutput = m_pBuffers[1][m_BufferIndex];

	LOutput = LInput + LBufferOutput;
	ROutput = RInput + RBufferOutput;

	m_pBuffers[0][m_BufferIndex] = (LInput*m_DelayMix >> 8) + (LBufferOutput*m_Feedback >> 8);
	m_pBuffers[1][m_BufferIndex] = (RInput*m_DelayMix >> 8) + (RBufferOutput*m_Feedback >> 8);

	if (++m_BufferIndex >= m_BufferSize)
		m_BufferIndex = 0;
}
