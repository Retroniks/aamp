// ----------------------------------------------------------------
// File: mod_virtualchannel_it.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/audio/mod/replayer/mod_virtualchannel.h>

class FModuleChannel_IT;
class FModuleSequencer_IT;

// ----------------------------------------------------------------
// Class:		FModuleVirtualChannel_IT
// Description:	Impulse Tracker slave channel that plays the notes of a host channel and follows the mix position of IT2's mixer
// ----------------------------------------------------------------
class FModuleVirtualChannel_IT : public FModuleVirtualChannel
{
	friend class FModuleChannel_IT;
	friend class FModuleSequencer_IT;

	// Position of an envelope
	struct LEnvelopeState
	{
		// Value in 16.16 fixed point
		int32 m_Value = 0;
		// Value step per tick
		int32 m_Delta = 0;
		// Tick of the envelope
		uint16 m_Tick = 0;
		// Point the envelope runs from in the low byte
		uint16 m_CurNode = 0;
		// Tick of the point the envelope runs toward
		uint16 m_NextTick = 0;
	};

public:
	// Slave flags
	enum
	{
		FLAG_CHAN_ON				= F_BIT(0),
		FLAG_RECALC_PAN				= F_BIT(1),
		FLAG_NOTE_OFF				= F_BIT(2),
		FLAG_FADEOUT				= F_BIT(3),
		FLAG_RECALC_VOLUME			= F_BIT(4),
		FLAG_FREQ_CHANGE			= F_BIT(5),
		FLAG_UPDATE_MIXER_VOLUME	= F_BIT(6),
		FLAG_NEW_NOTE				= F_BIT(8),
		FLAG_NOTE_STOP				= F_BIT(9),
		FLAG_LOOP_CHANGED			= F_BIT(10),
		FLAG_CHANNEL_MUTED			= F_BIT(11),
		FLAG_VOLUME_ENV_ON			= F_BIT(12),
		FLAG_PANENV_ON				= F_BIT(13),
		FLAG_PITCHENV_ON			= F_BIT(14),
		FLAG_PAN_CHANGED			= F_BIT(15)
	};

	// Pan of a surround slave or channel
	static constexpr int PAN_SURROUND = 100;
	// Set in the host channel number of a slave that its host has let go
	static constexpr int HOST_DISOWNED = 0x80;

public:
	explicit FModuleVirtualChannel_IT(FModuleSequencer_IT* pSequencer) { m_pSequencer = pSequencer; }
	~FModuleVirtualChannel_IT() = default;

	// Compute final volume (0 - 8192)
	virtual void ComputeFinalVolume(int& rVolumeL, int& rVolumeR) const override;
	// Returns the frequency in Hz
	virtual int ComputeFinalFrequency() const override { return GetPeriod(); }
	// The global volume is in the final volume
	virtual int GetGlobalVolume(const FModuleState*) const override { return 64; }

	// Computes the final volume and pan and applies the auto vibrato, UpdateSamples in IT
	void UpdateSample();
	// Updates the envelopes and fadeout, computes the final volume and pan and applies the auto vibrato, UpdateInstruments in IT
	void UpdateInstrument();
	// Sets the voice state the log reads and steps the mix position over a tick like IT2's mixer
	void UpdateMixer(int nMixSamples);
	// Restores the volume and frequency that effects changed for one tick, the first step of IT's Update for the next tick
	void RestoreTickValues();
	// Recalculates the final volume and pan on the next update
	void RecalculateVolume() { m_Flags |= FLAG_RECALC_PAN | FLAG_RECALC_VOLUME; }
	// Copies the state of another slave and keeps the voice of the virtual channel
	void CopySlave(const FModuleVirtualChannel_IT& Source);
	// Returns the host channel of the slave or nullptr
	const FModuleChannel_IT* GetHost() const { return m_pHost; }
	// Returns the value a letter of a MIDI macro sends for the slave or -1 for a letter that sends nothing
	int GetMacroValue(int Letter, int GlobalVolume) const;

	// Slides the frequency up, or down for a negative value, with the Amiga or linear slides of the song
	void PitchSlideUp(int SlideValue);
	// Slides the frequency down, or up for a negative value
	void PitchSlideDown(int SlideValue) { PitchSlideUp(-SlideValue); }
	// Slides the frequency up by 1/768 octave steps, or down for a negative value, with IT2.14's tables
	void PitchSlideUpLinear(int SlideValue);
	// Slides the frequency up by Amiga periods, or down for a negative value, with IT2.14's integer division
	void PitchSlideUpAmiga(int SlideValue);

private:
	// Applies the auto vibrato of the sample
	void UpdateAutoVibrato();
	// Selects the loop to play from the sample and the note off state
	void GetLoopInformation();
	// Stops the slave at the sample end
	void EndSample();
	// Stops the slave when a slide takes the frequency out of range
	void CutSlide();
	// Moves the mix position over a number of samples with a signed delta like the mix functions
	void StepPosition(int32 Delta, uint32 nSamples);
	// Steps the position of a slave mixed at zero volume
	void StepZeroVolume(uint32 nSamples);
	// Steps the position of a mixed slave and returns the number of samples mixed
	uint32 StepMixed(uint32 nSamples);

