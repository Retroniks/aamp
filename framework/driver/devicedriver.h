// ----------------------------------------------------------------
// File: devicedriver.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/system/subsystem.h>

// ----------------------------------------------------------------
// Class:		FDeviceDriver
// Description: The base class of all device drivers
// ----------------------------------------------------------------
class FDeviceDriver : public FSubsystem
{
	F_CLASS_DECLARE(FDeviceDriver, FSubsystem);

public:
	// System message
	virtual void OnSystemMessage(const FSystemMessage&) override { }
};
