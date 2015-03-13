// ----------------------------------------------------------------
// File: mod.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/hash/hash.h>
#include <framework/base/stream/stream.h>
#include "mod.h"

// ----------------------------------------------------------------
// Function:	IsEmpty
// Description: N/A
// ----------------------------------------------------------------
bool FMODSong::LNote::IsEmpty() const
{
	return m_Note == -1 && m_iInstrument == -1 && m_Effect == 0 && m_EffectParam == 0 && m_VolumeColumn == 0;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	LPattern
// Description: N/A
// ----------------------------------------------------------------
FMODSong::LPattern::LPattern() : m_pNotes(nullptr), m_nNotes(0), m_Length(0)
{
}

// ----------------------------------------------------------------
// Function:	~LPattern
// Description: N/A
// ----------------------------------------------------------------
FMODSong::LPattern::~LPattern()
{
	F_SAFEARRAYDELETE(m_pNotes);
}

// ----------------------------------------------------------------
// Function:	Allocate
// Description: N/A
// ----------------------------------------------------------------
void FMODSong::LPattern::Allocate(int nNotes)
{
	F_ASSERT(m_pNotes == nullptr);

	m_nNotes = nNotes;

	if (nNotes > 0)
		m_pNotes = new LNote [nNotes];
}

// ----------------------------------------------------------------
// Function:	GetNote
// Description: N/A
// ----------------------------------------------------------------
const FMODSong::LNote& FMODSong::LPattern::GetNote(int Index)
{
	static uint16 CachedIndex; // Cache last note index (the cache will only be wrong when a jump happens)
	static LNote EmptyNote;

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

// ----------------------------------------------------------------
// Function:	FMODSong
// Description: N/A
// ----------------------------------------------------------------
FMODSong::FMODSong()
{
	m_pPatterns = nullptr;
	m_pInstruments = nullptr;

	CleanUp();
}

// ----------------------------------------------------------------
// Function:	~FMODSong
// Description: N/A
// ----------------------------------------------------------------
FMODSong::~FMODSong()
{
	CleanUp();
}

// ----------------------------------------------------------------
// Function:	CleanUp
// Description: N/A
// ----------------------------------------------------------------
void FMODSong::CleanUp()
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
void FMODSong::Prepare()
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
bool FMODSong::IsValidNote(int iInst, int Note) const
{
	return IsValidInstrument(iInst) &&
	       m_pInstruments[iInst].IsValidSample(m_pInstruments[iInst].m_SampleTable[Note]) &&
	       m_pInstruments[iInst].GetSampleForNote(Note)->m_bValid;
}

// ----------------------------------------------------------------
// Function:	IsValidInstrument
// Description: N/A
// ----------------------------------------------------------------
bool FMODSong::IsValidInstrument(int iInst) const
{
	return iInst >= 0 && iInst < m_nInstruments && m_pInstruments[iInst].m_bValid && m_pInstruments[iInst].GetNumSamples() > 0;
}

// ----------------------------------------------------------------
// Function:	AllocatePatterns
// Description: N/A
// ----------------------------------------------------------------
void FMODSong::AllocatePatterns(int n)
{
	F_ASSERT(m_pPatterns == nullptr);
	F_ASSERT(n > 0 && n <= MOD_MAX_PATTERNS);

	m_nPatterns = n;
	m_pPatterns = new LPattern [n];
}

// ----------------------------------------------------------------
// Function:	AllocateInstrument
// Description: N/A
// ----------------------------------------------------------------
void FMODSong::AllocateInstruments(int n)
{
	F_ASSERT(m_pInstruments == nullptr);
	F_ASSERT(n >= 0 && n <= MOD_MAX_INSTRUMENTS);

	m_nInstruments = n;
	m_pInstruments = n > 0 ? new LInstrument [n] : nullptr;
}

// ----------------------------------------------------------------
// Function:	Load
// Description: N/A
// ----------------------------------------------------------------
bool FMODSong::Load(FInputStream& rStream, FMODInfo* pModuleInfo)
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
