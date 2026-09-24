// ----------------------------------------------------------------
// File: mod_channel.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include "mod.h"
#include "mod_replayer.h"

class FModuleReplayer;

// ----------------------------------------------------------------
// Class:		FModuleChannel
// Description:	MOD replayer channel
// ----------------------------------------------------------------
class FModuleChannel
{
public:
	FModuleChannel();
	virtual ~FModuleChannel() { }

	// Called every time a new pattern is played
	virtual void ResetPattern(FModuleState*) pure;
	// Called every time tick is == 0
	virtual void ProcessRow(FModuleState*, const FModuleNote&) pure;
	// Called every time tick is > 0
	virtual void ProcessEffects(FModuleState*) pure;

	// Compute final volume (0 - 4096)
	virtual void ComputeFinalVolume(int& rVolumeL, int& rVolumeR) const pure;
	// Compute frequency from current period
	virtual int ComputeFinalFrequency() const pure;
	// Returns the global volume to mix the channel with (0 - 64)
	virtual int GetGlobalVolume(const FModuleState* pState) const { return pState->GetGlobalVolume(); }

	// Initialize channel
	void Initialize(const FModuleSong* pModule, int iChannel);

	// Restart voice at m_TrigPosition
	void RetrigVoice();
	// Stop voice
	void StopVoice();
	// Resume a stopped voice
	void ResumeVoice();
	// Flag that a specific mixer state has changed
	void FlagMixerChange(int Flags) { m_MixerChanges |= Flags; }
	// Apply mixer changes to frame
	void ApplyMixerChanges(const FModuleState* pState, FModuleFrame& rFrame);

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
	// Set period add (vibrato)
	void SetPeriodAdd(int);
	// Set second period add (instrument vibrato)
	void SetPeriodAdd2(int);
	// Set sample position to use when restarting voice
	void SetTrigPosition(int Position) { m_TrigPosition = Position; }
	// Set active instrument and sample
	void SetActiveInstrumentSample(int iInstrument, int iSample);
	// Set active instrument and sample from note number
	void SetActiveInstrumentSampleFromNote(int iInstrument, int Note);
	// Invalidate active instrument and sample
	void ClearActiveInstrumentSample();

	// Returns the volume
	F_INLINE int GetVolume() const { return m_Volume; }
	// Returns the volume add
	F_INLINE int GetVolumeAdd() const { return m_VolumeAdd; }
	// Returns the panning
	F_INLINE int GetPanning() const { return m_Panning; }
	// Returns the period
	F_INLINE int GetPeriod() const { return m_Period; }
	// Returns the period add
	F_INLINE int GetPeriodAdd() const { return m_PeriodAdd; }
	// Returns the second period add
	F_INLINE int GetPeriodAdd2() const { return m_PeriodAdd2; }
	// Returns a pointer to the active sample
	const FModuleSample* GetActiveSample() const { return m_pSample; }
	// Returns a pointer to the active instrument
	const FModuleInstrument* GetActiveInstrument() const { return m_pInstrument; }

	// Returns true if muted
	F_INLINE bool IsMuted() const { return m_bMuted; }
	// Returns true if playing
	F_INLINE bool IsPlaying() const { return m_bPlaying; }
	// Returns true if the specified note is valid for the specified instrument
	F_INLINE bool IsValidNote(int iInstrument, int Note) const { return m_pSong && m_pSong->IsValidNote(iInstrument, Note); }
	// Returns true if the specified index is a valid instrument
	F_INLINE bool IsValidInstrument(int iInstrument) const { return m_pSong && m_pSong->IsValidInstrument(iInstrument); }
	// Returns true if the specified instrument and sample index is valid
	F_INLINE bool IsValidInstrumentSample(int iInstrument, int iSample) const { return m_pSong && m_pSong->IsValidInstrumentSample(iInstrument, iSample); }

protected:
	const FModuleSong* m_pSong;				// Pointer to song

	FModuleNote m_Note;						// Current note
	int16 m_iLastInstrument;				// Last instrument number
	uint8 m_PrevEffect;						// TODO: Remove
	uint8 m_PrevEffectParam;				// TODO: Remove

private:
	const FModuleSample* m_pSample;			// Pointer to active sample
	const FModuleInstrument* m_pInstrument;	// Pointer to active instrument

	int32 m_TrigPosition;
	int32 m_Period;							// Current channel period
	int32 m_PeriodAdd;						// Used by effects (vibrato & arpeggio)
	int32 m_PeriodAdd2;						// Used by instrument auto-vibrato
	int32 m_Volume;							// Current channel volume (0 - 64)
	int32 m_VolumeAdd;						// Used by effects (tremolo)
	int32 m_iActiveInstrument;				// Active instrument number
	int32 m_iActiveSample;					// Active sample number
	uint8 m_iChannel;						// Channel index
	uint8 m_MixerChanges;					// Mixer changes made in a tick (period, volume, pan)
	uint8 m_Panning;						// Current channel pan (0 - 255)
	bool m_bMuted;							// Channel is muted
	bool m_bPlaying;						// Channel is playing
};
