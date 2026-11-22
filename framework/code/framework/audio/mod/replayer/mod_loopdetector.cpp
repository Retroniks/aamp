// ----------------------------------------------------------------
// File: mod_loopdetector.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include "mod_loopdetector.h"

// ----------------------------------------------------------------
// Function:	FModuleLoopDetector
// Description:	N/A
// ----------------------------------------------------------------
FModuleLoopDetector::FModuleLoopDetector(const FModuleSong* pSong, int RowLimit) : m_pSong(pSong)
{
	m_Rows.Create(pSong, RowLimit);
}

// ----------------------------------------------------------------
// Function:	StartSection
// Description:	N/A
// ----------------------------------------------------------------
void FModuleLoopDetector::StartSection()
{
	m_LoopStates.Clear();
	m_HighestRow = -1;
}

// ----------------------------------------------------------------
// Function:	Visit
// Description:	N/A
// ----------------------------------------------------------------
bool FModuleLoopDetector::Visit(int iOrder, int Row, bool bNewEntry, uint64 LoopState)
{
	// Rows only go back within an order entry when a pattern loop jumps
	const bool bLoopedBack = !bNewEntry && Row <= m_HighestRow;
	if (!bLoopedBack)
		m_HighestRow = Row;

	bool bNew;

	if (LoopState != 0)
	{
		// Repeats if the loop states played before
		bNew = m_LoopStates.GetNum() < MAX_LOOP_STATES && m_LoopStates.Insert(LoopState);
		AddOrder(iOrder);
	}
	else if (IsTracking())
	{
		// Repeats if the row played before
		bNew = AddRow(iOrder, Row);
	}
	else
	{
		// Repeats on a loop back or an order entered again
		bNew = !bLoopedBack && (!bNewEntry || !m_Orders.GetBit(uint(iOrder)));
		AddOrder(iOrder);
	}

	return bNew;
}

// ----------------------------------------------------------------
// Function:	AddRow
// Description:	N/A
// ----------------------------------------------------------------
bool FModuleLoopDetector::AddRow(int iOrder, int Row)
{
	AddOrder(iOrder);
	bool* pPlayed = m_Rows.FindOrAdd(iOrder, Row);
	return pPlayed == nullptr || !FExchange(*pPlayed, true);
}

// ----------------------------------------------------------------
// Function:	HasPlayed
// Description:	N/A
// ----------------------------------------------------------------
bool FModuleLoopDetector::HasPlayed(int iOrder, int Row, uint64 LoopState) const
{
	return LoopState != 0 ? m_LoopStates.Exists(LoopState) : m_Rows.Get(iOrder, Row);
}

// ----------------------------------------------------------------
// Function:	FindNextSectionStart
// Description:	N/A
// ----------------------------------------------------------------
int FModuleLoopDetector::FindNextSectionStart() const
{
	const int nOrders = m_pSong->GetNumOrders();

	int iOrder = 0;
	while (iOrder < nOrders && (m_Orders.GetBit(uint(iOrder)) || !m_pSong->IsPatternStored(m_pSong->GetOrder(iOrder))))
		iOrder++;

	return iOrder < nOrders ? iOrder : -1;
}
