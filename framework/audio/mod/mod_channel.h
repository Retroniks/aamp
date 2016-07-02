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
// Description: MOD replayer channel
// ----------------------------------------------------------------
class FModuleChannel
{
public:
	FModuleChannel();
	virtual ~FModuleChannel() { }

	virtual void ProcessRow(FModuleFlowState*, const FModuleNote&) pure;	// Called for each new row
	virtual void ProcessEffects(FModuleFlowState*) pure;					// Called for each tick when not changing row

	virtual int ComputePeriod(int Note, int FineTune) const pure;
	virtual int ComputeFrequency(int Period) const pure;
	virtual int ComputeChannelVolume() const pure;
	virtual int ComputeChannelPanning() const pure;

	void Initialize(const FModuleSong* pModule, int iChannel);
	void RetrigVoice();
	void StopVoice();

	void FlagMixerChange(int Flags) { m_MixerChanges |= Flags; }
	void ApplyMixerChanges(const FModuleFlowState* pFlow, FModuleFrame& rFrame);

	void SetMuted(bool);
	void SetVolume(int);
	void SetVolumeAdd(int);
	void SetPanning(int);
	void SetPeriod(int);
	void SetPeriodAdd(int);
	void SetPeriodInstrumentAdd(int);
	void SetTrigPosition(int Position) { m_TrigPosition = Position; }

	F_FORCEINLINE int GetVolume() const { return m_Volume; }
	F_FORCEINLINE int GetVolumeAdd() const { return m_VolumeAdd; }
	F_FORCEINLINE int GetPanning() const { return m_Panning; }
	F_FORCEINLINE int16 GetPeriod() const { return m_Period; }
	F_FORCEINLINE int16 GetPeriodAdd() const { return m_PeriodAdd; }

	F_FORCEINLINE bool IsMuted() const { return m_bMuted; }
	F_FORCEINLINE bool IsPlaying() const { return m_bPlaying; }
	F_FORCEINLINE bool IsValidNote(int iInstrument, int Note) const { return m_pSong->IsValidNote(iInstrument, Note); }
	F_FORCEINLINE bool IsValidInstrument(int iInstrument) const { return m_pSong->IsValidInstrument(iInstrument); }

protected:
	const FModuleSong* m_pSong;				// Pointer to song
	const FModuleSample* m_pSample;			// Active sample
	const FModuleInstrument* m_pInstrument;	// Active instrument

	FModuleNote m_Note;						// Current note
	int16 m_iLastSample;					// Last sample number
	int16 m_iLastInstrument;				// Last instrument number
	int16 m_LastNoteNumber;					// Last played note number
	uint8 m_PrevEffect;
	uint8 m_PrevEffectParam;

private:
	int32 m_TrigPosition;
	int16 m_Period;							// Current channel period
	int16 m_PeriodAdd;						// Used by effects (vibrato & arpeggio)
	int16 m_PeriodInstAdd;					// Used by instrument auto-vibrato
	uint8 m_iChannel;						// Channel index
	uint8 m_MixerChanges;					// Mixer changes made in a tick (period, volume, pan)
	uint8 m_Panning;						// Current channel pan (0 - 255)
	sint8 m_Volume;							// Current channel volume (0 - 64)
	sint8 m_VolumeAdd;						// Used by effects (tremolo)
	bool m_bMuted;							// Channel is muted
	bool m_bPlaying;						// Channel is playing

};
