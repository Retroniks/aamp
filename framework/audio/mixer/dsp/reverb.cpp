// ----------------------------------------------------------------
// File: reverb.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include "reverb.h"

#ifdef NOT_WORKING

using namespace NFramework;
using namespace NAudioKit;

CFreeverb::CFreeverb()
{
	freeverb.setdry(0.5f);
//	freeverb.setroomsize(0.6f);
}

// ----------------------------------------------------------------
// Function:	IsDone
// Description: None
// ----------------------------------------------------------------
bool CFreeverb::IsDone(int Position, int Length)
{
	return false;
}

// ----------------------------------------------------------------
// Function:	Reset
// Description: None
// ----------------------------------------------------------------
void CFreeverb::Reset()
{
}

// ----------------------------------------------------------------
// Function:	Process
// Description: None
// ----------------------------------------------------------------
void CFreeverb::Process(int32 Input, int32 &rOutput)
{
}

// ----------------------------------------------------------------
// Function:	Process
// Description: None
// ----------------------------------------------------------------
void CFreeverb::Process(int32 InputL, int32 InputR, int32 &rOutputL, int32 &rOutputR)
{
	fp32 inputL = fp32(InputL) / 0x10000;
	fp32 inputR = fp32(InputR) / 0x10000;
	fp32 outputL;
	fp32 outputR;

	freeverb.processreplace(&inputL, &inputR, &outputL, &outputR, 1, 1);

    rOutputL = int(0x10000 * outputL);
	rOutputR = int(0x10000 * outputR);
}



// ----------------------------------------------------------------
// Function:	None
// Description: None
// ----------------------------------------------------------------
CReverb::CReverb()
{
	m_CombFilters[0].AllocateBuffers(25.3061f);
	m_CombFilters[1].AllocateBuffers(26.9388f);
	m_CombFilters[2].AllocateBuffers(28.9569f);
	m_CombFilters[3].AllocateBuffers(30.7483f);
	m_CombFilters[4].AllocateBuffers(32.2449f);
	m_CombFilters[5].AllocateBuffers(33.8095f);
	m_CombFilters[6].AllocateBuffers(35.3061f);
	m_CombFilters[7].AllocateBuffers(36.6667f);

//	for (int i = 1; i <= 8; i++)
//		m_CombFilters[i-1].AllocateBuffers(50 * i / 8);

	m_AllPassFilters[0].AllocateBuffers(3*12.6077f);
	m_AllPassFilters[1].AllocateBuffers(3*10.0000f);
	m_AllPassFilters[2].AllocateBuffers(3*7.7324f);
	m_AllPassFilters[3].AllocateBuffers(2*5.1020f);

	m_AllPassFilters[0].SetFeedback(0.0f);
	m_AllPassFilters[1].SetFeedback(0.0f);
	m_AllPassFilters[2].SetFeedback(0.0f);
	m_AllPassFilters[3].SetFeedback(0.0f);
}

// ----------------------------------------------------------------
// Function:	None
// Description: None
// ----------------------------------------------------------------
CReverb::~CReverb()
{
}

// ----------------------------------------------------------------
// Function:	IsDone
// Description: None
// ----------------------------------------------------------------
bool CReverb::IsDone(int Position, int Length)
{
	return false;
}

// ----------------------------------------------------------------
// Function:	Reset
// Description: None
// ----------------------------------------------------------------
void CReverb::Reset()
{
	for (int i = 0; i < NumCombs; i++)
		m_CombFilters[i].Reset();

	for (int i = 0; i < NumAllPasses; i++)
		m_AllPassFilters[i].Reset();
}

// ----------------------------------------------------------------
// Function:	Update
// Description: None
// ----------------------------------------------------------------
void CReverb::Update()
{
	for (int i = 0; i < NumCombs; i++)
		m_CombFilters[i].SetFeedback(0.5f);
}

// ----------------------------------------------------------------
// Function:	SetDry
// Description: None
// ----------------------------------------------------------------
void CReverb::SetDry(fp32 Dry)
{
	Update();
}

// ----------------------------------------------------------------
// Function:	SetWet
// Description: None
// ----------------------------------------------------------------
void CReverb::SetWet(fp32 Wet)
{
	Update();
}

// ----------------------------------------------------------------
// Function:	SetDamp
// Description: None
// ----------------------------------------------------------------
void CReverb::SetDamp(fp32 Damp)
{
	Update();
}

// ----------------------------------------------------------------
// Function:	SetWidth
// Description: None
// ----------------------------------------------------------------
void CReverb::SetWidth(fp32 Width)
{
	m_Width = Width;
	Update();
}

// ----------------------------------------------------------------
// Function:	SetRoomSize
// Description: None
// ----------------------------------------------------------------
void CReverb::SetRoomSize(fp32 RoomSize)
{
	Update();
}

// ----------------------------------------------------------------
// Function:	Process
// Description: None
// ----------------------------------------------------------------
void CReverb::Process(int32 Input, int32 &rOutput)
{
}

// ----------------------------------------------------------------
// Function:	Process
// Description: None
// ----------------------------------------------------------------
void CReverb::Process(int32 InputL, int32 InputR, int32 &rOutputL, int32 &rOutputR)
{
	int32 LOutput = 0, ROutput = 0, LTemp = 0, RTemp = 0;

	int32 LInputScaled = InputL >> 3;
	int32 RInputScaled = InputR >> 3;

	// Comb Filters in parallel
	for (int i = 0; i < NumCombs; i++)
	{
		m_CombFilters[i].Process(LInputScaled, RInputScaled, LTemp, RTemp);
		LOutput = LOutput + LTemp;
		ROutput = ROutput + RTemp;
	}

	// All-Pass Filters in serial
	for (int i = 0; i < NumAllPasses; i++)
	{
		m_AllPassFilters[i].Process(LOutput, ROutput, LTemp, RTemp);
		LOutput = LOutput + LTemp;
		ROutput = ROutput + RTemp;
	}

	rOutputL = LOutput;
	rOutputR = ROutput;
}

#endif
