// ----------------------------------------------------------------
// File: mod_channel_669.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/audio/mod/replayer/mod_channel.h>
#include "mod_sequencer_669.h"

// ----------------------------------------------------------------
// Class:		FModuleChannel_669
// Description:	Composer 669 v1.3 channel
// ----------------------------------------------------------------
class FModuleChannel_669 : public FModuleChannel
{
public:
	static constexpr uint8 MAX_VOLUME = 15;

	// Commands of the effect column (loader stores + 1)
	enum
	{
		EFFECT_NONE				= 0x0,
		EFFECT_PORTA_UP			= 0x1,
		EFFECT_PORTA_DOWN		= 0x2,
		EFFECT_TONE_PORTA		= 0x3,
		EFFECT_FREQUENCY_ADJUST	= 0x4,
		EFFECT_VIBRATO			= 0x5,
		EFFECT_SET_TEMPO		= 0x6,
	};

public:
	explicit FModuleChannel_669(FModuleSequencer_669* pSequencer);
	~FModuleChannel_669() = default;

	// Called every time a new pattern is played
	virtual void ResetPattern(FModuleState*) override { }
	// Reads the event of the channel on a row and runs the tick
	virtual void ProcessRow(FModuleState*, const FModuleNote&) override;
	// Runs the tick
	virtual void ProcessEffects(FModuleState*) override;

	// Compute final volume including the global volume (0 - 8192)
	virtual void ComputeFinalVolume(int& rVolumeL, int& rVolumeR) const override;
	// Returns the rate the Sound Blaster plays
	virtual int ComputeFinalFrequency() const override { return m_Rate; }
	// Returns true if the voice has a rate
	virtual bool HasFinalPeriod() const override { return m_Rate > 0; }

private:
	// Reads the note of the row, which clears the slides
	void ProcessNote(const FModuleNote& Note);
	// Runs the command of the row
	void ProcessCommand(const FModuleNote& Note);
	// Runs the slides, on every tick including the row tick
	void ProcessTick();
	// Plays a sample from the start, or nothing for a sample without data
	void StartSample(int iInstrument);
	// Sets the rate and volume of the mixer from the channel
	void SendMixer();

private:
	FModuleSequencer_669* m_pSequencer;		// Song flow

	int32 m_Rate = 0;						// Rate the Sound Blaster plays, 0 for none
	uint16 m_Frequency = 0;					// Frequency - 200h, wraps in 16 bits
	uint16 m_PortaTarget = 0;				// Frequency - 200h of the tone portamento target
	uint16 m_PortaTicks = 0;				// Ticks of the tone portamento left, 0 for none
	uint8 m_Slide = 0;						// Frequency slide per tick of A, B, C and E
	uint8 m_FrequencyAdjust = 0;			// Frequency added by D until the next command
	uint8 m_Volume = 0;						// 0 - 15
	uint8 m_SentVolume = 0;					// Volume the mixer plays
	bool m_bSlideDown = false;				// Slide direction
	bool m_bVibrato = false;				// E is active
};
