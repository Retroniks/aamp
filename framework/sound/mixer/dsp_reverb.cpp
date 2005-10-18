// ----------------------------------------------------------------
// File: dsp_reverb.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <foo/base/memory.h>
#include <framework/sound/soundserver.h>
#include "dsp.h"

using namespace NFramework;

const fp32 ScaleWet = 3;
const fp32 ScaleDry = 2;
const fp32 ScaleDamp = 0.4f;
const fp32 ScaleRoom = 0.28f;
const fp32 OffsetRoom = 0.7f;

// ----------------------------------------------------------------
// Name:		None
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

	m_AllPassFilters[0].AllocateBuffers(12.6077f);
	m_AllPassFilters[1].AllocateBuffers(10.0000f);
	m_AllPassFilters[2].AllocateBuffers(7.7324f);
	m_AllPassFilters[3].AllocateBuffers(5.1020f);

	m_AllPassFilters[0].SetFeedback(128);
	m_AllPassFilters[1].SetFeedback(128);
	m_AllPassFilters[2].SetFeedback(128);
	m_AllPassFilters[3].SetFeedback(128);

	SetDry(0.0f);
	SetWet(1.0f / ScaleWet);
	SetDamp(0.5f);
	SetWidth(1.0f);
	SetRoomSize(0.5f);
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CReverb::~CReverb()
{
}

// ----------------------------------------------------------------
// Name:		IsDone
// Description: None
// ----------------------------------------------------------------
bool CReverb::IsDone(int Position, int Length)
{
	return false;
}

// ----------------------------------------------------------------
// Name:		Reset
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
// Name:		Update
// Description: None
// ----------------------------------------------------------------
void CReverb::Update()
{
	m_Wet0 = m_Wet*(m_Width/2 + 0.5f);
	m_Wet1 = m_Wet*((1-m_Width)/2);

	for (int i = 0; i < NumCombs; i++)
	{
		m_CombFilters[i].SetFeedback(int(256 * m_RoomSize));
		m_CombFilters[i].SetDamp(int(256 * m_Damp));
	}

	/*
	m_Wet0 = 0.5f;
	m_Wet1 = 0.5f;

	for (int i = 0; i < NumCombs; i++)
	{
		m_CombFilters[i].SetFeedback(128);
		m_CombFilters[i].SetDamp(127);
	}*/
}

// ----------------------------------------------------------------
// Name:		SetDry
// Description: None
// ----------------------------------------------------------------
void CReverb::SetDry(fp32 Dry)
{
	m_Dry = Dry * ScaleDry;
	Update();
}

// ----------------------------------------------------------------
// Name:		SetWet
// Description: None
// ----------------------------------------------------------------
void CReverb::SetWet(fp32 Wet)
{
	m_Wet = Wet * ScaleWet;
	Update();
}

// ----------------------------------------------------------------
// Name:		SetDamp
// Description: None
// ----------------------------------------------------------------
void CReverb::SetDamp(fp32 Damp)
{
	m_Damp = Damp * ScaleDamp;
	Update();
}

// ----------------------------------------------------------------
// Name:		SetWidth
// Description: None
// ----------------------------------------------------------------
void CReverb::SetWidth(fp32 Width)
{
	m_Width = Width;
	Update();
}

// ----------------------------------------------------------------
// Name:		SetRoomSize
// Description: None
// ----------------------------------------------------------------
void CReverb::SetRoomSize(fp32 RoomSize)
{
	m_RoomSize = RoomSize * ScaleRoom + OffsetRoom;
	Update();
}

// ----------------------------------------------------------------
// Name:		Process
// Description: None
// ----------------------------------------------------------------
void CReverb::Process(int32 Input, int32 &rOutput)
{
}

// ----------------------------------------------------------------
// Name:		Process
// Description: None
// ----------------------------------------------------------------
void CReverb::Process(int32 LInput, int32 RInput, int32 &rLOutput, int32 &rROutput)
{
	int32 LOutput = 0, ROutput = 0, LTemp = 0, RTemp = 0;

	for (int i = 0; i < NumCombs; i++)
	{
		m_CombFilters[i].Process(LInput, RInput, LTemp, RTemp);
		LOutput = LOutput + LTemp;
		ROutput = ROutput + RTemp;
	}

	for (int i = 0; i < NumAllPasses; i++)
	{
		m_AllPassFilters[i].Process(LOutput, ROutput, LTemp, RTemp);
		LOutput = LOutput + LTemp;
		ROutput = ROutput + RTemp;
	}

	rLOutput = LOutput >> 4;// * m_Wet0 + ROutput * m_Wet1;
	rROutput = ROutput >> 4;// * m_Wet0 + LOutput * m_Wet1;
}
