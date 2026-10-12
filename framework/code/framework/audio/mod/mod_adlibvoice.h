// ----------------------------------------------------------------
// File: mod_adlibvoice.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/base.h>
#include <framework/base/concurrency/mutex.h>

struct FAudioMixInfo;
struct FModuleAdlibInstrument;
struct OPL2_t;

// ----------------------------------------------------------------
// Class:		FModuleAdlibVoice
// Description:	Plays the AdLib channels of an S3M song on its own emulated OPL2
// ----------------------------------------------------------------
class FModuleAdlibVoice
{
	F_DELETE_COPY_MOVE_ASSIGN(FModuleAdlibVoice);

	struct LChannel
	{
		const FModuleAdlibInstrument* m_pInstrument = nullptr;
		int m_Volume = 0;
		bool m_bMute = false;
	};

public:
	FModuleAdlibVoice();
	~FModuleAdlibVoice();

	// Load the instrument of a channel (0 - 8)
	void SetInstrument(int iChannel, const FModuleAdlibInstrument*);
	// Set the volume (0 - 63) of a channel
	void SetVolume(int iChannel, int Volume);
	// Set channel mute on/off
	void SetMute(int iChannel, bool bMute);
	// Set the frequency of a channel in Hz
	void SetFrequency(int iChannel, int Frequency);
	// Key on a channel, which plays a note that is already on again if bRetrig is set
	void KeyOn(int iChannel, bool bRetrig);
	// Key off a channel
	void KeyOff(int iChannel);
	// Only keep the registers while seeking and key off every channel when done
	void SetSeek(bool bSeek);

	// Returns true, since the chip always plays
	bool IsPlaying() const { return true; }

	// Reset
	void Reset(const FAudioMixInfo&);
	// Mix audio
	void Mix(const FAudioMixInfo&, float32 OuterVolume);

private:
	// Write a register if it changes
	void Write(int Register, uint8 Value);
	// Write the operator levels of a channel for its instrument and volume
	void WriteVolume(int iChannel);

private:
	LChannel m_aChannels[9];
	FArray<uint16> m_Writes;				// Register writes for the audio thread as register << 8 | value
	FArray<uint16> m_MixWrites;				// Register writes the audio thread is applying
	FMutex m_Mutex;
	OPL2_t* m_pChip = nullptr;
	uint32 m_ChipSampleRate = 0;			// Sample rate the chip was started with
	uint8 m_aRegisters[256] = {};
	bool m_bSeek = false;
};
