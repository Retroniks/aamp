// ----------------------------------------------------------------
// File: mod_sequencer_st2.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/audio/mod/replayer/mod_replayer.h>
#include "mod_sequencer_st2.h"
#include "mod_channel_st2.h"

// Tick rate decrease per tempo step of each speed
constexpr uint8 ST2_TEMPO_TABLE[16] = { 140, 50, 25, 15, 10, 7, 6, 4, 3, 3, 2, 2, 2, 2, 1, 1 };

// ----------------------------------------------------------------
// Function:	FModuleSequencer_ST2
// Description:	N/A
// ----------------------------------------------------------------
FModuleSequencer_ST2::FModuleSequencer_ST2(const FModuleSong* pSong, FModuleState* pState)
	: FModuleSequencer(pState)
	, m_pSong(static_cast<const FModuleSong_ST2*>(pSong))
{
	F_ASSERT(pSong->IsTracker(FModuleTracker::SCREAM_TRACKER_2));
}

// ----------------------------------------------------------------
// Function:	CreateChannel
// Description:	N/A
// ----------------------------------------------------------------
FModuleChannel* FModuleSequencer_ST2::CreateChannel()
{
	return new FModuleChannel_ST2(this);
}

// ----------------------------------------------------------------
// Function:	SetStartOrder
// Description:	The first tick plays at the tempo of the header
// ----------------------------------------------------------------
bool FModuleSequencer_ST2::SetStartOrder(int iOrder)
{
	DoSetTempo(GetSong()->GetTempoByte());
	m_TickRate = m_NextTickRate;
	m_PlayedTickRate = m_NextTickRate;
	m_pState->SetTempo(m_TickRate * 5 / 2, m_TickRate & 1 ? 128 : 0);

	m_iFirstOrder = uint16(iOrder);
	m_iNextOrder = uint16(iOrder);

	return EnterNextOrder();
}

// ----------------------------------------------------------------
// Function:	ResetRow
// Description:	The C2 rate before the first sample of a row is unknown in ST2, so it is the default
// ----------------------------------------------------------------
bool FModuleSequencer_ST2::ResetRow()
{
	m_RowC2Frequency = FModuleSong_ST2::C2_FREQUENCY;

	if (FExchange(m_bChangePattern, false))
		EnterNextOrder();

	return false;
}

// ----------------------------------------------------------------
// Function:	SetNextOrder
// Description:	N/A
// ----------------------------------------------------------------
bool FModuleSequencer_ST2::SetNextOrder()
{
	if (m_bEnded)
		return false;

	return EnterNextOrder();
}

// ----------------------------------------------------------------
// Function:	ProcessVirtualChannels
// Description:	A tempo change applies one tick late
// ----------------------------------------------------------------
void FModuleSequencer_ST2::ProcessVirtualChannels()
{
	m_pState->SetTempo(m_TickRate * 5 / 2, m_TickRate & 1 ? 128 : 0);
	m_PlayedTickRate = m_TickRate;
	m_TickRate = m_NextTickRate;
}

// ----------------------------------------------------------------
// Function:	DoSetTempo
// Description:	Speed 0 reads a row every tick
// ----------------------------------------------------------------
void FModuleSequencer_ST2::DoSetTempo(const uint8 Tempo)
{
	m_pState->SetSpeed(FMax(Tempo >> 4, 1));
	m_NextTickRate = uint8(GetTickRate(Tempo));
}

// ----------------------------------------------------------------
// Function:	DoPatternJump
// Description:	N/A
// ----------------------------------------------------------------
void FModuleSequencer_ST2::DoPatternJump(const int iOrder)
{
	m_iNextOrder = uint16(iOrder);
}

// ----------------------------------------------------------------
// Function:	DoPatternBreak
// Description:	N/A
// ----------------------------------------------------------------
void FModuleSequencer_ST2::DoPatternBreak()
{
	m_bChangePattern = true;
}

// ----------------------------------------------------------------
// Function:	GetTickRate
// Description:	A rate below 1 plays at 1 tick per second
// ----------------------------------------------------------------
int FModuleSequencer_ST2::GetTickRate(const uint8 Tempo)
{
	return FMax(49 - (ST2_TEMPO_TABLE[Tempo >> 4] * (Tempo & 0xF) >> 4), 1);
}

// ----------------------------------------------------------------
// Function:	EnterNextOrder
// Description:	An order index past the list plays as the end of the list
// ----------------------------------------------------------------
bool FModuleSequencer_ST2::EnterNextOrder()
{
	const FModuleSong_ST2* pSong = GetSong();
	int iOrder = m_iNextOrder;

	if (iOrder >= pSong->GetNumOrders())
	{
		if (pSong->IsEndStop())
		{
			m_bEnded = true;
			m_pState->SetRow(FModuleSong_ST2::NUM_ROWS);
			return false;
		}

		iOrder = m_iFirstOrder;
	}

	m_iNextOrder = uint16(iOrder + 1);

	return m_pState->SetOrder(iOrder, 0);
}
