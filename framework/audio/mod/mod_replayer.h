// ----------------------------------------------------------------
// File: mod_replayer.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/concurrency/mutex.h>
#include <framework/audio/audiodrv.h>
#include "mod.h"

class FMODTrack;

// ----------------------------------------------------------------
// Class:		FMODFlow
// Description: Module player flow state
// ----------------------------------------------------------------
class FMODFlow
{
	friend class FMODReplayer;

public:
	void		Reset(const FMODSong*, int Flags);
	void		TickPre();
	void		TickPost();

	void		SetRow(int Row)							{ m_Row = Row; }
	void		SetOrder(int iOrder)					{ m_iOrder = iOrder; }
	void		SetPattern(int iPattern)				{ m_iPattern = iPattern; }

	void		SetBPM(int BPM)							{ m_BPM = BPM; }
	void		SetSpeed(int Speed)						{ m_Speed = Speed; }
	void		SetGlobalVolume(int Volume);

	void		SetPatternJump(int iOrder);
	void		SetPatternBreak(int Row);
	void		SetPatternDelay(int Delay)				{ m_PatternDelay = Delay; }
	void		SetPatternRepeatPos(int Pos)			{ m_PatternRepeatPos = Pos; }

	int			GetRow() const							{ return m_Row; }
	int			GetOrder() const						{ return m_iOrder; }
	int			GetPattern() const						{ return m_iPattern; }

	int			GetBPM() const							{ return m_BPM; }
	int			GetTick() const							{ return m_Tick; }
	int			GetSpeed() const						{ return m_Speed; }
	int			GetGlobalVolume() const					{ return m_GlobalVolume; }

	int			GetFlags() const						{ return m_Flags; }

	bool		IsPatternDelay() const					{ return m_PatternDelay > 0; }

private:
	const FMODSong* m_pSong;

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
	int			m_iOrder;
	int			m_iPattern;

	int			m_GlobalVolume;				// 0 - 64
	int			m_PendingMixerChanges;
};

// ----------------------------------------------------------------
// Class:		FMODReplayer
// Description: Module replayer main class
// ----------------------------------------------------------------
class FMODReplayer : public FMusic
{
	friend class FMODTrack;

public:
	FMODReplayer(FAudioDriver*);
	~FMODReplayer();

	void			Tick();

	void			Lock() { m_Mutex.Lock(); }
	void			Unlock() { m_Mutex.Unlock(); }

	void			PlaybackStart(const FMODSong*, int FlowFlags = 0);
	void			PlaybackStop();
	void			PlaybackPause();

	void			OrderJump(int iOrder, int Row);
	void			OrderJumpNext();

	void			SetMasterVolume(uint8 Volume);
	int				GetMasterVolume() const					{ return m_MasterVolume; }

	int				GetBPM() const							{ return m_Flow.GetBPM(); }
	const FMODFlow*	GetFlow() const							{ return &m_Flow; }
	FVoicePool*		GetVoicePool()							{ return m_pMixer; }
	const FMODTrack* GetTrack(int iTrack) const				{ return m_Tracks[iTrack]; }

	bool			IsReady() const							{ return m_pSong && m_pSong->IsReady(); }
	bool			IsPlaying() const						{ return m_bPlaying; }

private:
	void			AllocateTracks();
	void			ReleaseTracks();
	void			AllocateInternalChannels();
	void			ReleaseInternalChannels();

	void			ProcessRow();
	void			ProcessEffects();
	void			ProcessInstrument();

	bool			IsLastPattern() const;

private:
	FMODFlow		m_Flow;
	FMODTrack*		m_Tracks[MOD_MAX_TRACKS];	// All tracks
	const FMODSong*	m_pSong;					// Current module

	FMutex			m_Mutex;					// Noo!

	FVoicePool*		m_pMixer;
	FAudioDriver* 	m_pAudioDriver;

	uint8			m_MasterVolume;				// 0 - 64
	uint8			m_nTracks;					// Number of tracks allocated

	bool			m_bPlaying : 1;				// True if playing, false otherwise
};
