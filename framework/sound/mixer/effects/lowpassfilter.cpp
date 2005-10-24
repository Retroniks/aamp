// ----------------------------------------------------------------
// File: lowpassfilter.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <foo/base/memory.h>
#include <framework/sound/soundserver.h>
#include "lowpassfilter.h"

using namespace NFramework;

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CLowPassFilter::CLowPassFilter(int32 Freq)
{
	Reset();	
	SetCutOffFrequency(Freq);
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CLowPassFilter::~CLowPassFilter()
{
}

// ----------------------------------------------------------------
// Name:		IsDone
// Description: None
// ----------------------------------------------------------------
bool CLowPassFilter::IsDone(int Position, int Length)
{
	return true;
}

// ----------------------------------------------------------------
// Name:		Reset
// Description: None
// ----------------------------------------------------------------
void CLowPassFilter::Reset()
{
	m_PrevL = m_PrevR = 0;
}

// ----------------------------------------------------------------
// Name:		SetCutOffFrequency
// Description: None
// ----------------------------------------------------------------
void CLowPassFilter::SetCutOffFrequency(int32 Freq)
{
	fp64 t  = 1.0 / ISoundServer::GetInstance().GetSoundFormat().m_SampleRate;
	fp64 rc = 1.732050807 / (2.0 * PI * Freq);

	m_A = t / (t + rc);
	m_B = rc / (t + rc);
}

// ----------------------------------------------------------------
// Name:		Process
// Description: None
// ----------------------------------------------------------------
void CLowPassFilter::Process(int32 Input, int32 &rOutput)
{
	rOutput = int32(m_A * Input + m_B * m_PrevL);
	m_PrevL = rOutput;
}

// ----------------------------------------------------------------
// Name:		Process
// Description: None
// ----------------------------------------------------------------
void CLowPassFilter::Process(int32 LInput, int32 RInput, int32 &rLOutput, int32 &rROutput)
{
	rLOutput = int32(m_A * LInput + m_B * m_PrevL);
	rROutput = int32(m_A * RInput + m_B * m_PrevR);

	m_PrevL = rLOutput;
	m_PrevR = rROutput;
}
