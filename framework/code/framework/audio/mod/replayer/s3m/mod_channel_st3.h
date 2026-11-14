// ----------------------------------------------------------------
// File: mod_channel_st3.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/audio/mod/replayer/mod_channel.h>
#include "mod_sequencer_st3.h"

// ----------------------------------------------------------------
// Class:		FModuleChannel_ST3
// Description:	Scream Tracker 3 emulation
// ----------------------------------------------------------------
class FModuleChannel_ST3 : public FModuleChannel
{
public:
	static constexpr int C4_FREQUENCY		= 8363;
	static constexpr int AMIGA_LIMIT_MIN	= 453;		// ComputeNotePeriod(12*6 - 1, C4_FREQUENCY)
	static constexpr int AMIGA_LIMIT_MAX	= 3424;		// ComputeNotePeriod(12*3, C4_FREQUENCY)
	static constexpr int PERIOD_LIMIT_MIN	= 64;
	static constexpr int PERIOD_LIMIT_MAX	= 32767;

	// Song format flags matching the S3M header flags
	enum
	{
		FLAG_ST2_VIBRATO					= F_BIT(0),
		FLAG_0VOL_OPTIMIZATION				= F_BIT(3),
		FLAG_AMIGA_LIMITS					= F_BIT(4),
		FLAG_ST300_VOLUMESLIDES				= F_BIT(6),
		FLAG_MODPLUG_OCTAVES				= F_BIT(14),
		FLAG_SBPRO_STEREO					= F_BIT(15),
	};

	// Effects
	enum
	{
		EFFECT_A_SET_SPEED					= 0x01,		// Param memory = Immediate
		EFFECT_B_JUMP_TO_ORDER				= 0x02,		// Param memory = Immediate
		EFFECT_C_PATTERN_BREAK				= 0x03,		// Param memory = Immediate
		EFFECT_D_VOLUME_SLIDE				= 0x04,		// Param memory = Last set
		EFFECT_E_PORTA_DOWN					= 0x05,		// Param memory = Last set
		EFFECT_F_PORTA_UP					= 0x06,		// Param memory = Last set
		EFFECT_G_TONE_PORTA					= 0x07,		// Param memory = Tone portamento
		EFFECT_H_VIBRATO					= 0x08,		// Param memory = Vibrato
		EFFECT_I_TREMOR						= 0x09,		// Param memory = Last set
		EFFECT_J_ARPEGGIO					= 0x0A,		// Param memory = Last set
		EFFECT_K_VOLSLIDE_VIBRATO			= 0x0B,		// Param memory = Last set
		EFFECT_L_VOLSLIDE_TONE_PORTA		= 0x0C,		// Param memory = Last set
		EFFECT_O_SAMPLE_OFFSET				= 0x0F,		// Param memory = Sample offset
		EFFECT_Q_RETRIG						= 0x11,		// Param memory = Last set
		EFFECT_R_TREMOLO					= 0x12,		// Param memory = Last set
		EFFECT_S_COMMANDS					= 0x13,		// Param memory = Last set for S00
		EFFECT_T_SET_TEMPO					= 0x14,		// Param memory = Immediate
		EFFECT_U_FINE_VIBRATO				= 0x15,		// Param memory = Vibrato
		EFFECT_V_SET_GLOBAL_VOLUME			= 0x16,		// Param memory = Immediate
	};

	// Special effects (Sxy)
	enum
	{
		EFFECT_S_SET_GLISSANDO				= 0x01,
		EFFECT_S_SET_FINETUNE				= 0x02,
		EFFECT_S_SET_VIBRATO_WAVEFORM		= 0x03,
		EFFECT_S_SET_TREMOLO_WAVEFORM		= 0x04,
		EFFECT_S_SET_PANNING				= 0x08,
		EFFECT_S_STEREO_CONTROL				= 0x0A,
		EFFECT_S_PATTERN_LOOP				= 0x0B,
		EFFECT_S_NOTE_CUT					= 0x0C,
		EFFECT_S_NOTE_DELAY					= 0x0D,
		EFFECT_S_PATTERN_DELAY				= 0x0E,
	};

public:
	explicit FModuleChannel_ST3(FModuleSequencer_ST3* pSequencer);
	~FModuleChannel_ST3() = default;

	// Called every time a new pattern is played
	virtual void ResetPattern(FModuleState*) override { m_WaveformRandom = 0; }
	// Reads the event of the channel on a row
	virtual void ProcessRow(FModuleState* pState, const FModuleNote& Note) override;
	// Runs the effects on the ticks after the row is read
	virtual void ProcessEffects(FModuleState* pState) override;

