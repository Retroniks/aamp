// ----------------------------------------------------------------
// File: mod.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/hash/hash.h>
#include <framework/base/stream/stream.h>
#include "mod.h"

// ----------------------------------------------------------------
// Function:	FModule
// Description: N/A
// ----------------------------------------------------------------
FModule::FModule()
{
	m_pPatterns = nullptr;
	m_pInstruments = nullptr;

	CleanUp();
}

// ----------------------------------------------------------------
// Function:	~FModule
// Description: N/A
// ----------------------------------------------------------------
FModule::~FModule()
{
	CleanUp();
}

// ----------------------------------------------------------------
// Function:	CleanUp
// Description: N/A
// ----------------------------------------------------------------
void FModule::CleanUp()
{
	m_bReady = false;
	m_FormatFlags = 0;

	m_nTracks = 0;
	m_nOrders = 0;
	m_nPatterns = 0;
	m_nInstruments = 0;

	F_SAFEARRAYDELETE(m_pPatterns);
	F_SAFEARRAYDELETE(m_pInstruments);
}

// ----------------------------------------------------------------
// Function:	Prepare
// Description: N/A
// ----------------------------------------------------------------
void FModule::Prepare()
{
	for (int i = 0; i < m_nInstruments; i++)
		m_pInstruments[i].Prepare();

	if (m_nOrders <= 0 || m_nPatterns <= 0)
		m_bReady = false;
}

// ----------------------------------------------------------------
// Function:	IsValidNote
// Description: N/A
// ----------------------------------------------------------------
bool FModule::IsValidNote(int iInst, int Note) const
{
	return IsValidInstrument(iInst) &&
	       m_pInstruments[iInst].IsValidSample(m_pInstruments[iInst].m_SampleTable[Note]) &&
	       m_pInstruments[iInst].GetSampleForNote(Note)->m_bValid;
}

// ----------------------------------------------------------------
// Function:	IsValidInstrument
// Description: N/A
// ----------------------------------------------------------------
bool FModule::IsValidInstrument(int iInst) const
{
	return iInst >= 0 && iInst < m_nInstruments && m_pInstruments[iInst].m_bValid && m_pInstruments[iInst].GetNumSamples() > 0;
}

// ----------------------------------------------------------------
// Function:	AllocatePatterns
// Description: N/A
// ----------------------------------------------------------------
void FModule::AllocatePatterns(int n)
{
	F_ASSERT(m_pPatterns == nullptr);
	F_ASSERT(n > 0 && n <= MOD_MAX_PATTERNS);

	m_nPatterns = n;
	m_pPatterns = new FModulePattern [n];
}

// ----------------------------------------------------------------
// Function:	AllocateInstrument
// Description: N/A
// ----------------------------------------------------------------
void FModule::AllocateInstruments(int n)
{
	F_ASSERT(m_pInstruments == nullptr);
	F_ASSERT(n >= 0 && n <= MOD_MAX_INSTRUMENTS);

	m_nInstruments = n;
	m_pInstruments = n > 0 ? new FModuleInstrument [n] : nullptr;
}

// ----------------------------------------------------------------
// Function:	Load
// Description: N/A
// ----------------------------------------------------------------
bool FModule::Load(FInputStream& rStream, FModuleInfo* pModuleInfo)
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
