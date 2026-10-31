// ----------------------------------------------------------------
// File: mod_channel_poly.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/audio/mod/replayer/mod_channel.h>
#include "mod_sequencer_poly.h"

// ----------------------------------------------------------------
// Class:		FModuleChannel_Poly
// Description:	PolyTracker channel on GUS
// ----------------------------------------------------------------
class FModuleChannel_Poly : public FModuleChannel
{
public:
	static constexpr uint8 MAX_VOLUME		= 64;
	static constexpr uint8 MAX_PAN			= 15;
	static constexpr uint8 NOTE_OFF			= 0xFE;

	// Effects 0 - 9 and A - N (stored as + 1 with 0 for no effect)
	enum
	{
		EFFECT_ARPEGGIO						= 0x00,
		EFFECT_PORTA_UP						= 0x01,
		EFFECT_PORTA_DOWN					= 0x02,
		EFFECT_TONE_PORTA					= 0x03,
		EFFECT_VIBRATO						= 0x04,
		EFFECT_TONE_PORTA_VOLUME_SLIDE		= 0x05,
		EFFECT_VIBRATO_VOLUME_SLIDE			= 0x06,
		EFFECT_TREMOLO						= 0x07,
		EFFECT_SET_PAN						= 0x08,
		EFFECT_SAMPLE_OFFSET				= 0x09,
		EFFECT_VOLUME_SLIDE					= 0x0A,
		EFFECT_POSITION_JUMP				= 0x0B,
		EFFECT_SET_VOLUME					= 0x0C,
		EFFECT_PATTERN_BREAK				= 0x0D,
		EFFECT_EXTENDED						= 0x0E,
		EFFECT_SET_SPEED					= 0x0F,
		EFFECT_GLOBAL_VOLUME				= 0x10,
		EFFECT_RETRIGGER					= 0x11,
		EFFECT_FINE_VIBRATO					= 0x12,
		EFFECT_NOTE_SLIDE_UP				= 0x13,
		EFFECT_NOTE_SLIDE_DOWN				= 0x14,
		EFFECT_NOTE_SLIDE_UP_RETRIGGER		= 0x15,
		EFFECT_NOTE_SLIDE_DOWN_RETRIGGER	= 0x16,
		EFFECT_REVERSE_OFFSET				= 0x17,
	};

	// Extended effects
	enum
	{
		EXTENDED_FINE_PORTA_UP				= 0x1,
		EXTENDED_FINE_PORTA_DOWN			= 0x2,
		EXTENDED_VIBRATO_WAVE				= 0x4,
		EXTENDED_SET_FINETUNE				= 0x5,
		EXTENDED_PATTERN_LOOP				= 0x6,
		EXTENDED_TREMOLO_WAVE				= 0x7,
		EXTENDED_SET_PAN					= 0x8,
		EXTENDED_RETRIGGER					= 0x9,
		EXTENDED_FINE_VOLUME_UP				= 0xA,
		EXTENDED_FINE_VOLUME_DOWN			= 0xB,
		EXTENDED_NOTE_CUT					= 0xC,
		EXTENDED_NOTE_DELAY					= 0xD,
		EXTENDED_PATTERN_DELAY				= 0xE,
	};

	// GUS voice flags applied after each tick
	enum
	{
		FLAG_VOLUME							= F_BIT(0),
		FLAG_PERIOD							= F_BIT(1),
		FLAG_START							= F_BIT(2),
		FLAG_STOP							= F_BIT(3),
	};

public:
	explicit FModuleChannel_Poly(FModuleSequencer_Poly* pSequencer);
	~FModuleChannel_Poly() = default;

	// Called every time a new pattern is played
	virtual void ResetPattern(FModuleState*) override { }
	// Reads the event of the channel on a row and runs tick 0
	virtual void ProcessRow(FModuleState*, const FModuleNote&) override;
	// Runs a tick after the row or tick 0 of a repeated row
	virtual void ProcessEffects(FModuleState*) override;

	// Compute final volume including the global volume (0 - 8192)
	virtual void ComputeFinalVolume(int& rVolumeL, int& rVolumeR) const override;
	// Compute frequency from current period
	virtual int ComputeFinalFrequency() const override { return int(m_Rate); }
	// Returns true if the voice has a rate
	virtual bool HasFinalPeriod() const override { return m_Rate > 0; }

private:
	// Reads the event of the row
	void ReadEvent(const FModuleNote& Note);
	// Runs the effect of the tick and then updates the GUS voice
	void ProcessTick(int Tick, int PlayingRow);
	// Runs the effect of the channel on a tick
	void RunEffect(int Tick, int PlayingRow);
	// Runs the E command of the channel on a tick
	void RunExtended(int Tick, int PlayingRow);
	// Starts, stops or updates the GUS voice after the effect
	void UpdateVoice();
	// Starts the voice at the offset, a sample without data leaves the voice as it is
	void StartVoice();

