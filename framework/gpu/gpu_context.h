// ----------------------------------------------------------------
// File: gpu_context.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/math/vec2.h>
#include <framework/base/container/staticstring.h>
#include <framework/app/window.h>
#include <framework/driver/devicedriver.h>
#include "gpu_types.h"

class FString;
class FGpuCommand;
class FGpuResource;

// ----------------------------------------------------------------
// Class:		FGpuCommandBufferDesc
// Description: N/A
// ----------------------------------------------------------------
class FGpuCommandBufferDesc
{
public:
	FGpuCommandBufferDesc() : m_ppCommands(nullptr), m_nCommands(0), m_Flags(0) { }
	FGpuCommandBufferDesc(const FGpuCommand* const* ppCommands, int nCommands, int Flags) : m_ppCommands(ppCommands), m_nCommands(nCommands), m_Flags(Flags) { }

	const FGpuCommand* const* m_ppCommands;
	int m_nCommands;
	int m_Flags;
};

// ----------------------------------------------------------------
// Class:		FGpuContextStats
// Description: N/A
// ----------------------------------------------------------------
class FGpuContextStats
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
// Class:		FGpuContext
// Description: GPU device abstraction layer
// ----------------------------------------------------------------
class FGpuContext : public FDeviceDriver
{
	F_CLASS_DECLARE(FGpuContext, FDeviceDriver);

public:
	// Create context and optionally share resources with the active context
	virtual bool Create(FWindow*, const FWindowGpuContextInfo&) pure;
	// Destroy context
	virtual void Destroy() pure;

	// Makes the context active for the the calling thread
	virtual void Activate() pure;
	// Clears the active context for the the calling thread
	virtual void Deactivate() pure;

	// Dispatch command buffer
	virtual void Dispatch(const FGpuCommandBufferDesc&) pure;

	// Loads all programs from the specified path
	virtual void LoadPrograms(const FString& Path) pure;
	// Reloads all loaded programs
	virtual void ReloadPrograms() pure;

	// Called when the window that owns this context is resized
	virtual void OnWindowResize(FWindow*) pure;

	// Returns the value of the specified capability
	virtual int GetCapability(FGpuCapability) pure;
	// Returns the dimensions of the backbuffer
	virtual ivec2 GetBackbufferSize() const pure;
	// Returns the backend vendor
	virtual FGpuVendor GetVendor() const pure;
	// Returns the number of draw calls since the last page flip
	virtual const FGpuContextStats& GetInfo() const pure;
};
