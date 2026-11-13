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
const FModuleNote& FModulePattern::GetNote(int Index) const
{
	static constinit FModuleNote EmptyNote;

	const FArrayView<const FModuleNote> Notes = GetNotes(Index);

	return Notes.GetNum() > 0 ? Notes.GetLast() : EmptyNote;
}

// ----------------------------------------------------------------
// Function:	GetNotes
// Description:	N/A
// ----------------------------------------------------------------
FArrayView<const FModuleNote> FModulePattern::GetNotes(int Index) const
{
	const int iFirst = m_Notes.LowerBound([Index](const FModuleNote& Note) { return Note.m_Index < Index; }).GetValueOr(m_Notes.GetNum());

	int iEnd = iFirst;
	while (iEnd < m_Notes.GetNum() && m_Notes[iEnd].m_Index == Index)
		iEnd++;

	return FArrayView<const FModuleNote>(m_Notes.GetPtr() + iFirst, iEnd - iFirst);
}
