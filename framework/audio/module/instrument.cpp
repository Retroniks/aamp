// ----------------------------------------------------------------
// File: module_instrument.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <foo/base/math.h>
#include <foo/base/memory.h>
#include <framework/base/log.h>
#include <framework/audio/audiokit.h>
#include "module.h"

using namespace NFramework;

// Instrument Sine Vibrato Table
const int8 InstSinVibratoTable[] = {
	0,  2,  3,  5,  6,  8,  9,  11, 12, 14, 16, 17, 19, 20, 22, 23,
	24, 26, 27, 29, 30, 32, 33, 34, 36, 37, 38, 39, 41, 42, 43, 44,
	45, 46, 47, 48, 49, 50, 51, 52, 53, 54, 55, 56, 56, 57, 58, 59,
	59, 60, 60, 61, 61, 62, 62, 62, 63, 63, 63, 64, 64, 64, 64, 64,
	64, 64, 64, 64, 64, 64, 63, 63, 63, 62, 62, 62, 61, 61, 60, 60,
	59, 59, 58, 57, 56, 56, 55, 54, 53, 52, 51, 50, 49, 48, 47, 46,
	45, 44, 43, 42, 41, 39, 38, 37, 36, 34, 33, 32, 30, 29, 27, 26,
	24, 23, 22, 20, 19, 17, 16, 14, 12, 11, 9,  8,  6,  5,  3,  2,
	0,  -2, -3, -5, -6, -8, -9, -11,-12,-14,-16,-17,-19,-20,-22,-23,
	-24,-26,-27,-29,-30,-32,-33,-34,-36,-37,-38,-39,-41,-42,-43,-44,
	-45,-46,-47,-48,-49,-50,-51,-52,-53,-54,-55,-56,-56,-57,-58,-59,
	-59,-60,-60,-61,-61,-62,-62,-62,-63,-63,-63,-64,-64,-64,-64,-64,
	-64,-64,-64,-64,-64,-64,-63,-63,-63,-62,-62,-62,-61,-61,-60,-60,
	-59,-59,-58,-57,-56,-56,-55,-54,-53,-52,-51,-50,-49,-48,-47,-46,
	-45,-44,-43,-42,-41,-39,-38,-37,-36,-34,-33,-32,-30,-29,-27,-26,
	-24,-23,-22,-20,-19,-17,-16,-14,-12,-11,-9, -8, -6, -5, -3, -2
};

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CModule::CSample::CSample()
{
	m_Valid = false;
	m_pData = 0x0;
	m_DataLength = 0;
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CModule::CSample::~CSample()
{
	SafeArrayDelete(m_pData);
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
void CModule::CSample::Prepare()
{
	if (!m_Valid || !m_pData || m_DataLength == 0)
	{
		m_Valid = false;
		return;
	}

	// Sanity checks
	if (m_PlayMode != CMixerVoice::EPlayMode_Normal)
	{
		if (m_LoopEnd <= m_LoopStart)
		{
			CLog::Write("DEBUG: invalid loop\n");
			m_PlayMode = CMixerVoice::EPlayMode_Normal;
		}

		if (m_LoopEnd > m_DataLength)
		{
			CLog::Write("DEBUG: 'loop end' out of range\n");
			m_LoopEnd = m_DataLength;
		}
	}

	// This padding is needed by mixer interpolation
	m_pData[m_DataLength] = m_pData[m_DataLength - 1];

	if (m_PlayMode == CMixerVoice::EPlayMode_Loop)
		m_pData[m_LoopEnd] = m_pData[m_LoopStart];
	else if (m_PlayMode == CMixerVoice::EPlayMode_PingPong)
		m_pData[m_LoopEnd] = m_pData[m_LoopEnd - 1];
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CModule::CInstrument::CInstrument()
{
	m_Valid				= false;
	m_VolEnvelopeType	= 0;
	m_PanEnvelopeType	= 0;
	m_VibType			= 0;
	m_VibRate			= 0;
	m_VibDepth			= 0;
	m_VibSweep			= 0;
	m_FadeOut			= 0;

	NFoo::MemorySet(m_SampleTable, 0, 96);
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CModule::CInstrument::~CInstrument()
{
	m_Samples.DeleteAndClear();
}

// ----------------------------------------------------------------
// Name:		ProcessVibrato
// Description: None
// ----------------------------------------------------------------
int CModule::CInstrument::ProcessVibrato(uint16 &rPosition, uint16 &rSweepPosition)
{
	int Depth;

	switch (m_VibType)
	{
		// Sine
		case 0:
			//Depth = 64 * NFoo::sin(rPosition * (2 * PI / 256.0f));
			Depth = InstSinVibratoTable[rPosition];
			break;

		// Square
		case 1:
			Depth = rPosition < 128 ? 64 : -64;
			break;

		case 2:
			Depth = (128 - ((rPosition + 128) & 0xFF)) >> 1;
			break;

		case 3:
			Depth = (128 - (((256 - rPosition) + 128) & 0xFF)) >> 1;
			break;
	}

	Depth *= m_VibDepth;

	// Sweep
	if (m_VibSweep)
	{
		Depth = Depth * rSweepPosition / m_VibSweep;

		if (rSweepPosition < m_VibSweep)
			rSweepPosition++;
	}

	rPosition = ((int)rPosition + m_VibRate) & 0xFF;

	return -Depth >> 6;
}

// ----------------------------------------------------------------
// Name:		ProcessVolumeEnvelope
// Description: None
// ----------------------------------------------------------------
int CModule::CInstrument::ProcessVolumeEnvelope(uint16 &rPosition, bool KeyOff)
{
	// Loop End
	if (m_VolEnvelopeType & ENVELOPE_LOOP && rPosition == m_VolLoopEnd)
		rPosition = m_VolLoopStart;

	int EnvelopeVolume = m_VolEnvelopeTable[rPosition];

	// Sustain
	if ((m_VolEnvelopeType & ENVELOPE_SUSTAIN) && !KeyOff)
	{
		if (rPosition != m_VolSustainPoint)
			rPosition++;
	}
	else
		rPosition++;

	if (rPosition >= m_VolEnvelopeTable.GetLength())
		rPosition = m_VolEnvelopeTable.GetLength() - 1;

	// Loop End
	if (m_VolEnvelopeType & ENVELOPE_LOOP && rPosition == m_VolLoopEnd)
		rPosition = m_VolLoopStart;

	return EnvelopeVolume;
}

// ----------------------------------------------------------------
// Name:		ProcessPanningEnvelope
// Description: None
// ----------------------------------------------------------------
int CModule::CInstrument::ProcessPanningEnvelope(uint16 &rPosition, bool KeyOff)
{
	int EnvelopePanning = m_PanEnvelopeTable[rPosition];

	// Sustain
	if ((m_PanEnvelopeType & ENVELOPE_SUSTAIN) && !KeyOff)
	{
		if (rPosition != m_PanSustainPoint)
			rPosition++;
	}
	else
		rPosition++;

	if (rPosition >= m_PanEnvelopeTable.GetLength())
		rPosition = m_PanEnvelopeTable.GetLength() - 1;

	// Loop End
	if (m_PanEnvelopeType & ENVELOPE_LOOP && rPosition >= m_PanLoopEnd)
		rPosition = m_PanLoopStart;

	return EnvelopePanning;
}
