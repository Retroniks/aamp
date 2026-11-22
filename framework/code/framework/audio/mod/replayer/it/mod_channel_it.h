// ----------------------------------------------------------------
// File: mod_channel_it.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/audio/mod/replayer/mod_channel.h>
#include "mod_song_it.h"

class FModuleSequencer_IT;
class FModuleVirtualChannel_IT;

// ----------------------------------------------------------------
// Class:		FModuleChannel_IT
// Description:	Impulse Tracker host channel that reads the pattern channel
// ----------------------------------------------------------------
class FModuleChannel_IT : public FModuleChannel
{
	friend class FModuleVirtualChannel_IT;
	friend class FModuleSequencer_IT;

public:
	// Host flags
	enum
	{
		FLAG_UPDATE_EFFECT				= F_BIT(0),
		FLAG_ALWAYS_UPDATE_EFFECT		= F_BIT(1),
		FLAG_CHANNEL_ON					= F_BIT(2),
		FLAG_PITCH_SLIDE_ONGOING		= F_BIT(4),
		FLAG_ROW_UPDATED				= F_BIT(6),
		FLAG_APPLY_RANDOM_VOLUME		= F_BIT(7),
		FLAG_UPDATE_VOLCOL				= F_BIT(8)
	};

	// Song format flags matching the IT header flags
	enum
	{
		SONG_FLAG_STEREO				= F_BIT(0),
		SONG_FLAG_INSTRUMENT_MODE		= F_BIT(2),
		SONG_FLAG_LINEAR_SLIDES			= F_BIT(3),
		SONG_FLAG_OLD_EFFECTS			= F_BIT(4),
		SONG_FLAG_COMPATIBLE_GXX		= F_BIT(5)
	};

	// Notes of TranslatedNote from 120 and up
	enum
	{
		NOTE_FADE						= 253,
		NOTE_CUT						= 254,
		NOTE_OFF						= 255
	};

	// Fields of a cell, NotePackMask in IT with the bit of a stored and of a reused field
	enum
	{
		MASK_NOTE						= 0x11,
		MASK_INSTRUMENT					= 0x22,
		MASK_VOLUME_COLUMN				= 0x44,
		MASK_EFFECT						= 0x88
	};

	// Volume column commands from 65 and up
	enum
	{
		VOLCMD_FINE_VOLUME_SLIDE_UP,
		VOLCMD_FINE_VOLUME_SLIDE_DOWN,
		VOLCMD_VOLUME_SLIDE_UP,
		VOLCMD_VOLUME_SLIDE_DOWN,
		VOLCMD_PORTA_DOWN,
		VOLCMD_PORTA_UP,
		VOLCMD_TONE_PORTA,
		VOLCMD_VIBRATO
	};

	// Commands
	enum
	{
		CMD_NONE,
		CMD_SET_SPEED,
		CMD_JUMP_TO_ORDER,
		CMD_BREAK_TO_ROW,
		CMD_VOLUME_SLIDE,
		CMD_PORTA_DOWN,
		CMD_PORTA_UP,
		CMD_TONE_PORTA,
		CMD_VIBRATO,
		CMD_TREMOR,
		CMD_ARPEGGIO,
		CMD_VIBRATO_VOLUME_SLIDE,
		CMD_TONE_PORTA_VOLUME_SLIDE,
		CMD_SET_CHANNEL_VOLUME,
		CMD_CHANNEL_VOLUME_SLIDE,
		CMD_SAMPLE_OFFSET,
		CMD_PANNING_SLIDE,
		CMD_RETRIG,
		CMD_TREMOLO,
		CMD_SPECIAL,
		CMD_TEMPO,
		CMD_FINE_VIBRATO,
		CMD_SET_GLOBAL_VOLUME,
		CMD_GLOBAL_VOLUME_SLIDE,
		CMD_SET_PANNING,
		CMD_PANBRELLO,
		CMD_MIDI_MACRO
	};

