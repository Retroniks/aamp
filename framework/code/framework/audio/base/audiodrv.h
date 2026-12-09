// ----------------------------------------------------------------
// File: audiodrv.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/container/string.h>
#include <framework/audio/base/mixer/mixer.h>
#include <framework/audio/base/audioconstants.h>
#include <framework/driver/devicedriver.h>

// Constants
inline constexpr int F_AUDIO_DEFAULT_API	= -1;
inline constexpr int F_AUDIO_DEFAULT_RATE	= 0;

// ----------------------------------------------------------------
// Struct:		FAudioApiInfo
// Description:	N/A
// ----------------------------------------------------------------
struct FAudioApiInfo
{
	// API name
	FString m_Name;
	// API identifer
	int m_PlatformApi;
};

// ----------------------------------------------------------------
// Struct:		FAudioInitInfo
// Description:	N/A
// ----------------------------------------------------------------
struct FAudioInitInfo
{
	// Number of channels
	int m_nChannels = 2;
	// Sample rate
	int m_SampleRate = F_AUDIO_DEFAULT_RATE;
	// Backend API to use
	int m_PlatformApi = F_AUDIO_DEFAULT_API;
};

// ----------------------------------------------------------------
// Class:		FAudioDriver
// Description:	N/A
// ----------------------------------------------------------------
class FAudioDriver : public FDeviceDriver
{
	F_CLASS_DECLARE(FAudioDriver, FDeviceDriver);

public:
	// Install driver and start audio processing
	virtual bool Install(const FAudioInitInfo& InitInfo) pure;
	// Uninstall driver
	virtual void Uninstall() pure;
	// Start audio processing
	virtual void Start() pure;
	// Stop audio processing
	virtual void Stop() pure;
	// Returns true if audio is started
	virtual bool IsStarted() pure;
	// Returns CPU load [0, 1]
	virtual float32 GetLoad() const pure;
	// Returns the name of the installed API
	virtual FString GetInstalledApi() const pure;
	// Enumare all platform specific APIs
	virtual FArray<FAudioApiInfo> EnumerateApi() const pure;

	// Mixer access
	FAudioMixer& GetMixer() { return m_Mixer; }

protected:
	FAudioMixer m_Mixer;
};
