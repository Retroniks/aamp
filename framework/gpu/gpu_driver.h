// ----------------------------------------------------------------
// File: gpu_driver.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/math/vec2.h>
#include <framework/driver/devicedriver.h>
#include "gpu_types.h"

class FString;
class FGpuCommand;

// ----------------------------------------------------------------
// Class:		FGpuDriverStats
// Description: N/A
// ----------------------------------------------------------------
class FGpuDriverStats
{
public:
	void Reset()
	{
		m_nGeometryCommands = 0;
		m_nTriangles = 0;
	}

	// Number of draw calls
	int32 m_nGeometryCommands;
	// Number of triangles
	int32 m_nTriangles;
};

// ----------------------------------------------------------------
// Class:		FGpuDriver
// Description: Render device abstraction layer
// ----------------------------------------------------------------
class FGpuDriver : public FDeviceDriver
{
	F_CLASS_DECLARE(FGpuDriver, FDeviceDriver);

public:
	// Install driver
	virtual bool Install(int Width, int Height, int Flags, const char* pName) pure;
	// Uninstall driver
	virtual void Uninstall() pure;

	// Loads all programs from the specified path
	virtual void LoadPrograms(const FString& Path) pure;
	// Reloads all loaded programs
	virtual void ReloadPrograms() pure;

	// Submit command buffer
	virtual void Submit(const FGpuCommand* const* ppCommands, int nCommands, int Flags) pure;
	// Page flip at end of frame
	virtual void PageFlip() pure;

	// Returns the value of the specified feature
	virtual int GetFeature(FGpuFeature) pure;
	// Returns the dimensions of the backbuffer
	virtual ivec2 GetBackbufferDimensions() const pure;
	// Returns the backend vendor
	virtual FGpuVendor GetVendor() const pure;
	// Returns the number of draw calls since the last page flip
	virtual const FGpuDriverStats& GetInfo() const pure;
};
