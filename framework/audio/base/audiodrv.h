// ----------------------------------------------------------------
// File: audiodrv.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/driver/devicedriver.h>
#include <framework/audio/base/mixer/mixer.h>

class FMixer;

// Constants
enum
{
	F_AUDIO_MAX_CHANNELS = 2
};

// Audio formats
enum class FAudioFormat
{
	STEREO = 2,	// 2 channel stereophonic output
};

// ----------------------------------------------------------------
// Class:		FAudioDriverInfo
// Description: N/A
// ----------------------------------------------------------------
class FAudioDriverInfo
{
public:
	FAudioFormat m_Format;
	int m_SampleRate;
};

// ----------------------------------------------------------------
// Class:		FAudioDriver
// Description: N/A
// ----------------------------------------------------------------
class FAudioDriver : public FDeviceDriver
{
	F_CLASS_DECLARE(FAudioDriver, FDeviceDriver);

public:
	// Install driver and start audio processing
	virtual bool Install(FAudioFormat Format) pure;
	// Uninstall driver
	virtual void Uninstall() pure;
	// Start audio processing
	virtual void Start() pure;
	// Stop audio processing
	virtual void Stop() pure;
	// Returns true if audio is started
	virtual bool IsStarted() pure;
	// Returns CPU load [0, 1]
	virtual fp32 GetLoad() const pure;
	// Returns info struct
	virtual FAudioDriverInfo GetInfo() const pure;

	// Mixer access
	FMixer& GetMixer() { return m_Mixer; }

protected:
	FMixer m_Mixer;
};
