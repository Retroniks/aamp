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
	struct LInitInfo
	{
		// Number of channels
		int nChannels = 2;
		// Leave empty for default
		FStaticString m_PlatformAPI;
	};

	struct LPlatformInfo
	{
		// List of all supported platform APIs
		FArray<FStaticString> m_SupportedAPIs;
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
	// Returns info struct
	virtual LPlatformInfo GetPlatformInfo() const pure;

	// Mixer access
	FAudioMixer& GetMixer() { return m_Mixer; }

protected:
	FAudioMixer m_Mixer;
};
