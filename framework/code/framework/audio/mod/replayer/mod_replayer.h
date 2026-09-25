// ----------------------------------------------------------------
// File: mod_replayer.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/container/bitarray.h>
#include "mod.h"

class FModuleChannel;

// ----------------------------------------------------------------
// Struct:		FModuleEvent
// Description:	N/A
// ----------------------------------------------------------------
struct FModuleEvent
{
	enum LType
	{
		SAMPLE,		// Set sample. Parameter0 = Instrument, Parameter1 = Sample
		START,		// Start voice. Parameter0 = Sample offset
		STOP,		// Stop voice. No parameters
		RESUME,		// Resume voice. No parameters
		RATE,		// Sample rate change. Parameter0 = Rate in Hz
		VOLUME		// Volume change. Parameter0 = Volume Left, Parameter0 = Volume Right
	};

	FModuleEvent(LType Type, uint8 iChannel, int32 Parameter0, int32 Parameter1);

	LType m_Type;
	uint8 m_iChannel;
	int32 m_Parameter0;
	int32 m_Parameter1;
};

// ----------------------------------------------------------------
// Class:		FModuleState
// Description:	Module player state
// ----------------------------------------------------------------
class FModuleState
{
	friend class FModuleReplayer;

	typedef FBitArrayStatic<F_MOD_MAX_ORDERS> LOrderBitArray;

public:
	FModuleState();

	void ResetSong(const FModuleSong*);
	bool ResetRow();
	void ResetTick();
	void StepTick();

	bool SetOrder(int iOrder, int Row);
	bool SetNextOrder();

	void SetTempo(int Tempo) { m_Tempo = Tempo; }
	void SetSpeed(int Speed) { m_Speed = Speed; }
	void SetGlobalVolume(int GlobalVolume);

	void SetPatternJump(int iOrder);
	void SetPatternBreak(int Row);
	void SetPatternDelay(int Delay) { m_PatternDelay = Delay; }
	void SetPatternRepeatPos(int Pos);

	void SetLoopMode(FModuleLoopMode LoopMode) { m_LoopMode = LoopMode; }
	FModuleLoopMode GetLoopMode() const { return m_LoopMode; }

	int GetTick() const { return m_Tick; }
	int GetLastTick() const { return m_LastTick; }
	int GetRow() const { return m_Row; }
	int GetLastRow() const { return m_LastRow; }
	int GetOrder() const { return m_iOrder; }
	int GetPattern() const { return m_iPattern; }

	int GetTempo() const { return m_Tempo; }
	int GetSpeed() const { return m_Speed; }
	int GetGlobalVolume() const { return m_GlobalVolume; }
	int GetFlags() const { return m_Flags; }

	float32 GetNormalizedPosition() const;

	bool IsPatternDelay() const { return m_PatternDelay > 0; }
	bool CheckResetPattern() { return FExchange(m_bResetPattern, false); }

private:
	const FModuleSong* m_pSong;

	int m_Tempo;						// BPM
	int m_Speed;						// Ticks per row
	int m_Flags;						// State flags

	int m_Tick;							// Tick counter from 0 to m_Speed - 1
	int m_LastTick;						// Tick during last RenderFrame()
	int m_Row;							// Next row to process, equals number of rows at pattern end
	int m_LastRow;						// Last processed row in RenderFrame(), i.e. the row currently playing
	int m_iOrder;						// Current order number
	int m_iPattern;						// Current pattern number

	int m_GlobalVolume;					// 0 - 64
	int m_GlobalMixerChanges;			// Mixer changes affecting all channels

	int m_PatternDelay;					// Current pattern delay
	int m_PatternBreakRow;				// Row the next order starts at after a break or jump on the current row
	int m_PatternBreakOrder;			// Order a jump on the current row goes to, -1 for the next order
	int m_PatternRepeatPos;				// Row a pattern loop on the current row jumps back to, -1 for none
	int m_BreakPos_FT2;					// Row that E6x, Bxx and Dxx share, used and cleared by the next order change
	bool m_bPatternBreak;				// Used both for break and jump

	bool m_bResetPattern;				// Reset pattern on next row

	FModuleLoopMode m_LoopMode;			// Loop mode
	LOrderBitArray m_PlayedOrders;		// Used for detecting loops
};

// ----------------------------------------------------------------
// Class:		FModuleFrame
// Description:	N/A
// ----------------------------------------------------------------
struct FModuleFrame
{
	FArray<FModuleEvent> m_Events;		// Events emitted during frame
	FModuleState m_State;				// State
};

// ----------------------------------------------------------------
// Class:		FModuleReplayer
// Description:	Module replayer main class
// ----------------------------------------------------------------
class FModuleReplayer
{
	friend class FModuleChannel;

public:
	FModuleReplayer();
	~FModuleReplayer();

	// Load
	bool Load(const FModuleSong*);
	// Render module frame. Returns false if song has ended
	bool RenderFrame(FModuleFrame&);

	// Set loop mode
	void SetLoopMode(FModuleLoopMode LoopMode);
	// Get loop mode
	FModuleLoopMode GetLoopMode() const { return m_State.GetLoopMode(); }
	// Returns the tempo (BPM)
	int GetTempo() const { return m_State.m_Tempo; }
	// Returns a pointer to the song
	const FModuleSong* GetSong() const { return m_pSong; }
	// Returns the current replay state
	const FModuleState& GetState() const { return m_State; }

private:
	// Allocate module channels
	void AllocateChannels();
	// Free module channels
	void FreeChannels();

	// Process row (on tick == 0)
	void ProcessRow();
	// Process effects (on tick > 0)
	void ProcessEffects();

	// Jump to a specific order
	bool SetOrder(int iOrder, int Row);
	// Jump to the next order
	bool SetNextOrder();

private:
	FModuleSong const* m_pSong;			// Current module
	FModuleState m_State;				// Current state
	FArray<FModuleChannel*> m_Channels;	// All channels
	int m_CachedNoteIndex;				// Used by FModulePattern::GetNote
	bool m_bEndOfSong;					// True if end of song has been reached
};