	// Compute final volume including the global volume
	virtual void ComputeFinalVolume(int& rVolumeL, int& rVolumeR) const override;
	// Compute frequency from the final period
	virtual int ComputeFinalFrequency() const override;
	// Returns true if the voice has a period to play at
	virtual bool HasFinalPeriod() const override { return GetCurrentPeriod() != 0; }

private:
	// Plays the instrument, note and volume of the row
	void ProcessNote();
	// Plays the instrument, note and volume of the row on an AdLib channel
	void ProcessAdlibNote();
	// Triggers or keys off the note of the row
	void HandleNewNote();
	// Runs the effects on tick 0
	void InitEffects(FModuleState* pState);

	// Returns the period with all modifiers applied
	int GetCurrentPeriod() const;
	// Returns the current period within the limits
	int ComputeFinalPeriod() const;
	// Returns the period of a note at a C4 frequency
	int ComputeNotePeriod(int Note, int C4Frequency) const;

	// Resets the volume and C4 frequency to the sample
	void ResetInstrument();
	// Sets the volume, which is the only time a voice picks up the global volume
	void UpdateVolume(int Volume);
	// Sets the period within the limits
	void SetPeriodWithLimit(int Period);
	// Clears the period modifier
	void ResetPeriodAdd();

	// Starts the arpeggio on tick 0
	void InitArpeggio();
	// Plays the note and the two notes of the parameter in turn
	void UpdateArpeggio(int Tick);
	// Starts the volume slide on tick 0
	void InitVolumeSlide();
	// Slides the volume and returns true if it slid
	bool UpdateVolumeSlide(int Tick);
	// Starts the portamento up on tick 0
	void InitPortaUp();
	// Slides the pitch up
	void UpdatePortaUp(int Tick);
	// Starts the portamento down on tick 0
	void InitPortaDown();
	// Slides the pitch down
	void UpdatePortaDown(int Tick);
	// Slides the period to the target
	void UpdateTonePorta();
	// Rounds the period to a note
	void UpdateGlissando();
	// H and U store their parameter after tick 0 only and write it back like G
	void UpdateVibratoParam();
	// Moves the period by the vibrato wave
	void UpdateVibrato(const bool bFine);
	// Moves the volume by the tremolo wave
	void UpdateTremolo();
	// Turns the volume on and off
	void UpdateTremor();
	// Triggers the note again and changes the volume
	void UpdateRetrig();
	// Stops the voice on the cut tick
	void DoNoteCut();
	// Stops the voice so it can resume
	void PauseVoice();
	// Resumes a voice stopped by a note cut
	void ResumeNoteCut();
	// Plays the delayed note on its tick
	void DoNoteDelay();

	// Returns true if the row has a tone portamento
	bool IsTonePortamento() const;
	// Returns true if the note is a key off
	bool IsKeyOffNote() const { return m_Note.m_NoteNumber == F_MOD_NOTE_KEY_OFF; }
	// Returns true if the channel is an AdLib channel
	bool IsAdlibChannel() const { return GetSong()->GetAdlibChannel(GetChannel()) != -1; }
	// Returns true if the song has a FLAG_* flag
	bool HasSongFlag(int Flag) const { return GetSong()->HasFlag(Flag); }
	// Returns the ST3 song
	const FModuleSong_ST3* GetSong() const { return m_pSequencer->GetSong(); }

private:
	FModuleSequencer_ST3* m_pSequencer;		// Song flow shared by all channels
	int32 m_SampleOffset = 0;
	int32 m_SampleOffset00 = 0;
	uint16 m_WaveformRandom = 0;
	uint16 m_LastC4Frequency = C4_FREQUENCY;
	uint16 m_TonePortaPeriod = 0;
	int16 m_TonePortaSpeed = 0;
	uint8 m_LastParam = 0;
	uint8 m_GlissandoControl = 0;
	uint8 m_ArpeggioNote = 0;				// Last note read from the pattern
	uint8 m_VibratoPosition = 0;
	uint8 m_VibratoControl = 0;
	uint8 m_VibratoParam = 0;
	uint8 m_TremoloControl = 0;
	uint8 m_StereoControl = 0;
	uint8 m_TickCounter = 0;				// Shared by Q, SC and SD
	uint8 m_TremorTick = 0;
	uint8 m_TremorOn = 0;
	uint8 m_NoteVolume = 0;					// Volume from the instrument or volume column
	uint8 m_GlobalVolume = 64;				// Global volume read when the volume was last set
	uint8 m_ZeroVolumeRows = 0;				// Rows without data at volume 0 left until the voice stops
	bool m_bKeyOff = false;
	bool m_bNoteCut = false;
	bool m_bAdlibKeyOff = false;
	bool m_bResumeFromStart = false;		// A Q on a stopped voice restarts it when it resumes
	bool m_bZeroVolumeCut = false;			// Zero volume optimization stopped the voice and only an instrument plays it again
};
