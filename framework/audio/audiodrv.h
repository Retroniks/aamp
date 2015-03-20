// ----------------------------------------------------------------
// File: audiodrv.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/driver/devicedriver.h>

class FVoice;
class FVoicePool;

// Audio formats
enum FAudioFormat
{
	F_AUDIO_FMT_STEREO						= 2,	// 2 channel stereophonic output
};

// Misc constants
enum
{
	F_AUDIO_ALIGNMENT_WAVEFORM				= 16,	// All waveform data pointers must be aligned to this value
	F_AUDIO_ALIGNMENT_WAVEFORM_LEN			= 4,	// All waveforms must have a byte-length aligned to this value 
};

// ----------------------------------------------------------------
// Class:		FMusic
// Description: Callback for music playback
// ----------------------------------------------------------------
class FMusic
{
public:
	virtual ~FMusic() { }
	// Returns the number of Beats Per Minute. 125 BPM equals 50 hz
	virtual int	GetBPM() const pure;
	// Called for each tick
	virtual void Tick() pure;
};

// ----------------------------------------------------------------
// Class:		FAudioDriverInfo
// Description: N/A
// ----------------------------------------------------------------
class FAudioDriverInfo
{
public:
	int m_SampleRate;
	int m_nPlayingVoices;

	FAudioFormat m_Format;
};

// ----------------------------------------------------------------
// Class:		FAudioDriver
// Description: N/A
// ----------------------------------------------------------------
class FAudioDriver : public FDeviceDriver
{
	F_CLASS_DECLARE(FAudioDriver, FDeviceDriver);

public:
	// Install driver
	virtual bool Install(FAudioFormat Format, int SuggestedLatency) pure;
	// Uninstall driver
	virtual void Uninstall() pure;

	// Allocates a new voice poll
	virtual FVoicePool* CreateVoicePool(int nChannels) pure;
	// Destrorys a voice pool
	virtual bool DestroyVoicePool(FVoicePool*) pure;

	// Set music player, null to disable
	virtual void SetMusic(FMusic*) pure;
	// Returns the default suggested latency
	virtual int GetSuggestedLatency() const pure;
	// Retruns info struct
	virtual FAudioDriverInfo GetInfo() const pure;
};
