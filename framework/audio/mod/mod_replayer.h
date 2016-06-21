// ----------------------------------------------------------------
// File: mod_replayer.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include "mod.h"

class FModuleChannel;

// ----------------------------------------------------------------
// Struct:		FModuleEvent
// Description: N/A
// ----------------------------------------------------------------
struct FModuleEvent
{
	enum LType
	{
		SAMPLE,		// Set sample. Parameter0 = Instrument, Parameter1 = Sample
		START,		// Start voice. Parameter0 = Sample offset
		STOP,		// Stop voice. No parameters
		RATE,		// Set sample rate. Parameter0 = Rate in Hz
		VOLUME,		// Set volume. Parameter0 = Volume
		PANNING,	// Set panning. Parameter0 = Panning
	};

	LType m_Type;
	uint8 m_iChannel;
	int32 m_Parameter0;
	int32 m_Parameter1;
};

// ----------------------------------------------------------------
// Class:		FMODFlow
// Description: Module player flow state
// ----------------------------------------------------------------
class FMODFlow
{
	friend class FModuleReplayer;

public:
	void		Reset(const FModuleSong*, int Flags);
	void		TickPre();
	void		TickPost();

	void AddEvent(FModuleEvent::LType Type, uint8 iChannel, int32 Parameter0, int32 Parameter1);
	const FArrayPOD<FModuleEvent>& GetEvents() const { return m_Events; }

	void		SetRow(int Row)							{ m_Row = Row; }
	void		SetOrder(int iOrder)					{ m_iOrder = iOrder; }
	void		SetPattern(int iPattern)				{ m_iPattern = iPattern; }

	void		SetBPM(int BPM)							{ m_BPM = BPM; }
	void		SetSpeed(int Speed)						{ m_Speed = Speed; }
	void		SetGlobalVolume(int GlobalVolume);

	void		SetPatternJump(int iOrder);
	void		SetPatternBreak(int Row);
	void		SetPatternDelay(int Delay)				{ m_PatternDelay = Delay; }
	void		SetPatternRepeatPos(int Pos)			{ m_PatternRepeatPos = Pos; }

	int			GetRow() const							{ return m_Row; }
	int			GetPlayingRow() const					{ return m_PlayingRow; }
	int			GetOrder() const						{ return m_iOrder; }
	int			GetPattern() const						{ return m_iPattern; }

	int			GetBPM() const							{ return m_BPM; }
	int			GetTick() const							{ return m_Tick; }
	int			GetSpeed() const						{ return m_Speed; }
	int			GetGlobalVolume() const					{ return m_GlobalVolume; }

	int			GetFlags() const						{ return m_Flags; }

	bool		IsPatternDelay() const					{ return m_PatternDelay > 0; }

private:
	const FModuleSong* m_pSong;

	int			m_Flags;

	bool		m_bPatternBreak;			// Used both for break and jump
	int			m_PatternDelay;				// Current Pattern Delay
	int			m_PatternBreakRow;
	int			m_PatternBreakOrder;
	int			m_PatternRepeatPos;
	int			m_FT2_LastPatternRepeatPos; // FT2 specific

	int			m_BPM;
	int			m_Tick;
	int			m_Speed;

	int			m_Row;
	int			m_PlayingRow;
	int			m_iOrder;
	int			m_iPattern;

	int			m_GlobalVolume;				// 0 - 64
	int			m_PendingMixerChanges;

	FArrayPOD<FModuleEvent> m_Events;
};

// ----------------------------------------------------------------
// Class:		FModuleReplayer
// Description: Module replayer main class
// ----------------------------------------------------------------
class FModuleReplayer
{
	friend class FModuleChannel;

public:
	FModuleReplayer();
	~FModuleReplayer();

	bool Load(const FModuleSong*, int FlowFlags = 0);
	void RenderTick();

	void SetOrder(int iOrder, int Row);
	void SetNextOrder();

	bool IsEndOfSong() const { return m_bEndOfSong; }
	const FMODFlow* GetFlow() const { return &m_Flow; }
	const FModuleSong* GetSong() const { return m_pSong; }

private:
	void AllocateChannels();
	void FreeChannels();

	void ProcessRow();
	void ProcessEffects();
	void ProcessInstrument();

private:
	FMODFlow m_Flow;
	FArray<FModuleChannel*> m_Channels;		// All channels
	const FModuleSong* m_pSong;				// Current module
	int m_CachedNoteIndex;					// Used by FModulePattern::GetNote
	bool m_bEndOfSong;						// True if end of song has been reached
};
