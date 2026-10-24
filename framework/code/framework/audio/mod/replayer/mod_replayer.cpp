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
	m_bSectionEnded = false;
	m_SectionLength = FDuration();
	m_OrderLength = FDuration();
}

// ----------------------------------------------------------------
// Function:	ResetPlayedOrders
// Description:	N/A
// ----------------------------------------------------------------
void FModuleState::ResetPlayedOrders()
{
	m_PlayedOrders.ClearBits();
	m_nOrderEntries = 0;
	m_iSection = 0;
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
// Function:	SetOrder
// Description:	N/A
// ----------------------------------------------------------------
bool FModuleState::SetOrder(int iOrder, int Row)
{
	if (iOrder >= m_pSong->GetNumOrders())
		iOrder = m_pSong->GetRestartPosition();

	if (!CanPlayOrder(iOrder))
	{
		m_bSectionEnded = true;
		return false;
	}

	m_PlayedOrders.SetBit(iOrder, true);
	m_nOrderEntries++;
	m_OrderLength = FDuration();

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
		if (m_LoopMode == FModuleLoopMode::ALWAYS && !m_bSingleSection)
		{
			// Restart
			ResetSong(m_pSong);
			ResetPlayedOrders();
			return SetOrder(m_pSong->GetRestartPosition(), 0);
		}
		else
		{
			return false;
		}
	}

	return SetOrder(m_iOrder + 1, Row);
}

