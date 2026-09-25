// ----------------------------------------------------------------
// File: mod_replayer.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/audio/base/audiodrv.h>
#include <framework/audio/base/mixer/mixer.h>
#include "mod_replayer.h"
#include "mod_channel_pt.h"
#include "mod_channel_st3.h"
#include "mod_channel_ft2.h"

F_ASSERT_STATIC(std::is_trivially_destructible_v<FModuleState>);

// ----------------------------------------------------------------
// Function:	FModuleEvent
// Description:	N/A
// ----------------------------------------------------------------
FModuleEvent::FModuleEvent(LType Type, uint8 iChannel, int32 Parameter0, int32 Parameter1)
	: m_Type(Type)
	, m_iChannel(iChannel)
	, m_Parameter0(Parameter0)
	, m_Parameter1(Parameter1)
{
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	FModuleState
// Description:	N/A
// ----------------------------------------------------------------
FModuleState::FModuleState()
{
	FMemory::Zero(*this);
}

// ----------------------------------------------------------------
// Function:	ResetSong
// Description:	N/A
// ----------------------------------------------------------------
void FModuleState::ResetSong(const FModuleSong* pSong)
{
	m_pSong = pSong;
	m_Tempo = pSong->GetInitialTempo();
	m_Speed = pSong->GetInitialSpeed();

	m_Tick = 0;
	m_Row = 0;
	m_LastRow = m_Row;
	m_iOrder = 0;
	m_iPattern = 0;

	m_GlobalVolume = 64;
	m_GlobalMixerChanges = 0;

	m_PatternDelay = 0;
	m_PatternBreakRow = 0;
	m_PatternBreakOrder = -1;
	m_PatternRepeatPos = -1;
	m_BreakPos_FT2 = 0;
	m_bPatternBreak = false;

	m_bResetPattern = true;

	m_PlayedOrders.ClearBits();
}

// ----------------------------------------------------------------
// Function:	ResetRow
// Description:	N/A
// ----------------------------------------------------------------
bool FModuleState::ResetRow()
{
	const bool bFT2 = m_pSong->IsTracker(FModuleSong::TRACKER_FT2);
	bool bMoved = false;

	// Pattern break
	{
		bool bPatternBreak = m_bPatternBreak;

		// ST3: Only do pattern break if repeat pos is not set
		if (m_pSong->IsTracker(FModuleSong::TRACKER_ST3))
			bPatternBreak &= m_PatternRepeatPos < 0;

		if (bPatternBreak)
		{
			// FT2: The new order starts at the row of the last E6x, Bxx or Dxx on the row
			const int iOrder = (m_PatternBreakOrder >= 0) ? m_PatternBreakOrder : (m_iOrder + 1);
			bMoved = SetOrder(iOrder, bFT2 ? m_BreakPos_FT2 : m_PatternBreakRow);

			if (bFT2 && bMoved)
				m_BreakPos_FT2 = 0;
		}
	}

	// Pattern repeat. In FT2 a break on the same row wins unless NEVER loop mode dropped it
	if (m_PatternRepeatPos >= 0 && !(bFT2 && bMoved))
	{
		m_Row = m_PatternRepeatPos;
		m_BreakPos_FT2 = m_PatternRepeatPos;
		bMoved = true;
	}

	m_bPatternBreak = false;
	m_PatternBreakRow = 0;
	m_PatternRepeatPos = -1;
	m_PatternBreakOrder = -1;

	return bMoved;
}

// ----------------------------------------------------------------
// Function:	ResetTick
// Description:	N/A
// ----------------------------------------------------------------
void FModuleState::ResetTick()
{
	m_GlobalMixerChanges = 0;
}

// ----------------------------------------------------------------
// Function:	StepTick
// Description:	N/A
// ----------------------------------------------------------------
void FModuleState::StepTick()
{
	m_LastTick = m_Tick;

	if (++m_Tick >= m_Speed)
		m_Tick = 0;
}

// ----------------------------------------------------------------
// Function:	GetNormalizedPosition
// Description:	N/A
// ----------------------------------------------------------------
float32 FModuleState::GetNormalizedPosition() const
{
	const FModulePattern& Pattern = m_pSong->GetPattern(m_iPattern);
	const int nOrders = m_pSong->GetNumOrders();
	const int nRows = Pattern.GetNumRows();
	const int Row = FMin(m_Row, nRows);

	if (F_VERIFY(nOrders > 0) && F_VERIFY(nRows > 0))
		return float32(m_iOrder * nRows + Row) / float32(nRows * nOrders);
	else
		return 0.0f;
}

// ----------------------------------------------------------------
// Function:	SetOrder
// Description:	N/A
// ----------------------------------------------------------------
bool FModuleState::SetOrder(int iOrder, int Row)
{
	if (iOrder >= m_pSong->GetNumOrders())
		iOrder = m_pSong->GetRestartPosition();

	if (m_LoopMode == FModuleLoopMode::NEVER && m_PlayedOrders.GetBit(iOrder))
		return false;

	m_PlayedOrders.SetBit(iOrder, true);

	const int iPattern = m_pSong->GetOrder(iOrder);
	if (m_pSong->IsValidPattern(iPattern))
	{
		m_Row = Row;
		m_iOrder = iOrder;
		m_iPattern = iPattern;
		m_bResetPattern = true;

		return true;
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	SetNextOrder
// Description:	N/A
// ----------------------------------------------------------------
bool FModuleState::SetNextOrder()
{
	int StartingRow = 0;

	// FT2: Starting row is affected by the last pattern repeat
	if (m_pSong->IsTracker(FModuleSong::TRACKER_FT2))
	{
		StartingRow = m_BreakPos_FT2;
		m_BreakPos_FT2 = 0;
	}

	const bool bLastOrder = m_iOrder == m_pSong->GetNumOrders() - 1;
	if (bLastOrder)
	{
		if (m_LoopMode == FModuleLoopMode::ALWAYS)
		{
			// Restart
			ResetSong(m_pSong);
			return SetOrder(m_pSong->GetRestartPosition(), 0);
		}
		else
			return false;
	}

	return SetOrder(m_iOrder + 1, StartingRow);
}

// ----------------------------------------------------------------
// Function:	SetGlobalVolume
// Description:	N/A
// ----------------------------------------------------------------
void FModuleState::SetGlobalVolume(int GlobalVolume)
{
	GlobalVolume = FClamp(GlobalVolume, 0, 64);
	if (GlobalVolume != m_GlobalVolume)
	{
		m_GlobalVolume = GlobalVolume;

		// Global volume is deferred in ST3
		if (!m_pSong->IsTracker(FModuleSong::TRACKER_ST3))
			m_GlobalMixerChanges |= F_MOD_MIXERCHANGE_VOLUME;
	}
}

// ----------------------------------------------------------------
// Function:	SetPatternJump
// Description:	N/A
// ----------------------------------------------------------------
void FModuleState::SetPatternJump(int iOrder)
{
	if (iOrder >= m_pSong->GetNumOrders())
		iOrder = 0; // TODO: Verify this

	if (m_LoopMode == FModuleLoopMode::NEVER && m_PlayedOrders.GetBit(iOrder))
		return;

	m_bPatternBreak = true;
	m_PatternBreakOrder = iOrder;

	// ST3: No row reset
	if (!m_pSong->IsTracker(FModuleSong::TRACKER_ST3))
		m_PatternBreakRow = 0;

	m_BreakPos_FT2 = 0;
}

// ----------------------------------------------------------------
// Function:	SetPatternBreak
// Description:	N/A
// ----------------------------------------------------------------
void FModuleState::SetPatternBreak(int Row)
{
	m_bPatternBreak = true;
	m_PatternBreakRow = Row;
	m_BreakPos_FT2 = Row;
}

// ----------------------------------------------------------------
// Function:	SetPatternRepeatPos
// Description:	N/A
// ----------------------------------------------------------------
void FModuleState::SetPatternRepeatPos(int Pos)
{
	m_PatternRepeatPos = Pos;
	m_BreakPos_FT2 = Pos;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	FModuleReplayer
// Description:	N/A
// ----------------------------------------------------------------
FModuleReplayer::FModuleReplayer()
{
	m_pSong = nullptr;
	m_bEndOfSong = false;
	m_CachedNoteIndex = 0;
}

// ----------------------------------------------------------------
// Function:	~FModuleReplayer
// Description:	N/A
// ----------------------------------------------------------------
FModuleReplayer::~FModuleReplayer()
{
	FreeChannels();
}

// ----------------------------------------------------------------
// Function:	AllocateChannels
// Description:	N/A
// ----------------------------------------------------------------
void FModuleReplayer::AllocateChannels()
{
	m_Channels.SetNum(m_pSong->GetNumChannels());

	for (int i = 0; i < m_Channels.GetNum(); i++)
	{
		FModuleChannel*& rChannel = m_Channels[i];
		F_ASSERT(rChannel == nullptr);

		if (m_pSong->IsTracker(FModuleSong::TRACKER_PT))
			rChannel = new FModuleChannel_PT;
		else if (m_pSong->IsTracker(FModuleSong::TRACKER_ST3))
			rChannel = new FModuleChannel_ST3;
		else if (m_pSong->IsTracker(FModuleSong::TRACKER_FT2))
			rChannel = new FModuleChannel_FT2;

		F_ASSERT(rChannel != nullptr);

		rChannel->Initialize(m_pSong, i);
		rChannel->SetPanning(m_pSong->GetInitialPanning(i));
	}
}

// ----------------------------------------------------------------
// Function:	FreeChannels
// Description:	N/A
// ----------------------------------------------------------------
void FModuleReplayer::FreeChannels()
{
	for (int i = 0; i < m_Channels.GetNum(); i++)
		delete m_Channels[i];

	m_Channels.Clear();
}

// ----------------------------------------------------------------
// Function:	Load
// Description:	N/A
// ----------------------------------------------------------------
bool FModuleReplayer::Load(const FModuleSong* pSong)
{
	FreeChannels();

	if (pSong->IsLoaded())
	{
		m_State.ResetSong(pSong);
		m_pSong = pSong;
		m_bEndOfSong = false;

		SetOrder(0, 0);
		AllocateChannels();

		return true;
	}

	m_pSong = nullptr;
	m_bEndOfSong = true;

	return false;
}

// ----------------------------------------------------------------
// Function:	RenderFrame
// Description:	N/A
// ----------------------------------------------------------------
bool FModuleReplayer::RenderFrame(FModuleFrame& rFrame)
{
	// Speed 0 ends the song after the tick that set it
	if (m_State.GetSpeed() == 0)
		m_bEndOfSong = true;

	if (!m_bEndOfSong)
	{
		rFrame.m_Events.Clear();

		// Reset for every tick
		m_State.ResetTick();

		// Process
		if (m_State.GetTick() == 0)
		{
			if (m_State.m_PatternDelay > 0)
			{
				// FT2: A break, jump or repeat on a pattern delay row happens after the first pass and the row it goes to is not read
				if (m_pSong->IsTracker(FModuleSong::TRACKER_FT2) && m_State.ResetRow())
					m_State.m_LastRow = m_State.m_Row++;

				m_State.m_PatternDelay--;
				ProcessEffects();
			}
			else
				ProcessRow();
		}
		else
		{
			ProcessEffects();
		}

		// Update mixer
		for (FModuleChannel* pChannel : m_Channels)
		{
			pChannel->FlagMixerChange(m_State.m_GlobalMixerChanges);
			pChannel->ApplyMixerChanges(&m_State, rFrame);
		}

		// Step next tick
		m_State.StepTick();

		// Copy state
		rFrame.m_State = m_State;
	}

	return !m_bEndOfSong;
}

// ----------------------------------------------------------------
// Function:	SetLoopMode
// Description:	N/A
// ----------------------------------------------------------------
void FModuleReplayer::SetLoopMode(FModuleLoopMode LoopMode)
{
	m_State.SetLoopMode(LoopMode);
}

// ----------------------------------------------------------------
// Function:	ProcessRow
// Description:	N/A
// ----------------------------------------------------------------
void FModuleReplayer::ProcessRow()
{
	m_State.ResetRow();

	// End of pattern?
	if (m_State.m_Row >= m_pSong->GetPattern(m_State.m_iPattern).GetNumRows())
	{
		if (!SetNextOrder())
			return;
	}

	// Reset on new pattern
	if (m_State.CheckResetPattern())
	{
		for (FModuleChannel* pChannel : m_Channels)
			pChannel->ResetPattern(&m_State);
	}

	// Process each channel
	{
		const FModulePattern& Pattern = m_pSong->GetPattern(m_State.m_iPattern);
		int NodeIndex = m_State.m_Row * m_Channels.GetNum();

		for (FModuleChannel* pChannel : m_Channels)
		{
			const FModuleNote& Note = Pattern.GetNote(NodeIndex++, m_CachedNoteIndex);
			pChannel->ProcessRow(&m_State, Note);
		}
	}

	// Step row
	m_State.m_LastRow = m_State.m_Row++;
}

// ----------------------------------------------------------------
// Function:	ProcessEffects
// Description:	N/A
// ----------------------------------------------------------------
void FModuleReplayer::ProcessEffects()
{
	for (FModuleChannel* pChannel : m_Channels)
		pChannel->ProcessEffects(&m_State);
}

// ----------------------------------------------------------------
// Function:	SetOrder
// Description:	N/A
// ----------------------------------------------------------------
bool FModuleReplayer::SetOrder(int iOrder, int Row)
{
	if (!m_State.SetOrder(iOrder, Row))
	{
		m_bEndOfSong = true;
		return false;
	}

	//for (FModuleChannel* pChannel : m_Channels)
	//	pChannel->ResetPattern(&m_State);

	return true;
}

// ----------------------------------------------------------------
// Function:	SetNextOrder
// Description:	N/A
// ----------------------------------------------------------------
bool FModuleReplayer::SetNextOrder()
{
	if (!m_State.SetNextOrder())
	{
		m_bEndOfSong = true;
		return false;
	}

	//for (FModuleChannel* pChannel : m_Channels)
	//	pChannel->ResetPattern(&m_State);

	return true;
}
