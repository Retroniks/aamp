// ----------------------------------------------------------------
// File: module_instrument.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <foo/base/math.h>
#include <foo/base/memory.h>
#include <framework/sound/soundserver.h>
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
	if (!m_pData)
		return;

	// This padding is needed by mixer interpolation
	m_pData[m_DataLength] = m_pData[m_DataLength - 1];

	if (m_PlayMode == ISoundServer::EPlayMode_Loop)
		m_pData[m_LoopEnd] = m_pData[m_LoopStart];
	else if (m_PlayMode == ISoundServer::EPlayMode_PingPong)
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
int CModule::CInstrument::ProcessVibrato(uint16 &_rPosition, uint16 &_rSweepPosition)
{
	int Depth;

	switch (m_VibType)
	{
		// Sine
		case 0:
			//Depth = 64 * NFoo::sin(_rPosition * (2 * PI / 256.0f));
			Depth = InstSinVibratoTable[_rPosition];
			break;

		// Square
		case 1:
			Depth = _rPosition < 128 ? 64 : -64;
			break;

		case 2:
			Depth = (128 - ((_rPosition + 128) & 0xFF)) >> 1;
			break;

		case 3:
			Depth = (128 - (((256 - _rPosition) + 128) & 0xFF)) >> 1;
			break;
	}

	Depth *= m_VibDepth;

	// Sweep
	if (m_VibSweep)
	{
		Depth = Depth * _rSweepPosition / m_VibSweep;

		if (_rSweepPosition < m_VibSweep)
			_rSweepPosition++;
	}

	_rPosition = (int(_rPosition) + int(m_VibRate)) & 0xFF;

	return -Depth >> 6;
}

// ----------------------------------------------------------------
// Name:		ProcessVolumeEnvelope
// Description: None
// ----------------------------------------------------------------
int CModule::CInstrument::ProcessVolumeEnvelope(uint16 &_rPosition, bool KeyOff)
{
	// Loop End
	if (m_VolEnvelopeType & EEnvelope_Loop && _rPosition == m_VolLoopEnd)
		_rPosition = m_VolLoopStart;

	int EnvelopeVolume = m_VolEnvelopeTable[_rPosition];

	// Sustain
	if ((m_VolEnvelopeType & EEnvelope_Sustain) && !KeyOff)
	{
		if (_rPosition != m_VolSustainPoint)
			_rPosition++;
	}
	else
		_rPosition++;

	if (_rPosition >= m_VolEnvelopeTable.Length())
		_rPosition = m_VolEnvelopeTable.Length() - 1;

	// Loop End
	if (m_VolEnvelopeType & EEnvelope_Loop && _rPosition == m_VolLoopEnd)
		_rPosition = m_VolLoopStart;

	return EnvelopeVolume;
}

// ----------------------------------------------------------------
// Name:		ProcessPanningEnvelope
// Description: None
// ----------------------------------------------------------------
int CModule::CInstrument::ProcessPanningEnvelope(uint16 &_rPosition, bool KeyOff)
{
	int EnvelopePanning = m_PanEnvelopeTable[_rPosition];

	// Sustain
	if ((m_PanEnvelopeType & EEnvelope_Sustain) && !KeyOff)
	{
		if (_rPosition != m_PanSustainPoint)
			_rPosition++;
	}
	else
		_rPosition++;

	if (_rPosition >= m_PanEnvelopeTable.Length())
		_rPosition = m_PanEnvelopeTable.Length() - 1;

	if (m_PanEnvelopeType & EEnvelope_Loop && _rPosition >= m_PanLoopEnd)
		_rPosition = m_PanLoopStart;

	return EnvelopePanning;
}
