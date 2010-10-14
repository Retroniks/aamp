// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: devicedriver.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_DEVICEDRIVER_H
#define FRAMEWORK_DEVICEDRIVER_H

#include <framework/base/class.h>

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FDeviceDriver
// Description: The base class of all device drivers
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FDeviceDriver : public FClass
{
	F_CLASS_DECLARE(FDeviceDriver, FClass);

public:
	// Returns true if the device driver is responding correctly
	virtual bool IsResponding() const pure;
};

#endif
