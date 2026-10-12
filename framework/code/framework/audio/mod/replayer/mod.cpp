// ----------------------------------------------------------------
// File: mod.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/container/bitarray.h>
#include <framework/base/hash/hash.h>
#include <framework/base/io/stream.h>
#include "mod.h"

// ----------------------------------------------------------------
// Function:	FModuleSong
// Description:	N/A
// ----------------------------------------------------------------
FModuleSong::FModuleSong()
{
	Clear();
}

// ----------------------------------------------------------------
// Function:	~FModuleSong
// Description:	N/A
// ----------------------------------------------------------------
FModuleSong::~FModuleSong()
{
}

// ----------------------------------------------------------------
// Function:	Load
// Description:	N/A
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
	if (rStream.GetFormatHash() == FHash32("it"))
		bSuccess = LoadIT(rStream, Preferences, pModuleInfo);
	if (rStream.GetFormatHash() == FHash32("xm"))
		bSuccess = LoadXM(rStream, Preferences, pModuleInfo);

	if (bSuccess)
		Prepare();

	return bSuccess;
}

// ----------------------------------------------------------------
// Function:	Clear
// Description:	N/A
// ----------------------------------------------------------------
void FModuleSong::Clear()
{
	m_Patterns.ClearAndDeallocate();
	m_Instruments.ClearAndDeallocate();
	m_Samples.ClearAndDeallocate();
	m_MIDIConfiguration.ClearAndDeallocate();

	m_Tracker = TRACKER_PT;
	m_AdlibGain = 1.0f;
	m_nOrders = 0;
	m_FormatFlags = 0;
	m_iRestartPosition = 0;
	m_nChannels = 0;
	m_InitialSpeed = 0;
	m_InitialTempo = 0;
	m_InitialGlobalVolume = 0;
	m_MixVolume = 128;
	m_PanningSeparation = 128;
	m_bLoaded = false;

	FMemory::Zero(m_aInitialPanning);
	FMemory::Fill(m_aInitialChannelVolume, sizeof(m_aInitialChannelVolume), 64);
	FMemory::Fill(m_aAdlibChannel, sizeof(m_aAdlibChannel), 0xFF);
	FMemory::Zero(m_aOrders);
}

// ----------------------------------------------------------------
// Function:	Prepare
// Description:	N/A
// ----------------------------------------------------------------
void FModuleSong::Prepare()
{
	// Keep the loaded state of each sample and clear it to mark the samples a valid instrument uses
	FBitArray LoadedSamples(uint(m_Samples.GetNum()));
	for (int i = 0; i < m_Samples.GetNum(); i++)
	{
		LoadedSamples.SetBit(uint(i), m_Samples[i]->m_bValid);
		m_Samples[i]->m_bValid = false;
	}

	for (FModuleInstrument& rInstrument : m_Instruments)
	{
		rInstrument.Prepare();

		for (int i = 0; i < rInstrument.GetNumSamples(); i++)
			rInstrument.GetSample(i).m_bValid = true;
	}

	// Prepare the used samples once in list order and free the rest
	for (int i = 0; i < m_Samples.GetNum(); i++)
	{
		FModuleSample& rSample = *m_Samples[i];
		rSample.m_bValid = rSample.m_bValid && LoadedSamples.GetBit(uint(i));
		rSample.Prepare();
	}

	if (m_nOrders <= 0 || m_Patterns.GetNum() <= 0)
		m_bLoaded = false;
}

// ----------------------------------------------------------------
// Function:	IsValidNote
// Description:	N/A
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
// Description:	N/A
// ----------------------------------------------------------------
bool FModuleSong::IsValidInstrument(int iInstrument) const
{
	return m_Instruments.IsValidIndex(iInstrument) && m_Instruments[iInstrument].m_bValid && m_Instruments[iInstrument].GetNumSamples() > 0;
}

// ----------------------------------------------------------------
// Function:	IsValidInstrumentSample
// Description:	N/A
// ----------------------------------------------------------------
bool FModuleSong::IsValidInstrumentSample(int iInstrument, int iSample) const
{
	if (!IsValidInstrument(iInstrument))
		return false;
	return GetInstrument(iInstrument).IsValidSample(iSample);
}

// ----------------------------------------------------------------
// Function:	AllocatePatterns
// Description:	N/A
// ----------------------------------------------------------------
void FModuleSong::AllocatePatterns(int n)
{
	m_Patterns.SetNum(n);
}

// ----------------------------------------------------------------
// Function:	AllocateInstrument
// Description:	N/A
// ----------------------------------------------------------------
void FModuleSong::AllocateInstruments(int n)
{
	m_Instruments.SetNum(n);
}
