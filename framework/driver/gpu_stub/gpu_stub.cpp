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
	virtual bool Create(FWindow*, bool bShared) { return true; }
	virtual void Destroy() { }

	virtual void Activate() { }
	virtual void Deactivate() { }

	virtual void LoadPrograms(const FString&) { }
	virtual void ReloadPrograms() { }

	virtual void Submit(const FGpuCommand* const* ppCommands, int nCommands, int Flags) { }
	virtual void PageFlip() { }

	virtual void OnWindowResize(FWindow*) { }

	virtual int GetFeature(FGpuFeature) { return 0; }
	virtual ivec2 GetBackbufferDimensions() const { return ivec2(1280, 720); }
	virtual FGpuVendor GetVendor() const { return F_GPU_VENDOR_UNKNOWN; };
	virtual const FGpuContextStats& GetInfo() const { static FGpuContextStats Stat; return Stat; }
};

F_CLASS_REGISTER_EX(FGpuContext_Stub, "NullRenderDrv");
