// ----------------------------------------------------------------
// File: chorus.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <foo/base/memory.h>
#include <framework/audio/audioserver.h>
#include "chorus.h"

using namespace NFramework;

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CChorus::CChorus(int Delay, int Depth, int Rate)
{
	m_BufferIndex = 0;
	m_pBuffers[0] = 0x0;
	m_pBuffers[1] = 0x0;

	int BufferLength = Delay + Depth;

	// Create Sin Table
	m_SinTableIndex = 0;
	m_SinTableLength = CAudioServer::GetInstance().GetBufferSizeForTime( Rate );
	m_SinStereoSeparation = m_SinTableLength >> 2;
	m_pSinTable = new uint8 [m_SinTableLength];

	for (int i = 0; i < m_SinTableLength; i++)
		m_pSinTable[i] = uint8(255 * NFoo::abs(NFoo::sin(2 * PI * i / m_SinTableLength)));

	// Allocate
	m_BufferSize = CAudioServer::GetInstance().GetBufferSizeForTime( BufferLength );
	m_BufferDepth = CAudioServer::GetInstance().GetBufferSizeForTime( Depth );

	if (CAudioServer::GetInstance().GetSoundFormat().m_FormatChannels == 1)
	{
		m_pBuffers[0] = new int32 [m_BufferSize];

		NFoo::MemorySet(m_pBuffers[0], 0, 4 * m_BufferSize);;
	}
	else
	{
		m_pBuffers[0] = new int32 [m_BufferSize];
		m_pBuffers[1] = new int32 [m_BufferSize];

		NFoo::MemorySet(m_pBuffers[0], 0, 4 * m_BufferSize);
		NFoo::MemorySet(m_pBuffers[1], 0, 4 * m_BufferSize);
	}
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CChorus::~CChorus()
{
	SafeArrayDelete(m_pBuffers[0]);
	SafeArrayDelete(m_pBuffers[1]);
	SafeArrayDelete(m_pSinTable);
}

// ----------------------------------------------------------------
// Name:		IsDone
// Description: None
// ----------------------------------------------------------------
bool CChorus::IsDone(int Position, int Length)
{
	return true;
}

// ----------------------------------------------------------------
// Name:		Reset
// Description: None
// ----------------------------------------------------------------
void CChorus::Reset()
{
	m_BufferIndex = 0;
	NFoo::MemorySet(m_pBuffers[0], 0, 4 * m_BufferSize);

	if (m_pBuffers[1])
		NFoo::MemorySet(m_pBuffers[1], 0, 4 * m_BufferSize);
}

// ----------------------------------------------------------------
// Name:		Process
// Description: None
// ----------------------------------------------------------------
void CChorus::Process(int32 Input, int32 &rOutput)
{
	int32 BufferOutput = m_pBuffers[0][m_BufferIndex];

	rOutput = Input + BufferOutput;

	m_pBuffers[0][m_BufferIndex] = Input;
	m_BufferIndex = (m_BufferIndex + 1) % m_BufferSize;
}

// ----------------------------------------------------------------
// Name:		Process
// Description: None
// ----------------------------------------------------------------
void CChorus::Process(int32 InputL, int32 InputR, int32 &rOutputL, int32 &rOutputR)
{
	int i = m_BufferIndex + (m_pSinTable[m_SinTableIndex] * m_BufferDepth >> 8);
	int j = m_BufferIndex + (m_pSinTable[(m_SinTableIndex + m_SinStereoSeparation) % m_SinTableLength] * m_BufferDepth >> 8);

	if (i >= m_BufferSize)
		i -= m_BufferSize;
	if (j >= m_BufferSize)
		j -= m_BufferSize;

	int32 BufferOutputL = m_pBuffers[0][i];
	int32 BufferOutputR = m_pBuffers[1][j];

	rOutputL = InputL + BufferOutputL;
	rOutputR = InputR + BufferOutputR;

	m_pBuffers[0][m_BufferIndex] = InputL;
	m_pBuffers[1][m_BufferIndex] = InputR;

	if (++m_BufferIndex >= m_BufferSize)
		m_BufferIndex = 0;

	if (++m_SinTableIndex >= m_SinTableLength)
		m_SinTableIndex = 0;
}
