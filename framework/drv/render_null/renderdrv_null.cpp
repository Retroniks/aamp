// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: renderdrv_null.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/render/renderdrv.h>

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FRenderDriver_Null
// Description: Dummy implementation
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FRenderDriver_Null : public FRenderDriver
{
	F_CLASS_DECLARE(FRenderDriver_Null, FRenderDriver);

public:
	virtual bool Install(int Flags, int Width, int Height, const char* pName) { return true; }
	virtual void Uninstall() { }

	virtual void LoadPrograms(const FString&) { }
	virtual void ReloadPrograms() { }

	virtual void SetViewport(const ivec2&, const ivec2&) { }
	virtual void SetRenderTarget(FRenderTarget*, FRenderTargetInfo*) { }
	virtual void SetBackbuffer() { }
	virtual void SetColorClear(const vec4&) { }
	virtual void SetStencilClear(int Value) { }

	virtual void Clear(int ClearFlags) { }
	virtual void Render(const FRenderGeometry*, const FRenderAttrib*) { }
	virtual void GenerateMips(FTexture*) { }

	virtual void Submit(const FRenderCommand* const* ppCommands, int nCommands, int Flags) { }
	virtual void PageFlip() { }

	virtual bool IsResponding() const { return true; }
	virtual int GetFeature(FRenderFeature) { return 0; }
	virtual ivec2 GetBackbufferDimensions() const { return ivec2(1280, 720); }
	virtual FRenderDeviceVendor GetVendor() const { return F_RENDER_VENDOR_UNKNOWN; };
	virtual const FRenderDriverStats& GetInfo() const { static FRenderDriverStats Stat; return Stat; }
};

F_CLASS_REGISTER_EX(FRenderDriver_Null, "NullRenderDrv");
