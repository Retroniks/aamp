// ----------------------------------------------------------------
// File: mod.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/hash/hash.h>
#include <framework/base/io/stream.h>
#include "mod.h"

// ----------------------------------------------------------------
// Function:	FModuleSong
// Description: N/A
// ----------------------------------------------------------------
FModuleSong::FModuleSong()
{
	Clear();
}

// ----------------------------------------------------------------
// Function:	~FModuleSong
// Description: N/A
// ----------------------------------------------------------------
FModuleSong::~FModuleSong()
{
}

// ----------------------------------------------------------------
// Function:	Load
// Description: N/A
// ----------------------------------------------------------------
bool FModuleSong::Load(FReader& rStream, const FModulePreferences& Preferences, FModuleInfo* pModuleInfo)
{
	Clear();

	// Clear info
	if (pModuleInfo)
	{
		pModuleInfo->m_Name.Clear();
		pModuleInfo->m_Comment.Clear();
		pModuleInfo->m_TrackerName.Clear();
		pModuleInfo->m_InstrumentNames.Clear();
		pModuleInfo->m_Format = "";
	}

	if (!rStream.IsReady())
		return false;

	bool bSuccess = false;

	if (rStream.GetFormatHash() == FHash32("mod"))
		bSuccess = LoadMOD(rStream, Preferences, pModuleInfo);
	if (rStream.GetFormatHash() == FHash32("mtm"))
		bSuccess = LoadMTM(rStream, Preferences, pModuleInfo);
	if (rStream.GetFormatHash() == FHash32("s3m"))
		bSuccess = LoadS3M(rStream, Preferences, pModuleInfo);
	if (rStream.GetFormatHash() == FHash32("xm"))
		bSuccess = LoadXM(rStream, Preferences, pModuleInfo);

	if (bSuccess)
		Prepare();

	return bSuccess;
}

// ----------------------------------------------------------------
// Function:	Clear
// Description: N/A
// ----------------------------------------------------------------
void FModuleSong::Clear()
{
	m_Patterns.ClearAndDeallocate();
	m_Instruments.ClearAndDeallocate();

	m_Tracker = TRACKER_PT;
	m_nOrders = 0;
	m_FormatFlags = 0;
	m_iRestartPosition = 0;
	m_nChannels = 0;
	m_InitialSpeed = 0;
	m_InitialTempo = 0;
	m_InitialGlobalVolume = 0;
	m_bLoaded = false;

	FMemory::Zero(m_aInitialPanning);
	FMemory::Zero(m_aOrders);
}

// ----------------------------------------------------------------
// Function:	Prepare
// Description: N/A
// ----------------------------------------------------------------
void FModuleSong::Prepare()
{
	for (int i = 0; i < m_Instruments.GetNum(); i++)
		m_Instruments[i].Prepare();

	if (m_nOrders <= 0 || m_Patterns.GetNum() <= 0)
		m_bLoaded = false;
}

// ----------------------------------------------------------------
// Function:	IsValidNote
// Description: N/A
// ----------------------------------------------------------------
bool FModuleSong::IsValidNote(int iInstrument, int Note) const
{
	if (!IsValidInstrument(iInstrument))
		return false;

	const FModuleInstrument& Instrument = m_Instruments[iInstrument];
	const int iSample = Instrument.GetSampleIndexForNote(Note);
	return Instrument.IsValidSample(iSample);
}

// ----------------------------------------------------------------
// Function:	IsValidInstrument
// Description: N/A
// ----------------------------------------------------------------
bool FModuleSong::IsValidInstrument(int iInstrument) const
{
	return m_Instruments.IsValidIndex(iInstrument) && m_Instruments[iInstrument].m_bValid && m_Instruments[iInstrument].GetNumSamples() > 0;
}

// ----------------------------------------------------------------
// Function:	IsValidInstrumentSample
// Description: N/A
// ----------------------------------------------------------------
bool FModuleSong::IsValidInstrumentSample(int iInstrument, int iSample) const
{
	if (!IsValidInstrument(iInstrument))
		return false;
	return GetInstrument(iInstrument).IsValidSample(iSample);
}

// ----------------------------------------------------------------
// Function:	AllocatePatterns
// Description: N/A
// ----------------------------------------------------------------
void FModuleSong::AllocatePatterns(int n)
{
	m_Patterns.SetNum(n);
}

// ----------------------------------------------------------------
// Function:	AllocateInstrument
// Description: N/A
// ----------------------------------------------------------------
void FModuleSong::AllocateInstruments(int n)
{
	m_Instruments.SetNum(n);
}
