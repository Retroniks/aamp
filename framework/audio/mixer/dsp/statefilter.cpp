// ----------------------------------------------------------------
// File: statefilter.cpp
// Reference: http://musicdsp.org/showone.php?id=23
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/libc.h>
#include <framework/audio/audiodevice.h>
#include "statefilter.h"

using namespace NFramework;
using namespace NAudioKit;

const int32 PrecisionBits = 10;

#define DOUBLE_SAMPLED

// ----------------------------------------------------------------
// Function:	CStateFilter
// Description: None
// ----------------------------------------------------------------
CStateFilter::CStateFilter(CAudioDevice *pAudioDevice) : CMixerDSP(pAudioDevice)
{
	Reset();
	SetFilter(FILTER_BANDPASS);
	SetCutOffFrequency(1000);
	SetResonance(0);
}

// ----------------------------------------------------------------
// Function:	CStateFilter
// Description: None
// ----------------------------------------------------------------
CStateFilter::CStateFilter(CAudioDevice *pAudioDevice, fp32 CutOffFrequency, EFilter Filter) : CMixerDSP(pAudioDevice)
{
	Reset();
	SetFilter(Filter);
	SetCutOffFrequency(CutOffFrequency);
	SetResonance(0);
}

// ----------------------------------------------------------------
// Function:	~CStateFilter
// Description: None
// ----------------------------------------------------------------
CStateFilter::~CStateFilter()
{
}

// ----------------------------------------------------------------
// Function:	Reset
// Description: None
// ----------------------------------------------------------------
void CStateFilter::Reset()
{
	m_Low[0] = m_Low[1] = m_High[0] = m_High[1] = m_Band[0] = m_Band[1] = 0;
}

// ----------------------------------------------------------------
// Function:	SetFilter
// Description: None
// ----------------------------------------------------------------
void CStateFilter::SetFilter(EFilter Filter)
{
	m_iSelectedOutput = Filter << 1;
}

// ----------------------------------------------------------------
// Function:	SetCutOffFrequency
// Description: None
// ----------------------------------------------------------------
void CStateFilter::SetCutOffFrequency(fp32 CutOff)
{
	int32 SampleRate = m_pAudioDevice->GetSampleRate();

#ifdef DOUBLE_SAMPLED
	SampleRate <<= 1;
#endif

	m_F = (int32)((1 << PrecisionBits) * 2 * Sin(FP32_PI * CutOff / SampleRate));
}

// ----------------------------------------------------------------
// Function:	SetResonance
// Description: None
// ----------------------------------------------------------------
void CStateFilter::SetResonance(fp32 q)
{
	m_Q = int32(q * (1 << PrecisionBits));
}

// ----------------------------------------------------------------
// Function:	Process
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
// Function:	Process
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
