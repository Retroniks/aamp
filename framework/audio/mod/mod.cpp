// ----------------------------------------------------------------
// File: mod.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/stream.h>
#include "mod.h"

using namespace NFramework;
using namespace NAudioKit;

// ----------------------------------------------------------------
// Function:	None
// Description: None
// ----------------------------------------------------------------
CModule::CModule()
{
	m_pPatterns = 0x0;
	m_pInstruments = 0x0;

	CleanUp();
}

// ----------------------------------------------------------------
// Function:	None
// Description: None
// ----------------------------------------------------------------
CModule::~CModule()
{
	CleanUp();
}

// ----------------------------------------------------------------
// Function:	CleanUp
// Description: None
// ----------------------------------------------------------------
void CModule::CleanUp()
{
	m_bReady	= false;
	m_FormatFlags = 0;

	m_nTracks = 0;
	m_nOrders = 0;
	m_nPatterns = 0;
	m_nInstruments = 0;

	FW_SAFEARRAYDELETE(m_pPatterns);
	FW_SAFEARRAYDELETE(m_pInstruments);
}

// ----------------------------------------------------------------
// Function:	PrepareForPlaying
// Description: None
// ----------------------------------------------------------------
void CModule::Prepare()
{
	for (int i = 0; i < m_nInstruments; i++)
		m_pInstruments[i].Prepare();
}

// ----------------------------------------------------------------
// Function:	IsValidNote
// Description: None
// ----------------------------------------------------------------
bool CModule::IsValidNote(int iInst, int Note) const
{
	return IsValidInstrument(iInst) && 
           m_pInstruments[iInst].IsValidSample(m_pInstruments[iInst].m_SampleTable[Note]) &&
           m_pInstruments[iInst].GetSampleForNote(Note)->m_bValid;
}

// ----------------------------------------------------------------
// Function:	IsValidInstrument
// Description: None
// ----------------------------------------------------------------
bool CModule::IsValidInstrument(int iInst) const
{
	return iInst >= 0 && iInst < m_nInstruments && m_pInstruments[iInst].m_bValid && m_pInstruments[iInst].GetNumSamples() > 0;
}




// ----------------------------------------------------------------
// Function:	None
// Description: None
// ----------------------------------------------------------------
CModule::CPattern::CPattern() : m_pNotes(0x0), m_nNotes(0), m_Length(0)
{
}

// ----------------------------------------------------------------
// Function:	None
// Description: None
// ----------------------------------------------------------------
CModule::CPattern::~CPattern()
{
	FW_SAFEARRAYDELETE(m_pNotes);
}

// ----------------------------------------------------------------
// Function:	Allocate
// Description: None
// ----------------------------------------------------------------
void CModule::CPattern::Allocate(int nNotes)
{
	m_pNotes = new CNote [nNotes];
	m_nNotes = nNotes;
}

// ----------------------------------------------------------------
// Function:	IsEmpty
// Description: None
// ----------------------------------------------------------------
bool CModule::CNote::IsEmpty() const
{
	return m_Note == -1 && m_iInstrument == -1 && m_Effect == 0 && m_EffectParam == 0 && m_VolumeColumn == 0;
}

// ----------------------------------------------------------------
// Function:	GetNote
// Description: None
// ----------------------------------------------------------------
const CModule::CNote& CModule::CPattern::GetNote(int Index)
{
	static uint16 CachedIndex; // Cache last note index (the cache will only be wrong when a jump happens)
	static CNote EmptyNote;

	// If the caches index is wrong, begin search from 0
	if (CachedIndex >= m_nNotes || m_pNotes[CachedIndex].m_Index > Index)
		CachedIndex = 0;

	// Search for this note
	for (int i = CachedIndex; i < m_nNotes; i++)
	{
		if (m_pNotes[i].m_Index == Index)
		{
			// Found note
			CachedIndex = i;
			return m_pNotes[i];
		}
		else if (m_pNotes[i].m_Index > Index)
		{
			// Empty note found
			CachedIndex = i;
			return EmptyNote;
		}
	}

	return EmptyNote;
}

// ----------------------------------------------------------------
// Function:	AllocatePatternSlots
// Description: None
// ----------------------------------------------------------------
void CModule::AllocatePatterns(int n)
{
	FW_ASSERT(m_pPatterns == 0x0);
	FW_ASSERT(n > 0 && n <= MOD_MAX_PATTERNS);

	m_nPatterns = n;
	m_pPatterns = new CPattern [n];
}

// ----------------------------------------------------------------
// Function:	AllocateInstrumentSlots
// Description: None
// ----------------------------------------------------------------
void CModule::AllocateInstruments(int n)
{
	FW_ASSERT(m_pInstruments == 0x0);
	FW_ASSERT(n > 0 && n <= MOD_MAX_INSTRUMENTS);

	m_nInstruments = n;
	m_pInstruments = new CInstrument [n];
}

// ----------------------------------------------------------------
// Function:	Load
// Description: None
// ----------------------------------------------------------------
bool CModule::Load(CInputStream &rStream, CModuleInfo *pModuleInfo)
{
#ifdef MODULE_MOD
	if (rStream.GetFormat() == "mod")
		return LoadMOD(rStream, pModuleInfo);
#endif
#ifdef MODULE_MTM
	if (rStream.GetFormat() == "mtm")
		return LoadMTM(rStream, pModuleInfo);
#endif
#ifdef MODULE_S3M
	if (rStream.GetFormat() == "s3m")
		return LoadS3M(rStream, pModuleInfo);
#endif
#ifdef MODULE_XM
	if (rStream.GetFormat() == "xm")
		return LoadXM(rStream, pModuleInfo);
#endif

	return false;
}
