// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: renderdriver_null.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/render/renderdriver.h>

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FRenderDriver_NULL
// Description: OpenGL implementation
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FRenderDriver_NULL : public FRenderDriver
{
	F_CLASS_DECLARE(FRenderDriver_NULL, FRenderDriver);

public:
	virtual bool Open(int Flags, int Width, int Height, const char* pName) { return true; }
	virtual void Close() { }
	virtual void Wait() { }
	virtual void PageFlip() { }

	virtual void LoadShaders(const FString&) { }
	virtual void ReloadShaders() { }

	virtual void SetViewport(const ivec2&, const ivec2&) { }
	virtual void SetRenderTarget(FRenderTarget*) { }
	virtual void SetBackbuffer() { }
	virtual void SetColorClear(const vec4&) { }
	virtual void SetStencilClear(int Value) { }

	virtual void Clear(int ClearFlags) { }
	virtual void Render(const FRenderGeometry*, const FRenderAttrib*) { }
	virtual void GenerateMips(FTexture*) { }

	virtual bool IsResponding() const { return true; }
	virtual int GetCapability(ERenderDeviceCaps) { return 0; }
	virtual ivec2 GetBackbufferDimensions() const { return ivec2(800, 600); }
	virtual ERenderDeviceVendor GetVendor() const { return RD_VENDOR_UNKNOWN; };
	virtual const FRenderDeviceStat& GetInfo() const { static FRenderDeviceStat Stat; return Stat; }
};

F_CLASS_REGISTER_EX(FRenderDriver_NULL, "Driver.NullRender");