// ----------------------------------------------------------------
// Function:	CanPlayOrder
// Description:	N/A
// ----------------------------------------------------------------
bool FModuleState::CanPlayOrder(int iOrder) const
{
	return !IsLoopingDisabled() || !m_PlayedOrders.GetBit(iOrder);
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
// Function:	Start
// Description:	N/A
// ----------------------------------------------------------------
void FModuleReplayer::Start(int iStartOrder)
{
	FreeChannels();

	m_State.ResetSong(m_pSong);
	m_pSequencer = FModuleSequencer::Create(m_pSong, &m_State);
	m_bEndOfSong = !m_pSequencer->SetStartOrder(iStartOrder);
	m_PlayedLoopStates.m_nOrderEntries = -1;

	AllocateChannels();
}

// ----------------------------------------------------------------
// Function:	StartNextSection
// Description:	Only the played orders are kept, so the section plays like a song of its own
// ----------------------------------------------------------------
bool FModuleReplayer::StartNextSection(FModuleFrame& rFrame)
{
	m_bEndOfSong = true;

	if (m_State.GetLoopMode() != FModuleLoopMode::NEVER || m_State.IsPlayingSingleSection())
		return false;

	int iStartOrder = 0;
	while (iStartOrder < m_pSong->GetNumOrders() && (m_State.m_PlayedOrders.GetBit(iStartOrder) || !m_pSong->IsValidPattern(m_pSong->GetOrder(iStartOrder))))
		iStartOrder++;

	if (iStartOrder >= m_pSong->GetNumOrders())
		return false;

	// New channels start stopped with the filter off, so cut the voices of the section
	for (const FModuleVirtualChannel* pVirtualChannel : m_VirtualChannels)
	{
		if (pVirtualChannel->IsPlaying())
			rFrame.m_Events.PushBack(FModuleEvent(FModuleEvent::STOP, uint8(pVirtualChannel->GetChannel()), uint16(pVirtualChannel->GetVirtualChannel()), 0, 0));
		if (pVirtualChannel->GetFilterCutoff() >= 0)
			rFrame.m_Events.PushBack(FModuleEvent(FModuleEvent::RESONANT_FILTER, uint8(pVirtualChannel->GetChannel()), uint16(pVirtualChannel->GetVirtualChannel()), -1, 0));
	}

	Start(iStartOrder);
	m_State.m_iSection++;

	return !m_bEndOfSong;
}

// ----------------------------------------------------------------
// Function:	Load
// Description:	N/A
// ----------------------------------------------------------------
bool FModuleReplayer::Load(const FModuleSong* pSong)
{
	FreeChannels();

	m_pSequencer.Reset();
	m_State.m_bSingleSection = false;

	if (pSong->IsLoaded())
	{
		m_pSong = pSong;
		m_State.ResetPlayedOrders();
		Start(0);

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
	if (!m_bEndOfSong)
	{
		rFrame.m_Events.Clear();

		// Speed 0 ends the song or the section after the tick that set it
		const bool bSectionTooLong = !m_SectionTimeLimit.IsZero() && m_State.IsLoopingDisabled() && m_State.m_SectionLength >= m_SectionTimeLimit;
		if ((m_State.GetSpeed() == 0 || bSectionTooLong) && !StartNextSection(rFrame))
			return false;

		// Reset for every tick
		m_State.ResetTick();

		// Process
		if (m_State.GetTick() == 0)
		{
			// A jump on a repeated pattern delay row can end the section too
			const bool bPatternDelay = m_pSequencer->StepPatternDelay();
			const bool bPlaying = bPatternDelay ? !m_State.m_bSectionEnded : ProcessRow();

			// The next section plays its first row in this frame
			if (!bPlaying && StartNextSection(rFrame))
				ProcessRow();
			else if (bPatternDelay)
				ProcessEffects();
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
		const FDuration TickLength = m_State.GetTickLength();
		m_State.m_SectionLength += TickLength;
		m_State.m_OrderLength += TickLength;

		// Copy state
		rFrame.m_State = m_State;
	}

	return !m_bEndOfSong;
}

// ----------------------------------------------------------------
// Function:	StartSection
// Description:	N/A
// ----------------------------------------------------------------
bool FModuleReplayer::StartSection(const FModuleSections& Sections, int iSection, bool bSingleSection)
{
	if (m_pSong == nullptr || !F_VERIFY(Sections.IsValidIndex(iSection)))
		return false;

	m_State.ResetPlayedOrders();

	for (int iPrevSection = 0; iPrevSection < iSection; iPrevSection++)
	{
		for (int i = 0; i < Sections.GetNumOrders(iPrevSection); i++)
			m_State.m_PlayedOrders.SetBit(Sections.GetOrder(iPrevSection, i), true);
	}

	m_State.m_iSection = iSection;
	m_State.m_bSingleSection = bSingleSection;

	Start(Sections.GetStartOrder(iSection));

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
// Function:	IsInfinitePatternLoop
// Description:	Only a pattern loop goes back to a row of the order, so a row and loop state seen again repeat forever
// ----------------------------------------------------------------
bool FModuleReplayer::IsInfinitePatternLoop()
{
	if (m_State.m_nOrderEntries != m_PlayedLoopStates.m_nOrderEntries)
	{
		m_PlayedLoopStates.m_nOrderEntries = m_State.m_nOrderEntries;
		m_PlayedLoopStates.m_States.Clear();
	}
	else if (m_State.m_Row <= m_PlayedLoopStates.m_Row && m_State.IsLoopingDisabled())
	{
		uint32 aState[F_MOD_MAX_CHANNELS + 2];
		int nState = 0;

		aState[nState++] = uint32(m_State.m_Row);
		aState[nState++] = m_pSequencer->GetPatternLoopState();

		for (const FModuleChannel* pChannel : m_Channels)
			aState[nState++] = pChannel->GetPatternLoopState();

		const uint64 Hash = FHash64(aState, nState * sizeof(uint32));
		if (m_PlayedLoopStates.m_States.GetNum() >= LPlayedLoopStates::MAX_STATES)
			m_PlayedLoopStates.m_States.Clear();

		if (!m_PlayedLoopStates.m_States.Insert(Hash))
			return true;
	}

	m_PlayedLoopStates.m_Row = m_State.m_Row;

	return false;
}

// ----------------------------------------------------------------
// Function:	ProcessRow
// Description:	N/A
// ----------------------------------------------------------------
bool FModuleReplayer::ProcessRow()
{
	m_pSequencer->ResetRow();

	if (m_State.m_bSectionEnded)
		return false;

	// End of pattern?
	if (m_State.m_Row >= m_pSong->GetPattern(m_State.m_iPattern).GetNumRows())
	{
		if (!m_pSequencer->SetNextOrder())
			return false;
	}

	// A pattern loop that repeats forever ends the section when looping is disabled
	if (IsInfinitePatternLoop())
		return false;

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

	return true;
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
