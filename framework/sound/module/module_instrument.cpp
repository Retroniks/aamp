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
CModule::CSample::CSample()
{
	m_pData = 0x0;
	m_DataLength = 0;
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CModule::CSample::~CSample()
{
	SafeDelete(m_pData);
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
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CModule::CInstrument::CInstrument()
{
	m_VolEnvelopeType	= 0;
	m_PanEnvelopeType	= 0;
	m_VolumeFadeOut		= 0;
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

	if (!_KeyOff && (m_VolEnvelopeType & EEnvelope_Sustain) && _rPosition >= m_VolSustainPoint)
		_rPosition = m_VolSustainPoint;
	else if (m_VolEnvelopeType & EEnvelope_Loop && _rPosition >= m_VolLoopEnd)
		_rPosition = m_VolLoopStart;

	if (_rPosition > m_VolEnvelopeTable.Length() - 1)
		_rPosition = m_VolEnvelopeTable.Length() - 1;

	return EnvelopeVolume;
}

// ----------------------------------------------------------------
// Name:		ProcessPanningEnvelope
// Description: None
// ----------------------------------------------------------------
int CModule::CInstrument::ProcessPanningEnvelope(uint16 &_rPosition, bool _KeyOff)
{
	int EnvelopePanning = m_PanEnvelopeTable[_rPosition++];

	if (!_KeyOff && (m_PanEnvelopeType & EEnvelope_Sustain) && _rPosition >= m_PanSustainPoint)
		_rPosition = m_PanSustainPoint;
	else if (m_PanEnvelopeType & EEnvelope_Loop && _rPosition >= m_PanLoopEnd)
		_rPosition = m_PanLoopStart;

	if (_rPosition > m_PanEnvelopeTable.Length() - 1)
		_rPosition = m_PanEnvelopeTable.Length() - 1;

	return EnvelopePanning;
}