	// Ramps a mixer volume towards a destination over a number of samples like the mix functions
	static void RampVolume(int32& rVolume, int32 Destination, uint32 nSamples);
	// Steps an envelope a tick. Returns true when the envelope has passed its last point
	static bool UpdateEnvelope(const FModuleInstrument::LEnvelope& Envelope, LEnvelopeState& rState, bool bSustainReleased);

private:
	// Song flow shared by all channels
	FModuleSequencer_IT* m_pSequencer;
	// Host channel that plays on the slave
	FModuleChannel_IT* m_pHost = nullptr;
	// Sample that plays
	const FModuleSample* m_pSample = nullptr;
	// Instrument that plays in instrument mode
	const FModuleInstrument* m_pInstrument = nullptr;

	// Position of the volume envelope
	LEnvelopeState m_VolumeEnv;
	// Position of the pan envelope
	LEnvelopeState m_PanEnv;
	// Position of the pitch or filter envelope
	LEnvelopeState m_PitchEnv;

	// Frequency in Hz of the tick
	uint32 m_Frequency = 0;
	// Frequency in Hz without the effects of the tick
	uint32 m_FrequencySet = 0;
	// Mix position step per sample in 16.16 fixed point
	uint32 m_Delta32 = 0;
	// Fraction of the mix position
	uint32 m_Frac32 = 0;
	// Mix position
	int32 m_SamplingPosition = 0;
	// Mix position after the last mix, the log restarts the voice when the replayer moves it
	int32 m_MixedPosition = 0;
	// Start of the loop that plays
	int32 m_LoopBegin = 0;
	// End of the loop that plays
	int32 m_LoopEnd = 0;
	// Left mixer volume (0 - 16384)
	int32 m_LeftVolume = 0;
	// Right mixer volume (0 - 16384)
	int32 m_RightVolume = 0;
	// Left mixer volume the volume ramp starts from
	int32 m_OldLeftVolume = 0;
	// Right mixer volume the volume ramp starts from
	int32 m_OldRightVolume = 0;
	// Left final volume of the last VOLUME change
	int m_LastVolumeL = 0;
	// Right final volume of the last VOLUME change
	int m_LastVolumeR = 0;
	// Mode of the loop that plays
	FModuleWaveform::LLoopMode m_LoopMode = FModuleWaveform::LOOP_NONE;

	// FLAG_* of the slave
	uint16 m_Flags = FLAG_NOTE_STOP;
	// Final volume (0 - 32768)
	uint16 m_FinalVolume32768 = 0;
	// Fadeout volume (0 - 1024)
	uint16 m_FadeOut = 0;
	// Depth of the auto vibrato in 8.8 fixed point
	uint16 m_AutoVibratoDepth = 0;
	// Filter cutoff of the filter envelope in the low byte and resonance in the high byte
	uint16 m_MIDIBank = 0;
	// Song sample index
	int16 m_iSample = 0;
	// Cutoff (0 - 32385) or -1 while the filter is off
	int16 m_FilterCutoff = -1;

	// Waveform position of the auto vibrato
	uint8 m_AutoVibratoPos = 0;
	// Volume of the tick (0 - 64)
	uint8 m_Volume = 0;
	// Volume without the effects of the tick (0 - 64)
	uint8 m_VolumeSet = 0;
	// Channel volume (0 - 64)
	uint8 m_ChannelVolume = 0;
	// Sample global volume (0 - 128)
	uint8 m_SampleVolume = 0;
	// Pan of the tick (0 - 64 or PAN_SURROUND)
	uint8 m_Pan = 0;
	// Pan without the effects of the tick
	uint8 m_PanSet = 0;
	// Pan with the separation of the song (0 - 64 or PAN_SURROUND)
	uint8 m_FinalPan = 0;
	// Pan with the envelope and without the separation, which the y letter of a macro sends
	uint8 m_ShowPan = 0;
	// Resonance (0 - 127)
	uint8 m_FilterQ = 0;
	// Final volume (0 - 128) that voice stealing compares
	uint8 m_FinalVolume128 = 0;
	// Pattern note that started the slave
	uint8 m_Note = 0;
	// Pattern instrument that started the slave
	uint8 m_Instrument = 0;
	// Host channel with HOST_DISOWNED
	uint8 m_HostChannelNum = 0;
	// New note action of the instrument
	uint8 m_NNA = 0;
	// Duplicate check type of the instrument
	uint8 m_DCT = 0;
	// Duplicate check action of the instrument
	uint8 m_DCA = 0;

	// Ping-pong loop direction
	bool m_bLoopBackwards = false;
	// The mix routine steps the position without mixing
	bool m_bZeroVolumeMix = false;
};
