// ----------------------------------------------------------------
// File: drv.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/class.h>
#include <framework/base/system/sys.h>

// ----------------------------------------------------------------
// Class:		FDeviceDriver
// Description: The base class of all device drivers
// ----------------------------------------------------------------
class FDeviceDriver : public FSubsystem
{
	F_CLASS_DECLARE(FDeviceDriver, FSubsystem);

public:
	// System message
	virtual void OnSystemMessage(const FSystemMessage&) { }
};
