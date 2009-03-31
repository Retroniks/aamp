// ----------------------------------------------------------------
// File: equalizer.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include "equalizer.h"

using namespace NFramework;
using namespace NAudioKit;

// ----------------------------------------------------------------
// Function:	CEqualizer
// Description: None
// ----------------------------------------------------------------
CEqualizer::CEqualizer(CAudioDevice *pAudioDevice) : CMixerDSP(pAudioDevice)
{
	int16 aBandFreqs[10] = { 60, 170, 310, 600, 1000, 3000, 6000, 12000, 14000, 16000 };

	for (int i = 0; i < 10; i++)
	{
		m_aBand[i] = new CStateFilter(pAudioDevice);
		m_aBand[i]->SetFilter(CStateFilter::FILTER_BANDPASS);
		m_aBand[i]->SetCutOffFrequency(aBandFreqs[i]);

		m_aBandGain[i] = 0;
	}
}

// ----------------------------------------------------------------
// Function:	~CEqualizer
// Description: None
// ----------------------------------------------------------------
CEqualizer::~CEqualizer()
{
	for (int i = 0; i < 10; i++)
		delete m_aBand[i];
}

// ----------------------------------------------------------------
// Function:	SetBandLevel
// Description: None
// ----------------------------------------------------------------
void CEqualizer::SetBandGain(int Index, int Level)
{
	FW_ASSERT(Index >= 0 && Index < 10);

	m_aBandGain[Index] = Level;
}

// ----------------------------------------------------------------
// Function:	Reset
// Description: None
// ----------------------------------------------------------------
void CEqualizer::Reset()
{
	for (int i = 0; i < 10; i++)
		m_aBand[i]->Reset();
}

// ----------------------------------------------------------------
// Function:	Process
// Description: None
// ----------------------------------------------------------------
void CEqualizer::Process(int32 Input, int32 &rOutput)
{
	int32 FilterOutput;

	rOutput = Input;

	for (int i = 0; i < 10; i++)
	{
		m_aBand[i]->Process(Input, FilterOutput);
		rOutput += m_aBandGain[i] * FilterOutput >> 8;
	}	
}

// ----------------------------------------------------------------
// Function:	Process
// Description: None
// ----------------------------------------------------------------
void CEqualizer::Process(int32 InputL, int32 InputR, int32 &rOutputL, int32 &rOutputR)
{
	int32 FilterOutput[2];

	rOutputL = InputL;
	rOutputR = InputR;

	for (int i = 0; i < 10; i++)
	{
		m_aBand[i]->Process(InputL, InputR, FilterOutput[0], FilterOutput[1]);
		rOutputL += m_aBandGain[i] * FilterOutput[0] >> 8;
		rOutputR += m_aBandGain[i] * FilterOutput[1] >> 8;
	}	
}

/*
// ----------------------------------------------------------------
// Function:	ProcessStereoBuffer
// Description: None
// ----------------------------------------------------------------
void CEqualizer::ProcessStereoBuffer(int32 *pBuffer, int32 Length)
{
	int32 FilterOutput[2];
	int32 In[2], Out[2]

	for (int s = 0; s < Length; s += 2)
	{
		Out[0] = In[0] = pBuffer[s];
		Out[1] = In[1] = pBuffer[s+1];

		for (int i = 0; i < 10; i++)
		{
			m_aBands[i].Process(In[0], In[1], Out[0], Out[1]);
			Out[0] += m_aFactors[i] * FilterOutput[0] >> 8;
			Out[1] += m_aFactors[i] * FilterOutput[1] >> 8;
		}
	}
}
*/
