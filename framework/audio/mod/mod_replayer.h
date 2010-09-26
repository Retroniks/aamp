// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: mod_replayer.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_MOD_REPLAYER_H
#define FRAMEWORK_MOD_REPLAYER_H

#include <framework/audio/audiodevice.h>
#include "mod.h"

class FMODTrack;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FMODReplayer
// Description: Module replayer main class
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FMODReplayer : public FMusic
{
public:
	friend class FMODTrack;

public:
	FMODReplayer(FAudioDevice*);
	~FMODReplayer();

	// Play control
	void			StartPlayback(FMODSong*, bool bLooped);		// Start playing
	void			StopPlayback();							// Stop playing
	void			PausePlayback();						// Toggle pause on/off
	void			NextPattern();							// Jump to next pattern

	// Player S
	void			OnTick();

	// Inlines
	void			SetBPM(int BPM)												{ m_BPM = BPM; }
	void			SetMasterVolume(uint8 Volume);

	bool			IsReady()											const	{ return m_pMod && m_pMod->IsReady(); }
	bool			IsPlaying()											const	{ return m_bPlaying; }
	int				GetBPM()											const	{ return m_BPM; }
	int				GetMasterVolume()									const	{ return m_MasterVolume; }
	int				GetCurrentRow()										const	{ return m_CurrentRow; }
	int				GetCurrentPosition()								const	{ return m_iCurrentPosition; }
	int				GetCurrentPatternLength()							const	{ return m_pMod->m_pPatterns[m_iCurrentPattern].m_Length; }
	FVoicePool*		GetVoicePool()												{ return m_pMixer; }

private:
	void			AllocateTracks();
	void			ReleaseTracks();
	void			AllocateInternalChannels();
	void			ReleaseInternalChannels();

	void			ProcessRow();
	void			ProcessEffects();
	void			ProcessInstrument();

	bool			IsLastPattern()										const;

private:
	bool			m_bLooped : 1;
	bool			m_bPlaying : 1;

	// Player variables
	uint8			m_Speed;					// Song Speed
	uint16			m_BPM;						// Tempo
	uint8			m_Tick;						// Current Tick
	uint8			m_MasterVolume;				// 0 - 64
	uint8			m_GlobalVolume;				// 0 - 64
	int16			m_CurrentRow;				// Pattern Row
	int16			m_iCurrentPattern;			// Current Pattern
	int16			m_iCurrentPosition;			// Current Position in m_PatternOrders

	// Pattern Effects
	int8			m_PatternEffect;
	uint16			m_PatternEffectParam;
	uint8			m_PatternDelay;				// Current Pattern Delay

	FMODSong*			m_pMod;						// Current module
	FMODTrack*		m_Tracks[MOD_MAX_TRACKS];	// All tracks
	uint8			m_nTracks;					// Number of tracks allocated

	// Internal
	FVoicePool*		m_pMixer;
	FAudioDevice* 	m_pAudioDevice;
};

#endif
