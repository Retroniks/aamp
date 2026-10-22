// ----------------------------------------------------------------
// File: mod_sections.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include "mod_sections.h"
#include "mod_replayer.h"

// ----------------------------------------------------------------
// Function:	Clear
// Description:	N/A
// ----------------------------------------------------------------
void FModuleSections::Clear()
{
	m_Orders.Clear();
	m_OrderTimes.Clear();
	m_Sections.Clear();
}

// ----------------------------------------------------------------
// Function:	Build
// Description:	N/A
// ----------------------------------------------------------------
void FModuleSections::Build(const FModuleSong* pSong)
{
	Clear();

	FModuleReplayer Replayer;
	FModuleFrame Frame;

	Replayer.SetLoopMode(FModuleLoopMode::NEVER);
	Replayer.SetSectionTimeLimit(FDuration::FromSecondsI64(2 * 3600));
	Replayer.Load(pSong);

	int nOrderEntries = 0;

	while (Replayer.RenderFrame(Frame))
	{
		const FModuleState& State = Replayer.GetState();

		if (State.GetSection() >= m_Sections.GetNum())
		{
			LSection Section;
			Section.m_iFirst = m_Orders.GetNum();
			m_Sections.PushBack(Section);
		}

		LSection& rSection = m_Sections.GetLast();

		if (State.GetNumOrderEntries() != nOrderEntries)
		{
			nOrderEntries = State.GetNumOrderEntries();

			m_Orders.PushBack(State.GetOrder());
			m_OrderTimes.PushBack(rSection.m_Length);
			rSection.m_nOrders++;
		}

		rSection.m_Length += State.GetTickLength();
	}
}

// ----------------------------------------------------------------
// Function:	FindPlaying
// Description:	N/A
// ----------------------------------------------------------------
int FModuleSections::FindPlaying(const FModuleState& State, FDuration& rTime) const
{
	const FValidatedIndex iFound = m_Orders.Find(State.GetOrder());
	if (!iFound.IsValid())
		return -1;

	rTime = m_OrderTimes[iFound.GetValue()] + State.GetOrderLength();

	for (int iSection = 0; iSection < m_Sections.GetNum(); iSection++)
	{
		const LSection& Section = m_Sections[iSection];
		if (iFound.GetValue() < Section.m_iFirst + Section.m_nOrders)
			return iSection;
	}

	F_ASSERT(false);

	return -1;
}
