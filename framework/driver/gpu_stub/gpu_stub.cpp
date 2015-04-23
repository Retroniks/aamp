// ----------------------------------------------------------------
// File: gpu_stub.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/gpu/gpu_context.h>

// ----------------------------------------------------------------
// Class:		FGpuContext_Stub
// Description: Dummy implementation
// ----------------------------------------------------------------
class FGpuContext_Stub : public FGpuContext
{
	F_CLASS_DECLARE(FGpuContext_Stub, FGpuContext);

public:
	virtual bool Create(FWindow*, bool bShared) override { return true; }
	virtual void Destroy() override { }

	virtual void Activate() override { }
	virtual void Deactivate() override { }

	virtual void LoadPrograms(const FString&) override { }
	virtual void ReloadPrograms() override { }

	virtual void Submit(const FGpuCommand* const* ppCommands, int nCommands, int Flags) override { }
	virtual void PageFlip() override { }

	virtual void OnWindowResize(FWindow*) override { }

	virtual int GetFeature(FGpuFeature) override { return 0; }
	virtual ivec2 GetBackbufferDimensions() const override { return ivec2(1280, 720); }
	virtual FGpuVendor GetVendor() const override { return F_GPU_VENDOR_UNKNOWN; };
	virtual const FGpuContextStats& GetInfo() const override { static FGpuContextStats Stat; return Stat; }
};

F_CLASS_REGISTER_EX(FGpuContext_Stub, "NullRenderDrv");
