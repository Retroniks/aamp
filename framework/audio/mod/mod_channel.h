// ----------------------------------------------------------------
// File: mod_channel.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include "mod.h"
#include "mod_replayer.h"

class FModuleReplayer;

// ----------------------------------------------------------------
// Class:		FModuleChannel
// Description: MOD replayer track
// ----------------------------------------------------------------
class FModuleChannel
{
public:
	virtual ~FModuleChannel() { }

	virtual void OnInitialize() pure;								// Called once created
	virtual void OnProcessRow(FMODFlow*, const FModuleNote&) pure;	// Called for each new row
	virtual void OnProcessEffects(FMODFlow*) pure;					// Called for each tick when not changing row

	virtual int ComputePeriod(int Note, int FineTune) const pure;
	virtual int ComputeFrequency(int Period) const pure;
	virtual int ComputeChannelVolume() const pure;
	virtual int ComputeChannelPan() const pure;

	void Initialize(const FModule* pModule, int iChannel, int DefaultPan);
	void RetrigVoice();
	void StopVoice();

	void FlagMixerChange(int b) { m_MixerChanges |= b; }
	void ApplyMixerChanges(FMODFlow*, int32 MasterVolume);

	bool IsPlaying() const { return m_bPlaying; }

protected:
	void SetMuted(bool);
	void SetVolume(int);
	void SetVolumeAdd(int);
	void SetPanning(int);
	void SetPeriod(int);
	void SetPeriodAdd(int);
	void SetPeriodInstrumentAdd(int);
	void SetTrigPosition(int Position) { m_TrigPosition = Position; }

	int16 GetPeriod() const { return m_Period; }
	int16 GetPeriodAdd() const { return m_PeriodAdd; }

	bool IsMuted() const { return m_bMuted; }
	bool IsValidNote(int iInst, int Note) const { return m_pSong->IsValidNote(iInst, Note); }
	bool IsValidInstrument(int iInst) const { return m_pSong->IsValidInstrument(iInst); }

protected:
	uint8 m_iChannel;

	const FModule* m_pSong;					// Pointer to song
	uint8 m_MixerChanges;					// Mixer changes made in a tick (period, volume, pan)

	FModuleNote m_Note;						// Current note
	const FModuleSample* m_pSample;			// Active sample
	const FModuleInstrument* m_pInstrument;	// Active instrument
	uint8 m_PrevEffect;
	uint8 m_PrevEffectParam;
	int16 m_iInstrument;					// Last instrument number
	int16 m_iSample;						// Last sample number
	int16 m_NoteNumber;						// Last played note number
	int8 m_Volume;							// Current channel volume (0 - 64)
	uint8 m_Pan;							// Current channel pan (0 - 255)

	uint16 m_FadeOutVolume;					// 0x0 - 0x8000
	int8 m_VolumeAdd;						// Used by effects (tremolo)

	int16 m_Period;							// Current channel period

private:
	bool m_bMuted;
	bool m_bPlaying;

	int16 m_PeriodAdd;						// Used by effects (vibrato & arpeggio)
	int16 m_PeriodInstAdd;					// Used by instrument auto-vibrato

	int32 m_TrigPosition;
};