	// Returns true if the effect of the row is a command
	bool IsEffect(uint8 Command) const { return m_Effect == Command + 1; }
	// Returns the 16-bit period of a 0-based note with the C4 speed of the channel
	uint16 GetNotePeriod(uint8 Note) const;
	// Returns the header of the instrument of the channel
	const FModuleSong_Poly::LInstrumentHeader& GetInstrumentHeader() const { return m_pSequencer->GetSong()->GetInstrumentHeader(m_iInstrument); }

	// Slides the period by 1xx or 2xx
	void DoPortamento(int Tick, int Direction);
	// Slides the period to the target note on the ticks after the row
	void DoTonePorta(int Tick);
	// Sets the period around the base period
	void DoVibrato(int DepthScale);
	// Sets the volume around the base volume
	void DoTremolo();
	// Slides the volume and runs the tone portamento or vibrato of 5xy and 6xy
	void DoVolumeSlide(int Tick);
	// Retriggers the sample every few ticks with a volume change
	void DoRetrigger(int Tick);
	// Slides the note by a number of semitones every few ticks
	void DoNoteSlide(int Tick, int Direction, uint8 Flags);
	// Sets the volume and the volume tremolo plays around
	void SetVolume(uint8 Volume);

	// Sets the GUS volume from the volume and the global volume
	void SetGusVolume(uint8 Volume);
	// Sets the GUS frequency from a period
	void SetGusFrequency(uint16 Period);
	// Sets the GUS pan, which has 4 bits
	void SetGusPan(uint8 Pan);

private:
	FModuleSequencer_Poly* m_pSequencer;		// Song flow

	uint32 m_Offset = 0;					// Start offset in bytes, which N plays backwards from
	uint32 m_C4Speed = 0;					// C4 speed of the instrument or E5x
	uint32 m_Rate = 0;						// Rate the GUS plays, 0 for none
	uint16 m_Period = 0;					// Period, 14317056 / Hz
	uint16 m_BasePeriod = 0;				// Period vibrato plays around
	uint16 m_PortaSpeed = 0;				// Tone portamento speed, the param * 4
	uint8 m_Volume = 0;						// 0 - 64
	uint8 m_BaseVolume = 0;					// Volume tremolo plays around
	uint8 m_Note = 0;						// 1-based note, 0 for none
	uint8 m_PortaNote = 0;					// Note of the tone portamento target
	uint8 m_iInstrument = 0;				// Instrument number, 0 for none
	uint8 m_Effect = 0;						// Effect + 1, 0 for none
	uint8 m_Param = 0;						// Effect param
	uint8 m_SlideParam = 0;					// Last param of 1xx and 2xx
	uint8 m_VolumeSlideParam = 0;			// Last param of Axy, 5xy and 6xy
	uint8 m_VibratoSpeed = 0;
	uint8 m_VibratoDepth = 0;
	uint8 m_VibratoPos = 0;					// 0 - 63
	uint8 m_VibratoWave = 0;				// 0 - 3
	uint8 m_TremoloSpeed = 0;
	uint8 m_TremoloDepth = 0;
	uint8 m_TremoloPos = 0;					// 0 - 63
	uint8 m_TremoloWave = 0;				// 0 - 3
	uint8 m_aArpeggioNotes[3] = {};			// 0-based notes the arpeggio plays in turn
	uint8 m_ArpeggioStep = 0;
	uint8 m_RetrigTicks = 0;				// Ticks between the retriggers of H and E9
	uint8 m_RetrigCounter = 0;
	uint8 m_RetrigVolume = 0;				// Volume change of H
	uint8 m_CutTicks = 0;					// Ticks left to the note cut
	uint8 m_DelayTicks = 0;					// Ticks left to the note delay
	uint8 m_NoteSlideSpeed = 0;				// Ticks between the steps of J, K, L and M
	uint8 m_NoteSlideStep = 0;				// Semitones of a step
	uint8 m_NoteSlideCounter = 0;
	uint8 m_Pan = 0;						// Pan of the channel, the param for 8xx
	uint8 m_SentPan = 0;					// Channel pan last sent to GUS
	uint8 m_GusVolume = 0;					// Index in the GUS volume table, 0 - 64
	uint8 m_Flags = 0;						// GUS voice flags of the tick
	bool m_bDelay = false;					// A note delay counts down
	bool m_bReverse = false;				// The next start plays backwards
	bool m_bPanLoaded = false;				// The pan of the header is the channel pan
};
