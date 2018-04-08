// ----------------------------------------------------------------
// File: gpu_opengl.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/graphics/gpu/gpu_context.h>
#include <framework/graphics/gpu/gpu_buffer.h>
#include <framework/graphics/gpu/gpu_framebuffer.h>
#include <framework/graphics/gpu/gpu_command.h>
#include <framework/graphics/gpu/gpu_texture.h>
#include <framework/graphics/gpu/gpu_geometry.h>
#include <framework/graphics/gpu/gpu_resource.h>
#include <framework/graphics/gpu/gpu_attribute.h>
#include "gpu_opengl_programcontext.h"

// ----------------------------------------------------------------
// Class:		FGpuContext_OpenGL
// Description: OpenGL implementation
// ----------------------------------------------------------------
class FGpuContext_OpenGL : public FGpuContext
{
	F_CLASS_DECLARE(FGpuContext_OpenGL, FGpuContext);

public:
	FGpuContext_OpenGL();
	~FGpuContext_OpenGL();

	virtual bool Create(FWindow*, const FWindowGpuContextInfo&) override;
	virtual void Destroy() override;

	virtual void Dispatch(const FGpuCommandBufferDesc&) override;
	virtual void PageFlip();

	virtual void LoadPrograms(const FString& Path) override;
	virtual void ReloadPrograms() override;

	virtual void OnWindowResize(FWindow*) override;

	virtual int GetCapability(FGpuCapability) override;
	virtual ivec2 GetBackbufferSize() const override { return ivec2(m_BackbufferWidth, m_BackbufferHeight); }
	virtual FGpuVendor GetVendor() const override { return m_Vendor; };
	virtual const FGpuContextStats& GetInfo() const override { return m_Stat; }

	void SetViewport(const ivec2& Position, const ivec2& Dimensions, bool bOriginTopLeft);

	void Clear(int ClearFlags);
	void SetFramebuffer(const FGpuCommand_Framebuffer*);
	void RenderGeometry(const FGpuGeometry*, const FGpuAttrib*);

	static int TranslateUsage(FGpuUsage);
	static int TranslateDataType(FGpuDataType);
	static int TranslateClearFlags(int);
	static int TranslateStencilOp(FGpuStencilOperation);
	static int TranslateStencilTest(FGpuTest);
	static int TranslateTextureFormat(FGpuTextureFormat);
	static int TranslateTextureClamp(FGpuTextureWrap);
	static int TranslateTextureType(FGpuTextureType);
	static int TranslatePrimitive(FGpuPrimitive);
	static int TranslateBufferType(FGpuBufferType);

private:
	void ReplicateAttrib(const FGpuGeometry*, const FGpuAttrib*, bool bForce = false);

	void UpdateBuffer(FGpuBuffer*);
	void UpdateTexture(FGpuTexture*);
	void UpdateFramebuffer(FGpuFramebuffer*);

protected:
	FGpuProgramContext_OpenGL m_ProgramContext;
	FGpuProgram_OpenGL* m_pLastProgram;

	FGpuVendor m_Vendor;
	FGpuContextStats m_Stat;
	FGpuAttrib m_CachedState;
	FGpuFramebuffer* m_pFramebuffer;

	GLint m_UniformBufferAlignment;

	ivec2 m_ViewportPos;
	ivec2 m_ViewportDim;

	int32 m_BackbufferWidth;
	int32 m_BackbufferHeight;
	int32 m_FramebufferHeight;

	bool m_bDebugContext;

	FStaticString m_ShadingLanguageVersion;
	uint8 m_Version;
};
