// ----------------------------------------------------------------
// File: mod_pattern.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include "mod_pattern.h"

// ----------------------------------------------------------------
// Function:	IsEmpty
// Description:	N/A
// ----------------------------------------------------------------
bool FModuleNote::IsEmpty() const
{
	// IT runs a present cell even when every field in it is empty
	return m_Mask == 0 && m_NoteNumber == -1 && m_iInstrument == -1 && m_Effect == 0 && m_EffectParam == 0 && m_VolumeColumn == 0;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	FModulePattern
// Description:	N/A
// ----------------------------------------------------------------
FModulePattern::FModulePattern() : m_nRows(0)
{
}

// ----------------------------------------------------------------
// Function:	~FModulePattern
// Description:	N/A
// ----------------------------------------------------------------
FModulePattern::~FModulePattern()
{
}

// ----------------------------------------------------------------
// Function:	Construct
// Description:	N/A
// ----------------------------------------------------------------
void FModulePattern::Construct(const FArray<FModuleNote>& Notes, int nRows)
{
	m_Notes = Notes;
	m_nRows = uint16(nRows);
}

// ----------------------------------------------------------------
// Function:	ConstructEmpty
// Description:	N/A
// ----------------------------------------------------------------
void FModulePattern::ConstructEmpty(int nRows)
{
	m_Notes.ClearAndDeallocate();
	m_nRows = uint16(nRows);
}

// ----------------------------------------------------------------
// Function:	GetNote
// Description:	N/A
// ----------------------------------------------------------------
const FModuleNote& FModulePattern::GetNote(int Index, int& rCachedIndex) const
{
	static FModuleNote EmptyNote;

	// If the caches index is wrong, begin search from 0
	if (rCachedIndex < 0 || rCachedIndex >= m_Notes.GetNum() || m_Notes[rCachedIndex].m_Index > Index)
		rCachedIndex = 0;

	// Search for this note
	for (int i = rCachedIndex; i < m_Notes.GetNum(); i++)
	{
		if (m_Notes[i].m_Index == Index)
		{
			// Found note
			rCachedIndex = i;
			return m_Notes[i];
		}
		else if (m_Notes[i].m_Index > Index)
		{
			// Empty note found
			rCachedIndex = i;
			return EmptyNote;
		}
	}

	return EmptyNote;
}
