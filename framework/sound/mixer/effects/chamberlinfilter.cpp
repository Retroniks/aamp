// ----------------------------------------------------------------
// File: chamberlinfilter.cpp
// Reference: http://musicdsp.org/showone.php?id=23
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <foo/base/memory.h>
#include <foo/base/math.h>
#include <framework/sound/soundserver.h>
#include "chamberlinfilter.h"

using namespace NFramework;

const int32 PrecisionBits = 10;

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CChamberlinFilter::CChamberlinFilter()
{
	Reset();
	SetOutput(EOutput_Band);
	SetCutOffFrequency(1000);
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CChamberlinFilter::CChamberlinFilter(fp32 CutOff, EOutput Output)
{
	Reset();
	SetOutput(Output);
	SetCutOffFrequency(CutOff);
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CChamberlinFilter::~CChamberlinFilter()
{
}

// ----------------------------------------------------------------
// Name:		Reset
// Description: None
// ----------------------------------------------------------------
void CChamberlinFilter::Reset()
{
	m_Low[0] = m_Low[1] = m_High[0] = m_High[1] = m_Band[0] = m_Band[1] = 0;
}

// ----------------------------------------------------------------
// Name:		SetOutput
// Description: None
// ----------------------------------------------------------------
void CChamberlinFilter::SetOutput(EOutput Output)
{
	m_iSelectedOutput = Output << 1;
}

// ----------------------------------------------------------------
// Name:		SetCutOffFrequency
// Description: None
// ----------------------------------------------------------------
void CChamberlinFilter::SetCutOffFrequency(fp32 CutOff)
{
	int32 SampleRate = ISoundServer::GetInstance().GetSoundFormat().m_SampleRate;
	f = (int32)((1 << PrecisionBits) * 2 * NFoo::sin(PI * CutOff / (2*SampleRate)));
}

// ----------------------------------------------------------------
// Name:		Process
// Description: None
// ----------------------------------------------------------------
void CChamberlinFilter::Process(int32 Input, int32 &rOutput)
{
	m_Low[0] = m_Low[0] + (f*m_Band[0] >> PrecisionBits);
	m_High[0] = Input - m_Band[0] - m_Low[0];
	m_Band[0] = (f*m_High[0] >> PrecisionBits) + m_Band[0];
	m_Notch[0] = m_High[0] + m_Low[0];

	rOutput = (m_Low + m_iSelectedOutput)[0];
}

// ----------------------------------------------------------------
// Name:		Process
// Description: None
// ----------------------------------------------------------------
void CChamberlinFilter::Process(int32 LInput, int32 RInput, int32 &rLOutput, int32 &rROutput)
{
	m_Low[0] = m_Low[0] + (f*m_Band[0] >> PrecisionBits);
	m_Low[1] = m_Low[1] + (f*m_Band[1] >> PrecisionBits);
	m_High[0] = LInput - m_Band[0]- m_Low[0];
	m_High[1] = RInput - m_Band[1] - m_Low[1];
	m_Band[0] = (f*m_High[0] >> PrecisionBits) + m_Band[0];
	m_Band[1] = (f*m_High[1] >> PrecisionBits) + m_Band[1];
	m_Notch[0] = m_High[0] + m_Low[0];
	m_Notch[1] = m_High[1] + m_Low[1];

	m_Low[0] = m_Low[0] + (f*m_Band[0] >> PrecisionBits);
	m_Low[1] = m_Low[1] + (f*m_Band[1] >> PrecisionBits);
	m_High[0] = LInput - m_Band[0]- m_Low[0];
	m_High[1] = RInput - m_Band[1] - m_Low[1];
	m_Band[0] = (f*m_High[0] >> PrecisionBits) + m_Band[0];
	m_Band[1] = (f*m_High[1] >> PrecisionBits) + m_Band[1];
	m_Notch[0] = m_High[0] + m_Low[0];
	m_Notch[1] = m_High[1] + m_Low[1];

	rLOutput = (m_Low + m_iSelectedOutput)[0];
	rROutput = (m_Low + m_iSelectedOutput)[1];
}
