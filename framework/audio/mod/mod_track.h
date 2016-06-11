// ----------------------------------------------------------------
// File: mod_track.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include "mod.h"
#include "mod_replayer.h"

class FVoice;
class FMODReplayer;

// ----------------------------------------------------------------
// Class:		FMODTrack
// Description: MOD replayer track
// ----------------------------------------------------------------
class FMODTrack
{
public:
	virtual ~FMODTrack() { }

	virtual void				OnInitialize()												pure;	// Called once created
	virtual void				OnProcessRow(FMODFlow*, const FMODSong::LNote&)				pure;	// Called for each new row
	virtual void				OnProcessEffects(FMODFlow*)									pure;	// Called for each tick when not changing row

	virtual int					ComputePeriod(int Note, int FineTune) const					pure;
	virtual int					ComputeFrequency(int Period) const							pure;
	virtual int					ComputeChannelVolume() const								pure;
	virtual int					ComputeChannelPan() const									pure;

	void						Initialize(const FMODSong* pModule, FVoice* pVoice, int iChannel, int DefaultPan);
	void						RetrigVoice();
	void						StopVoice();

	void						FlagMixerChange(int b)										{ m_MixerChanges |= b; }
	void						ApplyMixerChanges(FMODFlow*, int32 MasterVolume);

	bool						IsPlaying() const { return m_bPlaying; }
	FVoice*						GetMixerVoice() const;

protected:
	void						SetPeriod(int);
	void						SetPeriodAdd(int);
	void						SetVolume(int);
	void						SetVolumeAdd(int);
	void						SetPan(int);
	void						SetTrigPosition(int Position)								{ m_TrigPosition = Position; }

	bool						IsValidNote(int iInst, int Note)					const	{ return m_pSong->IsValidNote(iInst, Note); }
	bool						IsValidInstrument(int iInst)						const	{ return m_pSong->IsValidInstrument(iInst); }

protected:
	uint8						m_iChannel;
	bool						m_bMuted;
	bool						m_bPlaying;

	const FMODSong*				m_pSong;					// Pointer to song
	uint8						m_MixerChanges;				// Mixer changes made in a tick (period, volume, pan)

	FMODSong::LNote				m_Note;						// Current note
	const FMODSong::LSample*	m_pSample;					// Active sample
	const FMODSong::LInstrument*m_pInstrument;				// Active instrument
	uint8						m_PrevEffect;
	uint8						m_PrevEffectParam;
	int16						m_iInstrument;				// Last instrument number
	int16						m_iSample;					// Last sample number
	int16						m_NoteNumber;				// Last played note number
	int16						m_Period;					// Current channel period
	int8						m_Volume;					// Current channel volume (0 - 64)
	uint8						m_Pan;						// Current channel pan (0 - 255)

	uint16						m_FadeOutVolume;			// 0x0 - 0x8000
	int8						m_VolumeAdd;				// Used by effects (tremolo)
	int16						m_PeriodAdd;				// Used by effects (vibrato & arpeggio)
	int16						m_PeriodInstAdd;			// Used by instrument auto-vibrato

private:
	int32						m_TrigPosition;

	FVoice*						m_pMixerVoice;				// Pointer to a internal channel
};
