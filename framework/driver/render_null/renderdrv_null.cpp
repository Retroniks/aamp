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
class FRenderDriver_Null : public FRenderDriver
{
	F_CLASS_DECLARE(FRenderDriver_Null, FRenderDriver);

public:
	virtual bool Install(int Flags, int Width, int Height, const char* pName) { return true; }
	virtual void Uninstall() { }

	virtual void LoadPrograms(const FString&) { }
	virtual void ReloadPrograms() { }

	virtual void Submit(const FRenderCommand* const* ppCommands, int nCommands, int Flags) { }
	virtual void PageFlip() { }

	virtual int GetFeature(FRenderFeature) { return 0; }
	virtual ivec2 GetBackbufferDimensions() const { return ivec2(1280, 720); }
	virtual FRenderDeviceVendor GetVendor() const { return F_RENDER_VENDOR_UNKNOWN; };
	virtual const FRenderDriverStats& GetInfo() const { static FRenderDriverStats Stat; return Stat; }
};

F_CLASS_REGISTER_EX(FRenderDriver_Null, "NullRenderDrv");
