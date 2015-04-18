// ----------------------------------------------------------------
// File: renderdrv_null.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/gpu/gpu_driver.h>

// ----------------------------------------------------------------
// Class:		FRenderDriver_Null
// Description: Dummy implementation
// ----------------------------------------------------------------
class FRenderDriver_Null : public FGPUDriver
{
	F_CLASS_DECLARE(FRenderDriver_Null, FGPUDriver);

public:
	virtual bool Install(int Flags, int Width, int Height, const char* pName) { return true; }
	virtual void Uninstall() { }

	virtual void LoadPrograms(const FString&) { }
	virtual void ReloadPrograms() { }

	virtual void Submit(const FGPUCommand* const* ppCommands, int nCommands, int Flags) { }
	virtual void PageFlip() { }

	virtual int GetFeature(FGPUFeature) { return 0; }
	virtual ivec2 GetBackbufferDimensions() const { return ivec2(1280, 720); }
	virtual FGPUVendor GetVendor() const { return F_GPU_VENDOR_UNKNOWN; };
	virtual const FGPUDriverStats& GetInfo() const { static FGPUDriverStats Stat; return Stat; }
};

F_CLASS_REGISTER_EX(FRenderDriver_Null, "NullRenderDrv");
