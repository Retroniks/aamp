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
const fp32 ScaleDamp = 0.4;
const fp32 ScaleRoom = 0.28;
const fp32 OffsetRoom = 0.7f;

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CCombFilter::CCombFilter()
{
	m_BufferIndex = 0;
	m_FilterStore[0] = 0;
	m_FilterStore[1] = 0;
	m_pBuffers[0] = 0x0;
	m_pBuffers[1] = 0x0;

	SetDamp(64);
	SetFeedback(128);
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CCombFilter::~CCombFilter()
{
	SafeArrayDelete(m_pBuffers[0]);
	SafeArrayDelete(m_pBuffers[1]);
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
// Name:		AllocateBuffers
// Description: None
// ----------------------------------------------------------------
void CCombFilter::AllocateBuffers(int ms)
{
	m_BufferSize = ISoundServer::GetInstance().GetBufferSizeForTime(ms);

	if (ISoundServer::GetInstance().SoundFormat().m_FormatChannels == 1)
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
	m_FilterStore[0] = 0;
	m_FilterStore[1] = 0;

	if (m_pBuffers[0])
		NFoo::MemorySet(m_pBuffers[0], 0, 4 * m_BufferSize);
	
	if (m_pBuffers[1])
		NFoo::MemorySet(m_pBuffers[1], 0, 4 * m_BufferSize);
}

// ----------------------------------------------------------------
// Name:		Process
// Description: None
// ----------------------------------------------------------------
void CCombFilter::Process(int32 Input, int32 &rOutput)
{
	rOutput = m_pBuffers[0][m_BufferIndex];

	m_FilterStore[0] = (rOutput*m_Damp0 >> 8) + (m_FilterStore[0]*m_Damp1 >> 8);
	m_pBuffers[0][m_BufferIndex] = Input + (m_FilterStore[0]*m_Feedback >> 8);

	if (++m_BufferIndex >= m_BufferSize)
		m_BufferIndex = 0;
}

// ----------------------------------------------------------------
// Name:		Process
// Description: None
// ----------------------------------------------------------------
void CCombFilter::Process(int32 LInput, int32 RInput, int32 &rLOutput, int32 &rROutput)
{
	rLOutput = m_pBuffers[0][m_BufferIndex];
	rROutput = m_pBuffers[1][m_BufferIndex];

	m_FilterStore[0] = (rLOutput*m_Damp0 >> 8) + (m_FilterStore[0]*m_Damp1 >> 8);
	m_FilterStore[1] = (rROutput*m_Damp0 >> 8) + (m_FilterStore[1]*m_Damp1 >> 8);

	m_pBuffers[0][m_BufferIndex] = LInput + (m_FilterStore[0]*m_Feedback >> 8);
	m_pBuffers[1][m_BufferIndex] = LInput + (m_FilterStore[0]*m_Feedback >> 8);

	if (++m_BufferIndex >= m_BufferSize)
		m_BufferIndex = 0;
}





// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CAllPassFilter::CAllPassFilter()
{
	m_BufferIndex = 0;
	m_pBuffers[0] = 0x0;
	m_pBuffers[1] = 0x0;

	SetFeedback(128);
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CAllPassFilter::~CAllPassFilter()
{
	SafeArrayDelete(m_pBuffers[0]);
	SafeArrayDelete(m_pBuffers[1]);
}

// ----------------------------------------------------------------
// Name:		AllocateBuffers
// Description: None
// ----------------------------------------------------------------
void CAllPassFilter::AllocateBuffers(int ms)
{
	m_BufferSize = ISoundServer::GetInstance().GetBufferSizeForTime(ms);

	if (ISoundServer::GetInstance().SoundFormat().m_FormatChannels == 1)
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

	if (m_pBuffers[0])
		NFoo::MemorySet(m_pBuffers[0], 0, 4 * m_BufferSize);
	
	if (m_pBuffers[1])
		NFoo::MemorySet(m_pBuffers[1], 0, 4 * m_BufferSize);
}

// ----------------------------------------------------------------
// Name:		Process
// Description: None
// ----------------------------------------------------------------
void CAllPassFilter::Process(int32 Input, int32 &rOutput)
{
	int32 BufferOutput = m_pBuffers[0][m_BufferIndex];
	
	rOutput = -Input + BufferOutput;

	m_pBuffers[0][m_BufferIndex] = Input + (BufferOutput*m_Feedback >> 8);

	if (++m_BufferIndex >= m_BufferSize)
		m_BufferIndex = 0;
}

// ----------------------------------------------------------------
// Name:		Process
// Description: None
// ----------------------------------------------------------------
void CAllPassFilter::Process(int32 LInput, int32 RInput, int32 &rLOutput, int32 &rROutput)
{
	int32 LBufferOutput = m_pBuffers[0][m_BufferIndex];
	int32 RBufferOutput = m_pBuffers[1][m_BufferIndex];

	rLOutput = -LInput + LBufferOutput;
	rROutput = -RInput + RBufferOutput;
	
	m_pBuffers[0][m_BufferIndex] = LInput + (LBufferOutput*m_Feedback >> 8);
	m_pBuffers[1][m_BufferIndex] = RInput + (RBufferOutput*m_Feedback >> 8);

	if (++m_BufferIndex >= m_BufferSize)
		m_BufferIndex = 0;
}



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
		m_CombFilters[i].SetFeedback(256 * m_RoomSize);
		m_CombFilters[i].SetDamp(256 * m_Damp);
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
