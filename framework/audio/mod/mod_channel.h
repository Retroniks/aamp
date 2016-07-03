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

	// Called every time tick is == 0
	virtual void ProcessRow(FModuleFlowState*, const FModuleNote&) pure;
	// Called every time tick is > 0
	virtual void ProcessEffects(FModuleFlowState*) pure;

	// Compute period value from note and fine-tune
	virtual int ComputePeriod(int Note, int FineTune) const pure;
	// Compute frequency value from period value
	virtual int ComputeFrequency(int Period) const pure;
	// Compute final volume
	virtual int ComputeChannelVolume() const pure;
	// Compute final panning
	virtual int ComputeChannelPanning() const pure;

	// Initialize channel
	void Initialize(const FModuleSong* pModule, int iChannel);

	// Restart voice at m_TrigPosition
	void RetrigVoice();
	// Stop voice
	void StopVoice();
	// Flag that a specific mixer state has changed
	void FlagMixerChange(int Flags) { m_MixerChanges |= Flags; }
	// Apply mixer changes to frame
	void ApplyMixerChanges(const FModuleFlowState* pFlow, FModuleFrame& rFrame);

	// Set muted on/off
	void SetMuted(bool);
	// Set volume
	void SetVolume(int);
	// Set volume add (tremolo)
	void SetVolumeAdd(int);
	// Set panning
	void SetPanning(int);
	// Set period add
	void SetPeriod(int);
	// Set volume add (vibrato)
	void SetPeriodAdd(int);
	// Set volume instrument add (instrument vibrato)
	void SetPeriodInstrumentAdd(int);
	// Set sample position to use when restarting voice
	void SetTrigPosition(int Position) { m_TrigPosition = Position; }

	// Returns the volume
	F_FORCEINLINE int GetVolume() const { return m_Volume; }
	// Returns the volume add
	F_FORCEINLINE int GetVolumeAdd() const { return m_VolumeAdd; }
	// Returns the panning
	F_FORCEINLINE int GetPanning() const { return m_Panning; }
	// Returns the period
	F_FORCEINLINE int16 GetPeriod() const { return m_Period; }
	// Returns the period add
	F_FORCEINLINE int16 GetPeriodAdd() const { return m_PeriodAdd; }

	// Returns true if muted
	F_FORCEINLINE bool IsMuted() const { return m_bMuted; }
	// Returns true if playing
	F_FORCEINLINE bool IsPlaying() const { return m_bPlaying; }
	// Returns true if the specified note is valid for the specified instrument
	F_FORCEINLINE bool IsValidNote(int iInstrument, int Note) const { return m_pSong->IsValidNote(iInstrument, Note); }
	// Returns true if the specified index is a valid instrument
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
