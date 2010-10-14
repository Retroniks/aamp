// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: audiodevice.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_AUDIODEVICE
#define FRAMEWORK_AUDIODEVICE

#include <framework/base/devicedriver.h>

class FVoice;
class FVoicePool;

// Audio device format
enum FAudioDeviceFmt
{
	AD_FMT_STEREO = 2,
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FMusic
// Description: Callback for music playback
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FMusic
{
public:
	virtual ~FMusic() { }
	virtual int	GetBPM() const pure;
	virtual void OnTick() pure;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FAudioDeviceInfo
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FAudioDeviceInfo
{
public:
	int m_SampleRate;
	int m_nPlayingVoices;

	FAudioDeviceFmt m_Format;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FAudioDevice
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FAudioDevice : public FDeviceDriver
{
	F_CLASS_DECLARE(FAudioDevice, FDeviceDriver);

public:
	// Initialize
	virtual bool Open(FAudioDeviceFmt Format, int SampleRate) pure;
	// Finalize
	virtual bool Close() pure;

	// Allocates a new voice poll
	virtual FVoicePool* CreateVoicePool(int nChannels) pure;
	// Destrorys a voice pool
	virtual bool DestroyVoicePool(FVoicePool*) pure;

	// Set music player, null to disable
	virtual void SetMusic(FMusic*) pure;
	// Retruns info struct
	virtual FAudioDeviceInfo GetInfo() const pure;
};

#endif
