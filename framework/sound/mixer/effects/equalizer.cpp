// ----------------------------------------------------------------
// File: equalizer.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include "equalizer.h"

using namespace NFramework;

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CEqualizer::CEqualizer()
{
	int16 aBandFreqs[10] = { 60, 170, 310, 600, 1000, 3000, 6000, 12000, 14000, 16000 };

	for (int i = 0; i < 10; i++)
	{
		m_aBand[i].SetOutput(CChamberlinFilter::EOutput_Band);
		m_aBand[i].SetCutOffFrequency(aBandFreqs[i]);

		m_aBandLevel[i] = 0;
	}

//	m_aFactors[5] = -256;
}

// ----------------------------------------------------------------
// Name:		SetBandLevel
// Description: None
// ----------------------------------------------------------------
void CEqualizer::SetBandLevel(int Index, int Level)
{
	Assert(Index >= 0 && Index < 10);

	m_aBandLevel[Index] = Level;
}

// ----------------------------------------------------------------
// Name:		Reset
// Description: None
// ----------------------------------------------------------------
void CEqualizer::Reset()
{
	for (int i = 0; i < 10; i++)
		m_aBand[i].Reset();
}

// ----------------------------------------------------------------
// Name:		Process
// Description: None
// ----------------------------------------------------------------
void CEqualizer::Process(int32 Input, int32 &rOutput)
{
	int32 EqOutput = 0;
	int32 FilterOutput;

	for (int i = 0; i < 10; i++)
	{
		m_aBand[i].Process(Input, FilterOutput);
		EqOutput += m_aBandLevel[i] * FilterOutput >> 8;
	}	

	rOutput = Input + EqOutput;
}

// ----------------------------------------------------------------
// Name:		Process
// Description: None
// ----------------------------------------------------------------
void CEqualizer::Process(int32 LInput, int32 RInput, int32 &rLOutput, int32 &rROutput)
{
	int32 FilterOutput[2];

	rLOutput = LInput;
	rROutput = RInput;

	for (int i = 0; i < 10; i++)
	{
		m_aBand[i].Process(LInput, RInput, FilterOutput[0], FilterOutput[1]);
		rLOutput += m_aBandLevel[i] * FilterOutput[0] >> 8;
		rROutput += m_aBandLevel[i] * FilterOutput[1] >> 8;
	}	
}

/*
// ----------------------------------------------------------------
// Name:		ProcessStereoBuffer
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
