// ----------------------------------------------------------------
// File: mod_replayer.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/audio/base/audiodrv.h>
#include <framework/audio/base/mixer/mixer.h>
#include "mod_replayer.h"
#include "mod_channel.h"
#include "mod_sequencer.h"

F_ASSERT_STATIC(std::is_trivially_destructible_v<FModuleState>);

// ----------------------------------------------------------------
// Function:	FModuleEvent
// Description:	N/A
// ----------------------------------------------------------------
FModuleEvent::FModuleEvent(LType Type, uint8 iChannel, uint16 iVirtualChannel, int32 Parameter0, int32 Parameter1)
	: m_Type(Type)
	, m_iChannel(iChannel)
	, m_iVirtualChannel(iVirtualChannel)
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
	m_ExtraTicks = 0;

	m_Tick = 0;
	m_Row = 0;
	m_LastRow = m_Row;
	m_iOrder = 0;
	m_iPattern = 0;

	m_GlobalVolume = FMin(pSong->GetInitialGlobalVolume(), 64);
	m_GlobalMixerChanges = 0;

	m_bResetPattern = true;

	m_PlayedOrders.ClearBits();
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

	if (++m_Tick >= m_Speed + m_ExtraTicks)
	{
		m_Tick = 0;
		m_ExtraTicks = 0;
	}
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

	if (!CanPlayOrder(iOrder))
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
bool FModuleState::SetNextOrder(int Row)
{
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

	return SetOrder(m_iOrder + 1, Row);
}

// ----------------------------------------------------------------
// Function:	SetGlobalVolume
// Description:	Returns true if the global volume changed
// ----------------------------------------------------------------
bool FModuleState::SetGlobalVolume(int GlobalVolume)
{
	GlobalVolume = FClamp(GlobalVolume, 0, 64);
	if (GlobalVolume != m_GlobalVolume)
	{
		m_GlobalVolume = GlobalVolume;
		return true;
	}

	return false;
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

		rChannel = m_pSequencer->CreateChannel();
		rChannel->Initialize(m_pSong, i);
		rChannel->SetPanning(m_pSong->GetInitialPanning(i));
	}

	m_pSequencer->CollectVirtualChannels(m_Channels, m_VirtualChannels);
	F_ASSERT(m_VirtualChannels.GetNum() <= F_MOD_MAX_VIRTUAL_CHANNELS);

	for (int i = 0; i < m_VirtualChannels.GetNum(); i++)
		F_ASSERT(m_VirtualChannels[i]->GetVirtualChannel() == i);
}

// ----------------------------------------------------------------
// Function:	FreeChannels
// Description:	N/A
// ----------------------------------------------------------------
void FModuleReplayer::FreeChannels()
{
	m_VirtualChannels.Clear();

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

	m_pSequencer.Reset();

	if (pSong->IsLoaded())
	{
		m_State.ResetSong(pSong);
		m_pSequencer = FModuleSequencer::Create(pSong, &m_State);
		m_pSong = pSong;
		m_bEndOfSong = false;

		if (!m_pSequencer->SetFirstOrder())
			m_bEndOfSong = true;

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
			if (m_pSequencer->StepPatternDelay())
				ProcessEffects();
			else
				ProcessRow();
		}
		else
		{
			ProcessEffects();
		}

		// Process virtual channels
		m_pSequencer->ProcessVirtualChannels();

		// Update mixer
		for (FModuleVirtualChannel* pVirtualChannel : m_VirtualChannels)
		{
			pVirtualChannel->FlagMixerChange(m_State.m_GlobalMixerChanges);
			pVirtualChannel->ApplyMixerChanges(rFrame);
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
	m_pSequencer->ResetRow();

	// End of pattern?
	if (m_State.m_Row >= m_pSong->GetPattern(m_State.m_iPattern).GetNumRows())
	{
		if (!SetNextOrder())
			return;
	}

	// Reset on new pattern
	if (m_State.CheckResetPattern())
	{
		m_pSequencer->ResetPattern();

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
	m_State.StepRow();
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
// Function:	SetNextOrder
// Description:	N/A
// ----------------------------------------------------------------
bool FModuleReplayer::SetNextOrder()
{
	if (!m_pSequencer->SetNextOrder())
	{
		m_bEndOfSong = true;
		return false;
	}

	//for (FModuleChannel* pChannel : m_Channels)
	//	pChannel->ResetPattern(&m_State);

	return true;
}
