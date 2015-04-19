// ----------------------------------------------------------------
// File: gpu_stub.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/gpu/gpu_driver.h>

// ----------------------------------------------------------------
// Class:		FRenderDriver_Null
// Description: Dummy implementation
// ----------------------------------------------------------------
class FRenderDriver_Null : public FGpuDriver
{
	F_CLASS_DECLARE(FRenderDriver_Null, FGpuDriver);

public:
	virtual bool Install(int Flags, int Width, int Height, const char* pName) { return true; }
	virtual void Uninstall() { }

	virtual FGpuContext* CreateWindow(const FGpuCreateWindowParams&) { return nullptr; }

	virtual void LoadPrograms(const FString&) { }
	virtual void ReloadPrograms() { }

	virtual void Submit(const FGpuCommand* const* ppCommands, int nCommands, int Flags) { }
	virtual void PageFlip() { }

	virtual int GetFeature(FGpuFeature) { return 0; }
	virtual ivec2 GetBackbufferDimensions() const { return ivec2(1280, 720); }
	virtual FGpuVendor GetVendor() const { return F_GPU_VENDOR_UNKNOWN; };
	virtual const FGpuDriverStats& GetInfo() const { static FGpuDriverStats Stat; return Stat; }
};

F_CLASS_REGISTER_EX(FRenderDriver_Null, "NullRenderDrv");
