// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: dsp_foldbackdistortion.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include "dsp_foldbackdistortion.h"

using namespace NFramework;
using namespace NAudioKit;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CFoldBackDistortion
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CFoldBackDistortion::CFoldBackDistortion(CAudioDevice *pAudioDevice, int Threshold) : CMixerDSP(pAudioDevice)
{
	m_Threshold = Threshold;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Process
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CFoldBackDistortion::Process(int32 Input, int32 &rOutput)
{
	if (Input > m_Threshold)
		rOutput = m_Threshold*2 - Input;
	else if (Input < -m_Threshold)
		rOutput = -m_Threshold*2 - Input;
	else
		rOutput = Input;
}
/*
int32 DoCubicAmp(int32 Input)
{
	fp32 fInput = fp32(Input) / 0x8000;

	if (Input < 0)
	{
		fp32 Temp = fInput + 1;
		return 0x8000 * (Temp * Temp * Temp - 1);
	}
	else
	{
		fp32 Temp = fInput - 1;
		return 0x8000 * (Temp * Temp * Temp + 1);
	}
}
*/
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Process
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CFoldBackDistortion::Process(int32 InputL, int32 InputR, int32 &rOutputL, int32 &rOutputR)
{
	if (InputL > m_Threshold)
		rOutputL = m_Threshold*2 - InputL;
	else if (InputL < -m_Threshold)
		rOutputL = -m_Threshold*2 - InputL;
	else
		rOutputL = InputL;

	if (InputR > m_Threshold)
		rOutputR = m_Threshold*2 - InputR;
	else if (InputR < -m_Threshold)
		rOutputR = -m_Threshold*2 - InputR;
	else
		rOutputR = InputR;
}
