// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: dsp_chorus.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#if 0

#include <framework/base/libc.h>
#include <framework/audio/audiodrv.h>
#include "dsp_chorus.h"

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CChorus
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CChorus::CChorus(FAudioDriver* pAudioDriver, int Delay, int Depth, int Rate) : CMixerDSP(pAudioDriver)
{
	F_ASSERT(Depth < Delay);

	m_BufferIndex = 0;
	m_pBuffers[0] = nullptr;
	m_pBuffers[1] = nullptr;

	int MaxDelay = Delay + Depth;

	// Create FMath::Sin( Table
	m_SinTableIndex = 0;
	m_SinTableLength = m_pAudioDriver->GetFramesFromTime(Rate);
	m_SinStereoSeparation = m_SinTableLength >> 2; // Offset channel 2 by Pi/2 in stereo mode
	m_pSinTable = FNew uint8 [m_SinTableLength];

	for (int i = 0; i < m_SinTableLength; i++)
		m_pSinTable[i] = uint8(255 * FMath::Abs(FMath::Sin((FP32_PI2 * i / m_SinTableLength)));

	// Allocate
	m_BufferSize = m_pAudioDriver->GetFramesFromTime(MaxDelay);
	m_BufferDepth = m_pAudioDriver->GetFramesFromTime(Depth);

	if (m_pAudioDriver->GetFormat() == AD_FMT_STEREO)
	{
		m_pBuffers[0] = FNew int32 [m_BufferSize];
		m_pBuffers[1] = FNew int32 [m_BufferSize];

		FMemZero(m_pBuffers[0], 4 * m_BufferSize);
		FMemZero(m_pBuffers[1], 4 * m_BufferSize);
	}
	else
		F_BREAKPOINT;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	~CChorus
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CChorus::~CChorus()
{
	F_SAFEARRAYDELETE(m_pBuffers[0]);
	F_SAFEARRAYDELETE(m_pBuffers[1]);
	F_SAFEARRAYDELETE(m_pSinTable);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Reset
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CChorus::Reset()
{
	m_BufferIndex = 0;
	FMemZero(m_pBuffers[0], 4 * m_BufferSize);

	if (m_pBuffers[1])
		FMemZero(m_pBuffers[1], 4 * m_BufferSize);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Process
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CChorus::Process(int32 Input, int32& rOutput)
{
	int32 BufferOutput = m_pBuffers[0][m_BufferIndex];

	rOutput = Input + BufferOutput;

	m_pBuffers[0][m_BufferIndex] = Input;
	m_BufferIndex = (m_BufferIndex + 1) % m_BufferSize;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Process
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CChorus::Process(int32 InputL, int32 InputR, int32& rOutputL, int32& rOutputR)
{
	int i = m_BufferIndex + (m_pSinTable[m_SinTableIndex] * m_BufferDepth >> 8);
	int j = m_BufferIndex + (m_pSinTable[(m_SinTableIndex + m_SinStereoSeparation) % m_SinTableLength] * m_BufferDepth >> 8);

	if (i >= m_BufferSize)
		i -= m_BufferSize;
	if (j >= m_BufferSize)
		j -= m_BufferSize;

	rOutputL = InputL + m_pBuffers[0][i];
	rOutputR = InputR + m_pBuffers[1][j];

	m_pBuffers[0][m_BufferIndex] = InputL;
	m_pBuffers[1][m_BufferIndex] = InputR;

	if (++m_BufferIndex >= m_BufferSize)
		m_BufferIndex = 0;

	if (++m_SinTableIndex >= m_SinTableLength)
		m_SinTableIndex = 0;
}

#endif
