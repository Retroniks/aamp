// ----------------------------------------------------------------
// File: mod_pattern.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include "mod_pattern.h"

// ----------------------------------------------------------------
// Function:	IsEmpty
// Description: N/A
// ----------------------------------------------------------------
bool FModuleNote::IsEmpty() const
{
	return m_Note == -1 && m_iInstrument == -1 && m_Effect == 0 && m_EffectParam == 0 && m_VolumeColumn == 0;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	FModulePattern
// Description: N/A
// ----------------------------------------------------------------
FModulePattern::FModulePattern() : m_pNotes(nullptr), m_nNotes(0), m_Length(0)
{
}

// ----------------------------------------------------------------
// Function:	~FModulePattern
// Description: N/A
// ----------------------------------------------------------------
FModulePattern::~FModulePattern()
{
	F_SAFEARRAYDELETE(m_pNotes);
}

// ----------------------------------------------------------------
// Function:	Allocate
// Description: N/A
// ----------------------------------------------------------------
void FModulePattern::Allocate(int nNotes)
{
	F_ASSERT(m_pNotes == nullptr);

	m_nNotes = nNotes;

	if (nNotes > 0)
		m_pNotes = new FModuleNote [nNotes];
}

// ----------------------------------------------------------------
// Function:	GetNote
// Description: N/A
// ----------------------------------------------------------------
const FModuleNote& FModulePattern::GetNote(int Index)
{
	static uint16 CachedIndex; // Cache last note index (the cache will only be wrong when a jump happens)
	static FModuleNote EmptyNote;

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