	// Commands of Sxy
	enum
	{
		SPECIAL_VIBRATO_WAVEFORM		= 0x30,
		SPECIAL_TREMOLO_WAVEFORM		= 0x40,
		SPECIAL_PANBRELLO_WAVEFORM		= 0x50,
		SPECIAL_EXTRA_TICKS				= 0x60,
		SPECIAL_INSTRUMENT				= 0x70,
		SPECIAL_SET_PANNING				= 0x80,
		SPECIAL_SURROUND				= 0x90,
		SPECIAL_HIGH_OFFSET				= 0xA0,
		SPECIAL_PATTERN_LOOP			= 0xB0,
		SPECIAL_NOTE_CUT				= 0xC0,
		SPECIAL_NOTE_DELAY				= 0xD0,
		SPECIAL_PATTERN_DELAY			= 0xE0,
		SPECIAL_MIDI_MACRO				= 0xF0
	};

public:
	FModuleChannel_IT(FModuleSequencer_IT* pSequencer, int iChannel);
	~FModuleChannel_IT() = default;

	// Called every time a new pattern is played
	virtual void ResetPattern(FModuleState*) override { }
	// Reads the cell and runs the command on the first tick of a row
	virtual void ProcessRow(FModuleState* pState, const FModuleNote& Note) override;
	// Runs the command on the other ticks of a row and again on the first tick of a repeated row
	virtual void ProcessEffects(FModuleState* pState) override;
	// Returns the start row and count of SBx in one value
	virtual uint32 GetPatternLoopState() const override { return m_PattLoopCount != 0 ? uint32(m_PattLoopStartRow) << 8 | m_PattLoopCount : 0; }
	// Keeps the note memory of a cell of a row skipped by a jump, UpdateGOTONote in IT
	void SkipNote(const FModuleNote& Note);

	// Not used, the slave channel is mixed
	virtual void ComputeFinalVolume(int& rVolumeL, int& rVolumeR) const override { rVolumeL = rVolumeR = 0; }
	// Not used, the slave channel is mixed
	virtual int ComputeFinalFrequency() const override { return 0; }

private:
	// Translates the note and sample and runs the command of the cell
	void PreInitCommand();
	// Mutes the slave of a channel that the song mutes
	void MuteSlave();
	// Runs the command of the cell on the first tick of a row, InitCommandTable in IT
	void InitCommand();
	// Runs the command of the cell on the other ticks of a row, CommandTable in IT
	void UpdateCommand();
	// Plays the note, instrument and volume column of a cell
	void InitNoCommand();
	// Sets the volume of the volume column or the default volume of the sample
	void NoOldEffect(uint8 Flags);
	// Stores the flags of the row
	void InitNoCommand3(uint8 Flags);
	// Selects the loop and sets the volume of a new note or a note off
	void InitNoCommand11(FModuleVirtualChannel_IT* pSlave, uint8 Flags);
	// Sets the pan of the channel and the slave (0 - 64 or PAN_SURROUND)
	void SetPan(int Pan);
	// Sets the volume of the channel and the slave (0 - 64), CommandD2 in IT
	void SetVolume(FModuleVirtualChannel_IT* pSlave, int Volume);
	// Sets the channel volume of the channel and the slave (0 - 64), InitCommandM2 in IT
	void SetChannelVolume(int Volume);
	// Starts a slave for a new note, with the new note action, duplicate check and voice stealing in instrument mode. Returns nullptr if the note does not play
	FModuleVirtualChannel_IT* AllocateChannel(uint8& rFlags);
	// Starts the slave of the channel for a new note in sample mode. Returns nullptr if the sample does not play
	FModuleVirtualChannel_IT* AllocateChannelSample(uint8& rFlags);
	// Starts a slave for a new note of an instrument. Returns nullptr if the sample does not play
	FModuleVirtualChannel_IT* AllocateChannelInstrument(FModuleVirtualChannel_IT* pSlave, const FModuleInstrument_IT* pInstrument, uint8& rFlags);
	// Returns the slave of the channel that the duplicate check of an instrument matches or nullptr
	FModuleVirtualChannel_IT* DuplicateCheck(const FModuleInstrument_IT* pInstrument, uint8 DCValue) const;
	// Sets up a slave for the instrument of a new note
	void InitPlayInstrument(FModuleVirtualChannel_IT* pSlave, const FModuleInstrument_IT* pInstrument);
	// Applies the random volume and pan of the instrument to the slave
	void ApplyRandomValues();

	// Returns the sample of a 1 based sample number or nullptr if it does not play
	const FModuleSample* GetPlayableSample(int SampleNumber) const;
	// Returns the instrument of a 1 based instrument number or nullptr if it is not in the song
	const FModuleInstrument_IT* GetInstrument(int InstrumentNumber) const;

