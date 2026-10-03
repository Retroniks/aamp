// ----------------------------------------------------------------
// File: mod_sequencer_st3.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include "mod_sequencer_st3.h"
#include "mod_channel_st3.h"

// ----------------------------------------------------------------
// Function:	FModuleSequencer_ST3
// Description:	N/A
// ----------------------------------------------------------------
FModuleSequencer_ST3::FModuleSequencer_ST3(const FModuleSong* pSong, FModuleState* pState)
	: FModuleSequencer(pSong, pState)
{
	m_PatternLoopStart = 0;
	m_PatternLoopCount = -1;
	m_DeferredPatternBreak = -1;
}

// ----------------------------------------------------------------
// Function:	CreateChannel
// Description:	N/A
// ----------------------------------------------------------------
FModuleChannel* FModuleSequencer_ST3::CreateChannel()
{
	return new FModuleChannel_ST3(this);
}

// ----------------------------------------------------------------
// Function:	ResetPattern
// Description:	N/A
// ----------------------------------------------------------------
void FModuleSequencer_ST3::ResetPattern()
{
	m_PatternLoopStart = 0;
	m_PatternLoopCount = -1;
	m_DeferredPatternBreak = -1;
}

// ----------------------------------------------------------------
// Function:	ResetRow
// Description:	N/A
// ----------------------------------------------------------------
bool FModuleSequencer_ST3::ResetRow()
{
	// Only do pattern break if repeat pos is not set
	if (m_PatternRepeatPos >= 0)
		m_bPatternBreak = false;

	return FModuleSequencer::ResetRow();
}

// ----------------------------------------------------------------
// Function:	SetGlobalVolume
// Description:	N/A
// ----------------------------------------------------------------
void FModuleSequencer_ST3::SetGlobalVolume(int GlobalVolume)
{
	// Global volume is deferred until a voice is retriggered
	m_pState->SetGlobalVolume(GlobalVolume);
}

// ----------------------------------------------------------------
// Function:	SetPatternJump
// Description:	N/A
// ----------------------------------------------------------------
void FModuleSequencer_ST3::SetPatternJump(int iOrder)
{
	// No row reset
	SetPatternJumpOrder(iOrder);
}

// ----------------------------------------------------------------
// Function:	SetPatternBreak
// Description:	N/A
// ----------------------------------------------------------------
void FModuleSequencer_ST3::SetPatternBreak(int Row)
{
	// A break inside a pattern loop waits for the loop to end
	if (m_PatternLoopCount == -1)
	{
		FModuleSequencer::SetPatternBreak(Row);
		m_DeferredPatternBreak = -1;
	}
	else
		m_DeferredPatternBreak = Row;
}

// ----------------------------------------------------------------
// Function:	SetPatternDelay
// Description:	N/A
// ----------------------------------------------------------------
void FModuleSequencer_ST3::SetPatternDelay(int Delay)
{
	if (m_PatternDelay <= 0)
		FModuleSequencer::SetPatternDelay(Delay);
}

// ----------------------------------------------------------------
// Function:	DoPatternRepeat
// Description:	N/A
// ----------------------------------------------------------------
void FModuleSequencer_ST3::DoPatternRepeat(int Count)
{
	if (Count == 0)
	{
		// Set start position
		m_PatternLoopStart = m_pState->GetRow();
	}
	else
	{
		// Set repeat count
		if (m_PatternLoopCount == -1)
			m_PatternLoopCount = Count;

		// Jump back
		if (m_PatternLoopCount > 0)
			SetPatternRepeatPos(m_PatternLoopStart);

		// End of repeat
		if (--m_PatternLoopCount == -1)
		{
			m_PatternLoopStart = m_pState->GetRow() + 1;

			if (m_DeferredPatternBreak != -1)
			{
				FModuleSequencer::SetPatternBreak(m_DeferredPatternBreak);
				m_DeferredPatternBreak = -1;
			}
		}
	}
}
