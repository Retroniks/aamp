// ----------------------------------------------------------------
// File: audiodrv.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/container/staticstring.h>
#include <framework/driver/devicedriver.h>
#include <framework/audio/base/mixer/mixer.h>

class FAudioMixer;

// Constants
enum
{
	F_AUDIO_MAX_CHANNELS = 2
};

// ----------------------------------------------------------------
// Class:		FAudioDriver
// Description: N/A
// ----------------------------------------------------------------
class FAudioDriver : public FDeviceDriver
{
	F_CLASS_DECLARE(FAudioDriver, FDeviceDriver);

public:
	struct LApiInfo
	{
		// API name
		FString m_Name;
		// API identifer
		int m_PlatformAPI;
	};

	struct LInitInfo
	{
		// Number of channels
		int nChannels = 2;
		// Backend API to use, -1 for default
		int m_PlatformAPI = -1;
	};

	// Install driver and start audio processing
	virtual bool Install(const LInitInfo& InitInfo) pure;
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
	// Enumare all platform specific APIs
	virtual FArray<LApiInfo> EnumerateAPI() const pure;

	// Mixer access
	FAudioMixer& GetMixer() { return m_Mixer; }

protected:
	FAudioMixer m_Mixer;
};