	// Runs the volume column command of the cell on the first tick of a row
	void InitVolumeEffect();
	// Runs the volume column command of the cell on the other ticks of a row, VolumeEffectTable in IT
	void UpdateVolumeEffect();
	// Volume column volume slide up
	void VolumeCommandC();
	// Volume column volume slide down
	void VolumeCommandD();
	// Volume column pitch slide down
	void VolumeCommandE();
	// Volume column pitch slide up
	void VolumeCommandF();
	// Volume column tone portamento
	void VolumeCommandG();
	// Starts the vibrato of Hxy, Kxy, Uxy and the volume column on the first tick
	void InitVibrato();

	// Axx
	void InitCommandA();
	// Bxx
	void InitCommandB();
	// Cxx
	void InitCommandC();
	// Dxy
	void InitCommandD();
	// Dxy, Kxy and Lxy on the first tick
	void InitCommandD7(FModuleVirtualChannel_IT* pSlave);
	// Dxy slide
	void CommandD();
	// Exx
	void InitCommandE();
	// Fxx
	void InitCommandF();
	// Gxx
	void InitCommandG();
	// Gxx, Lxx and the volume column tone portamento on the first tick
	void InitCommandG11();
	// Changes the sample of a tone portamento. Returns false if the sample does not play
	bool ChangeSample(FModuleVirtualChannel_IT* pSlave, int iSample);
	// Hxy
	void InitCommandH();
	// Kxy
	void InitCommandK();
	// Lxy
	void InitCommandL();
	// Mxx
	void InitCommandM();
	// Nxy
	void InitCommandN();
	// Nxy slide
	void CommandN();
	// Oxx
	void InitCommandO();
	// Pxy
	void InitCommandP();
	// Exx slide
	void CommandE();
	// Fxx slide
	void CommandF();
	// Gxx slide
	void CommandG();
	// Hxy and Uxy vibrato
	void CommandH();
	// Slides the frequency by a vibrato value
	void CommandH5(int VibratoData);
	// Kxy vibrato and slide
	void CommandK();
	// Lxy tone portamento and slide
	void CommandL();
	// Pxy slide
	void CommandP();
	// Slides the frequency down and keeps it, CommandEChain in IT
	void SlideDown(int SlideValue);
	// Slides the frequency up and keeps it, CommandFChain in IT
	void SlideUp(int SlideValue);
	// Returns the slide value of Exx, Fxx and Gxx
	int GetSlideValue() const { return m_aMiscEffectData[0] | (m_aMiscEffectData[1] << 8); }
	// Sets the slide value of Exx, Fxx and Gxx
	void SetSlideValue(int SlideValue);
	// Sxy
	void InitCommandS();
	// SCx and SDx on the other ticks
	void CommandS();
	// Txx
	void InitCommandT();
	// Txx slide
	void CommandT();
	// Uxy
	void InitCommandU();
	// Xxx
	void InitCommandX();
	// Ixy
	void InitCommandI();
	// Jxy
	void InitCommandJ();
	// Qxy
	void InitCommandQ();
	// Rxy
	void InitCommandR();
	// Vxx
	void InitCommandV();
	// Wxy
	void InitCommandW();
	// Yxy
	void InitCommandY();
	// Starts the tremolo of Rxy on the first tick
	void InitTremolo();
	// Ixy tremor
	void CommandI();
	// Jxy arpeggio
	void CommandJ();
	// Qxy retrig
	void CommandQ();
	// Rxy tremolo
	void CommandR();
	// Changes the volume of the tick by a tremolo value
	void CommandR2(int TremoloData);
	// Wxy slide
	void CommandW();
	// Yxy panbrello
	void CommandY();
	// Zxx
	void InitCommandZ();
	// Returns the song, which is an IT song in the IT replayer
	const FModuleSong_IT* GetSong() const;
	// Returns true if the song has a SONG_FLAG_* flag
	bool HasSongFlag(int Flag) const;

	// Converts a note of the song to the note byte of IT, 253 - 255 for fade, cut and off
	static uint8 ToITNote(int Note);

private:
	FModuleSequencer_IT* m_pSequencer;				// Song flow shared by all channels
	FModuleVirtualChannel_IT* m_pSlave = nullptr;	// Slave channel the notes play on, kept after the slave has been let go

