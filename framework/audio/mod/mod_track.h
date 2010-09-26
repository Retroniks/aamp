// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: mod_track.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_MOD_TRACK_H
#define FRAMEWORK_MOD_TRACK_H

#include "mod.h"
#include "mod_replayer.h"

class FVoice;
class FMODReplayer;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FMODTrack
// Description: MOD replayer track
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FMODTrack
{
public:
	enum
	{
		MIXERCHANGE_PERIOD		= 0x1,
		MIXERCHANGE_VOLUME		= 0x2,
		MIXERCHANGE_PAN			= 0x4,
		MIXERCHANGE_RETRIG		= 0x8,
	};

	virtual ~FMODTrack() { }

	virtual void				OnReset()													pure;
	virtual void				HandleNote(const FMODSong::LNote&)								pure;
	virtual void				UpdateEffects(int Tick)										pure;

	virtual int					ComputePeriod(int Note, int FineTune) const					pure;
	virtual int					ComputeFrequency(int Period) const							pure;
	virtual int					ComputeChannelVolume() const								pure;
	virtual int					ComputeChannelPan() const									pure;

	void						Initialize(FMODSong* pModule, FMODReplayer* pPlayer, FVoice* pVoice, int DefaultPan);
	void						ResetPatternRepeat();
	void						StopSample();

	void						FlagMixerChange(int b)										{ m_MixerChanges |= b; }
	void						ApplyMixerChanges();

	bool						IsPlaying() 		const;
	FVoice*						GetMixerVoice() 	const;

protected:
	void						Reset();

	void						SetPeriod(int);
	void						SetPeriodAdd(int);
	void						SetVolume(int);
	void						SetVolumeAdd(int);
	void						SetPan(int);
	void						SetTrigPosition(int Position)								{ m_TrigPosition = Position; }

	// Player Access
	void						SetPlayerBPM(int BPM)										{ m_pPlayer->m_BPM = BPM; }
	void						SetPlayerSpeed(int Speed)									{ m_pPlayer->m_Speed = Speed; }
	void						SetPlayerPatternEffect(int v)								{ m_pPlayer->m_PatternEffect = v; }
	void						SetPlayerPatternEffectParam(int v)							{ m_pPlayer->m_PatternEffectParam = v; }
	void						SetPlayerPatternDelay(int v)								{ m_pPlayer->m_PatternDelay = v; }
	void						SetPlayerGlobalVolume(int v);
	int							GetPlayerGlobalVolume()								const	{ return m_pPlayer->m_GlobalVolume; }
	int							GetPlayerCurrentRow()								const	{ return m_pPlayer->m_CurrentRow; }
	int							GetPlayerSpeed()									const	{ return m_pPlayer->m_Speed; }
	int							GetPlayerTick()										const	{ return m_pPlayer->m_Tick; }

	bool						IsValidNote(int iInst, int Note)					const	{ return m_pModule->IsValidNote(iInst, Note); }
	bool						IsValidInstrument(int iInst)						const	{ return m_pModule->IsValidInstrument(iInst); }

protected:
	// Flags
	bool						m_bMuted;

	FMODSong*						m_pModule;					// Pointer to module
	FMODReplayer*				m_pPlayer;					// Pointer to player
	uint8						m_MixerChanges;				// Mixer changes made in a tick (period, volume, pan)

	FMODSong::LNote					m_Note;						// Current note
	FMODSong::LSample*				m_pSample;					// Active sample
	FMODSong::LInstrument*			m_pInstrument;				// Active instrument
	uint8						m_PrevEffect;
	uint8						m_PrevEffectParam;
	int16						m_iInstrument;				// Last instrument number
	int16						m_NoteNumber;				// Last played note number
	int16						m_Period;					// Current channel period
	int8						m_Volume;					// Current channel volume (0 - 64)
	uint8						m_Pan;						// Current channel pan (0 - 255)

	uint16						m_FadeOutVolume;			// 0x0 - 0x8000
	int8						m_VolumeAdd;				// Used by effects (tremolo)
	int16						m_PeriodAdd;				// Used by effects (vibrato & arpeggio)
	int16						m_PeriodInstAdd;			// Used by instrument auto-vibrato

	int16						m_PatternRepeatStart;
	int16						m_PatternRepeatCount;

private:
	int32						m_TrigPosition;

	FVoice*						m_pMixerVoice;				// Pointer to a internal channel
};

#endif
