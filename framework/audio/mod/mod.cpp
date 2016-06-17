// ----------------------------------------------------------------
// File: mod.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/hash/hash.h>
#include <framework/base/stream/stream.h>
#include "mod.h"

// ----------------------------------------------------------------
// Function:	FModuleSong
// Description: N/A
// ----------------------------------------------------------------
FModuleSong::FModuleSong()
{
	CleanUp();
}

// ----------------------------------------------------------------
// Function:	~FModuleSong
// Description: N/A
// ----------------------------------------------------------------
FModuleSong::~FModuleSong()
{
	CleanUp();
}

// ----------------------------------------------------------------
// Function:	CleanUp
// Description: N/A
// ----------------------------------------------------------------
void FModuleSong::CleanUp()
{
	m_bReady = false;
	m_FormatFlags = 0;

	m_nChannels = 0;
	m_nOrders = 0;

	m_Patterns.ClearAndDeallocate();
	m_Instruments.ClearAndDeallocate();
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
		m_bReady = false;
}

// ----------------------------------------------------------------
// Function:	IsValidNote
// Description: N/A
// ----------------------------------------------------------------
bool FModuleSong::IsValidNote(int iInstrument, int Note) const
{
	return IsValidInstrument(iInstrument) &&
	       m_Instruments[iInstrument].IsValidSample(m_Instruments[iInstrument].m_SampleTable[Note]) &&
	       m_Instruments[iInstrument].GetSampleForNote(Note)->m_bValid;
}

// ----------------------------------------------------------------
// Function:	IsValidInstrument
// Description: N/A
// ----------------------------------------------------------------
bool FModuleSong::IsValidInstrument(int iInstrument) const
{
	return iInstrument >= 0 && iInstrument < m_Instruments.GetNum() && m_Instruments[iInstrument].m_bValid && m_Instruments[iInstrument].GetNumSamples() > 0;
}

// ----------------------------------------------------------------
// Function:	AllocatePatterns
// Description: N/A
// ----------------------------------------------------------------
void FModuleSong::AllocatePatterns(int n)
{
	F_ASSERT(n > 0 && n <= MOD_MAX_PATTERNS);
	m_Patterns.SetNum(n);
}

// ----------------------------------------------------------------
// Function:	AllocateInstrument
// Description: N/A
// ----------------------------------------------------------------
void FModuleSong::AllocateInstruments(int n)
{
	F_ASSERT(n >= 0 && n <= MOD_MAX_INSTRUMENTS);

	m_Instruments.SetNum(n);
}

// ----------------------------------------------------------------
// Function:	Load
// Description: N/A
// ----------------------------------------------------------------
bool FModuleSong::Load(FInputStream& rStream, FModuleInfo* pModuleInfo)
{
	if (!rStream.IsReady())
		return false;

#ifdef MODULE_MOD
	if (rStream.GetFormatHash() == FHash32("mod"))
		return LoadMOD(rStream, pModuleInfo);
#endif
#ifdef MODULE_MTM
	if (rStream.GetFormatHash() == FHash32("mtm"))
		return LoadMTM(rStream, pModuleInfo);
#endif
#ifdef MODULE_S3M
	if (rStream.GetFormatHash() == FHash32("s3m"))
		return LoadS3M(rStream, pModuleInfo);
#endif
#ifdef MODULE_XM
	if (rStream.GetFormatHash() == FHash32("xm"))
		return LoadXM(rStream, pModuleInfo);
#endif

	return false;
}