	uint8 m_aMiscEffectData[16] = {};				// State of the command that plays
	uint32 m_PortaFreq = 0;							// Frequency the tone portamento slides to
	uint16 m_Flags = 0;								// FLAG_* of the channel
	uint8 m_NotePackMask = 0;						// Fields of the current cell
	uint8 m_RawNote = 0;							// Note of the cell, 253 - 255 for fade, cut and off
	uint8 m_Instrument = 0;							// 1 based instrument of the cell
	uint8 m_RawVolumeColumn = 0;					// Volume column of the cell
	uint8 m_Cmd = 0;								// Command of the cell, 1 for A
	uint8 m_CmdValue = 0;							// Command value of the cell
	uint8 m_TranslatedNote = 0;						// Note that plays
	uint8 m_Sample = 0;								// 1 based sample that plays
	uint8 m_VolumeSet = 0;							// Volume of new notes (0 - 64)
	uint8 m_VolumeCmd = 0;							// Volume column command of the cell
	uint8 m_VolumeCmdValue = 0;						// Last value of the volume column volume slides
	int8 m_VolumeSlideDelta = 0;					// Volume step per tick of Dxy
	uint8 m_EffectMem_DKL = 0;						// Last value of Dxy, Kxy and Lxy
	uint8 m_EffectMem_N = 0;						// Last value of Nxy
	uint8 m_EffectMem_O = 0;						// Last value of Oxx
	uint8 m_EffectMem_P = 0;						// Last value of Pxy
	uint8 m_HighSampleOffset = 0;					// High byte of Oxx set by SAx
	uint8 m_EffectMem_EFG = 0;						// Last value of Exx, Fxx and Gxx
	uint8 m_EffectMem_G_Compat = 0;					// Last value of Gxx with compatible Gxx
	uint8 m_VibratoWaveform = 0;					// Waveform of the vibrato (0 - 3), 3 is random
	uint8 m_VibratoPos = 0;							// Waveform position of the vibrato
	uint8 m_VibratoDepth = 0;						// Depth of the vibrato
	uint8 m_VibratoSpeed = 0;						// Speed of the vibrato
	int8 m_LastVibratoData = 0;						// Waveform value of the last vibrato tick
	uint8 m_TremoloWaveform = 0;					// Waveform of the tremolo (0 - 3), 3 is random
	uint8 m_TremoloPos = 0;							// Waveform position of the tremolo
	uint8 m_TremoloDepth = 0;						// Depth of the tremolo
	uint8 m_TremoloSpeed = 0;						// Speed of the tremolo
	int8 m_LastTremoloData = 0;						// Waveform value of the last tremolo tick
	uint8 m_PanbrelloWaveform = 0;					// Waveform of the panbrello (0 - 3), 3 is random
	uint8 m_PanbrelloPos = 0;						// Waveform position or ticks to the next random value
	uint8 m_PanbrelloDepth = 0;						// Depth of the panbrello
	uint8 m_PanbrelloSpeed = 0;						// Speed of the panbrello
	int8 m_LastPanbrelloData = 0;					// Last random value of the panbrello
	uint8 m_EffectMem_I = 0;						// Last value of Ixy
	uint8 m_EffectMem_J = 0;						// Last value of Jxy
	uint8 m_EffectMem_Q = 0;						// Last value of Qxy
	uint8 m_EffectMem_W = 0;						// Last value of Wxy
	uint8 m_TremorCount = 0;						// Ticks left of the tremor state
	uint8 m_TremorOnOff = 0;						// 1 while the tremor plays the note
	uint8 m_RetrigCount = 0;						// Ticks left to the next retrig
	uint8 m_EffectMem_S = 0;						// Last value of Sxy
	uint8 m_EffectMem_T = 0;						// Last value of Txx
	uint8 m_EffectMem_SFx = 0;						// Macro of Zxx below 80, set by SFx
	uint8 m_PattLoopStartRow = 0;					// Row SBx jumps back to
	uint8 m_PattLoopCount = 0;						// Jumps back of SBx left
	uint8 m_ChannelPan;								// Pan of new notes (0 - 64 or PAN_SURROUND)
	uint8 m_ChannelVolume;							// Channel volume (0 - 64)

	bool m_bMuted;									// The channel is muted in the song
};
