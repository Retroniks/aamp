// ----------------------------------------------------------------
// File: statefilter.cpp
// Reference: http://musicdsp.org/showone.php?id=23
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <foo/base/memory.h>
#include <foo/base/math.h>
#include <framework/audio/audioserver.h>
#include "statefilter.h"

using namespace NFramework;

const int32 PrecisionBits = 10;

#define DOUBLE_SAMPLED

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CStateFilter::CStateFilter()
{
	Reset();
	SetOutput(EOutput_Band);
	SetCutOffFrequency(1000);
	SetResonance(0);
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CStateFilter::CStateFilter(fp32 CutOff, EOutput Output)
{
	Reset();
	SetOutput(Output);
	SetCutOffFrequency(CutOff);
	SetResonance(0);
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CStateFilter::~CStateFilter()
{
}

// ----------------------------------------------------------------
// Name:		Reset
// Description: None
// ----------------------------------------------------------------
void CStateFilter::Reset()
{
	m_Low[0] = m_Low[1] = m_High[0] = m_High[1] = m_Band[0] = m_Band[1] = 0;
}

// ----------------------------------------------------------------
// Name:		SetOutput
// Description: None
// ----------------------------------------------------------------
void CStateFilter::SetOutput(EOutput Output)
{
	m_iSelectedOutput = Output << 1;
}

// ----------------------------------------------------------------
// Name:		SetCutOffFrequency
// Description: None
// ----------------------------------------------------------------
void CStateFilter::SetCutOffFrequency(fp32 CutOff)
{
	int32 SampleRate = CAudioServer::GetInstance().GetSoundFormat().m_SampleRate;

#ifdef DOUBLE_SAMPLED
	SampleRate <<= 1;
#endif

	m_F = (int32)((1 << PrecisionBits) * 2 * NFoo::sin(PI * CutOff / SampleRate));
}

// ----------------------------------------------------------------
// Name:		SetResonance
// Description: None
// ----------------------------------------------------------------
void CStateFilter::SetResonance(fp32 q)
{
	m_Q = int32(q * (1 << PrecisionBits));
}

// ----------------------------------------------------------------
// Name:		Process
// Description: None
// ----------------------------------------------------------------
void CStateFilter::Process(int32 Input, int32 &rOutput)
{
	m_Low[0] = m_Low[0] + (m_F*m_Band[0] >> PrecisionBits);
	m_High[0] = Input - m_Band[0] - m_Low[0] - (m_Q * m_Band[0] >> PrecisionBits);
	m_Band[0] = (m_F*m_High[0] >> PrecisionBits) + m_Band[0];
	m_Notch[0] = m_High[0] + m_Low[0];

#ifdef DOUBLE_SAMPLED
	m_Low[0] = m_Low[0] + (m_F*m_Band[0] >> PrecisionBits);
	m_High[0] = Input - m_Band[0] - m_Low[0] - (m_Q * m_Band[0] >> PrecisionBits);
	m_Band[0] = (m_F*m_High[0] >> PrecisionBits) + m_Band[0];
	m_Notch[0] = m_High[0] + m_Low[0];
#endif

	rOutput = (m_Low + m_iSelectedOutput)[0];
}

// ----------------------------------------------------------------
// Name:		Process
// Description: None
// ----------------------------------------------------------------
void CStateFilter::Process(int32 InputL, int32 InputR, int32 &rOutputL, int32 &rOutputR)
{
	m_Low[0] = m_Low[0] + (m_F*m_Band[0] >> PrecisionBits);
	m_Low[1] = m_Low[1] + (m_F*m_Band[1] >> PrecisionBits);
	m_High[0] = InputL - m_Band[0]- m_Low[0] - (m_Q * m_Band[0] >> PrecisionBits);
	m_High[1] = InputR - m_Band[1] - m_Low[1] - (m_Q * m_Band[1] >> PrecisionBits);
	m_Band[0] = (m_F*m_High[0] >> PrecisionBits) + m_Band[0];
	m_Band[1] = (m_F*m_High[1] >> PrecisionBits) + m_Band[1];
	m_Notch[0] = m_High[0] + m_Low[0];
	m_Notch[1] = m_High[1] + m_Low[1];

#ifdef DOUBLE_SAMPLED
	m_Low[0] = m_Low[0] + (m_F*m_Band[0] >> PrecisionBits);
	m_Low[1] = m_Low[1] + (m_F*m_Band[1] >> PrecisionBits);
	m_High[0] = InputL - m_Band[0]- m_Low[0] - (m_Q * m_Band[0] >> PrecisionBits);
	m_High[1] = InputR - m_Band[1] - m_Low[1] - (m_Q * m_Band[1] >> PrecisionBits);
	m_Band[0] = (m_F*m_High[0] >> PrecisionBits) + m_Band[0];
	m_Band[1] = (m_F*m_High[1] >> PrecisionBits) + m_Band[1];
	m_Notch[0] = m_High[0] + m_Low[0];
	m_Notch[1] = m_High[1] + m_Low[1];
#endif

	rOutputL = (m_Low + m_iSelectedOutput)[0];
	rOutputR = (m_Low + m_iSelectedOutput)[1];
}
