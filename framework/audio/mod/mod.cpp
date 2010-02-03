// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: mod.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/hash.h>
#include <framework/base/stream.h>
#include "mod.h"

using namespace NFramework;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	IsEmpty
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CMod::CNote::IsEmpty() const
{
	return m_Note == -1 && m_iInstrument == -1 && m_Effect == 0 && m_EffectParam == 0 && m_VolumeColumn == 0;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CPattern
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CMod::CPattern::CPattern() : m_pNotes(0x0), m_nNotes(0), m_Length(0)
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	~CPattern
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CMod::CPattern::~CPattern()
{
	F_SAFEARRAYDELETE(m_pNotes);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Allocate
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CMod::CPattern::Allocate(int nNotes)
{
	m_pNotes = FNew CNote [nNotes];
	m_nNotes = nNotes;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetNote
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
const CMod::CNote& CMod::CPattern::GetNote(int Index)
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

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CMod
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CMod::CMod()
{
	m_pPatterns = 0x0;
	m_pInstruments = 0x0;

	CleanUp();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	~CMod
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CMod::~CMod()
{
	CleanUp();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CleanUp
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CMod::CleanUp()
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

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	PrepareForPlaying
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CMod::Prepare()
{
	for (int i = 0; i < m_nInstruments; i++)
		m_pInstruments[i].Prepare();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	IsValidNote
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CMod::IsValidNote(int iInst, int Note) const
{
	return IsValidInstrument(iInst) && 
           m_pInstruments[iInst].IsValidSample(m_pInstruments[iInst].m_SampleTable[Note]) &&
           m_pInstruments[iInst].GetSampleForNote(Note)->m_bValid;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	IsValidInstrument
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CMod::IsValidInstrument(int iInst) const
{
	return iInst >= 0 && iInst < m_nInstruments && m_pInstruments[iInst].m_bValid && m_pInstruments[iInst].GetNumSamples() > 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AllocatePatterns
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CMod::AllocatePatterns(int n)
{
	F_ASSERT(m_pPatterns == 0x0);
	F_ASSERT(n > 0 && n <= MOD_MAX_PATTERNS);

	m_nPatterns = n;
	m_pPatterns = FNew CPattern [n];
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AllocateInstrument
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CMod::AllocateInstruments(int n)
{
	F_ASSERT(m_pInstruments == 0x0);
	F_ASSERT(n > 0 && n <= MOD_MAX_INSTRUMENTS);

	m_nInstruments = n;
	m_pInstruments = FNew CInstrument [n];
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Load
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CMod::Load(CInputStream &rStream, CModInfo *pModuleInfo)
{
	if (!rStream.IsReady())
		return false;

#ifdef MODULE_MOD
	if (rStream.GetFormatHash() == Hash32("mod"))
		return LoadMOD(rStream, pModuleInfo);
#endif
#ifdef MODULE_MTM
	if (rStream.GetFormatHash() == Hash32("mtm"))
		return LoadMTM(rStream, pModuleInfo);
#endif
#ifdef MODULE_S3M
	if (rStream.GetFormatHash() == Hash32("s3m"))
		return LoadS3M(rStream, pModuleInfo);
#endif
#ifdef MODULE_XM
	if (rStream.GetFormatHash() == Hash32("xm"))
		return LoadXM(rStream, pModuleInfo);
#endif

	return false;
}
