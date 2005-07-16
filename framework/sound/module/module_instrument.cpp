// ----------------------------------------------------------------
// File: module_instrument.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include "module.h"

using namespace NFramework;

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CModule::CInstrument::CInstrument()
{
	m_VolEnvelopeType = 0;
	m_PanEnvelopeType = 0;
	m_VolumeFadeOut   = 0;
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
// Name:		ProcessVolumeEnvelope
// Description: None
// ----------------------------------------------------------------
int CModule::CInstrument::ProcessVolumeEnvelope(uint16 &_rPosition, bool _KeyOff)
{
	int EnvelopeVolume = m_VolEnvelopeTable[_rPosition++];

	if ((m_VolEnvelopeType & EEnvelope_Sustain) && _rPosition >= m_VolSustainPoint)
		_rPosition = m_VolSustainPoint;
	else if (m_VolEnvelopeType & EEnvelope_Loop && _rPosition >= m_VolLoopEnd)
		_rPosition = m_VolLoopStart;

	if (_rPosition > m_VolEnvelopeTable.Length() - 1)
		_rPosition = m_VolEnvelopeTable.Length() - 1;

	return EnvelopeVolume;
}
