// ----------------------------------------------------------------
// File: audiodrv.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/driver/devicedriver.h>

class FMixer;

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
	// Install driver
	virtual bool Install(FAudioFormat Format, int SuggestedLatency = 0) pure;
	// Uninstall driver
	virtual void Uninstall() pure;
	// Returns the mixer
	virtual FMixer& GetMixer() pure;
	// Returns info struct
	virtual FAudioDriverInfo GetInfo() const pure;
};
