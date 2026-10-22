// ----------------------------------------------------------------
// File: mod_sections.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/container/array.h>
#include <framework/base/time/time.h>

class FModuleSong;
class FModuleState;

// ----------------------------------------------------------------
// Class:		FModuleSections
// Description:	Sections are subsongs in a module
// ----------------------------------------------------------------
class FModuleSections
{
	struct LSection
	{
		int m_iFirst = 0;				// Index of the first order of the section in m_Orders
		int m_nOrders = 0;				// Number of orders the section plays
		FDuration m_Length;				// Section length
	};

public:
	// Clear
	void Clear();
	// Build sections
	void Build(const FModuleSong*);

	// Returns the section and time of the playing order or -1 if no section has the order
	int FindPlaying(const FModuleState& State, FDuration& rTime) const;

	// Returns the number of sections
	int GetNum() const { return m_Sections.GetNum(); }
	// Returns the number of orders a section plays
	int GetNumOrders(int iSection) const { return m_Sections[iSection].m_nOrders; }
	// Returns the first order of a section
	int GetStartOrder(int iSection) const { return GetOrder(iSection, 0); }
	// Returns an order a section plays by its index in play order
	int GetOrder(int iSection, int iPlayOrder) const;
	// Returns the length of a section
	FDuration GetLength(int iSection) const { return m_Sections[iSection].m_Length; }
	// Returns true if the section exists
	bool IsValidIndex(int iSection) const { return m_Sections.IsValidIndex(iSection); }

private:
	FArray<int> m_Orders;
	FArray<FDuration> m_OrderTimes;
	FArray<LSection> m_Sections;
};

// ----------------------------------------------------------------
// Function:	GetOrder
// Description:	N/A
// ----------------------------------------------------------------
inline int FModuleSections::GetOrder(int iSection, int iPlayOrder) const
{
	const LSection& Section = m_Sections[iSection];
	F_ASSERT(iPlayOrder >= 0 && iPlayOrder < Section.m_nOrders);

	return m_Orders[Section.m_iFirst + iPlayOrder];
}
