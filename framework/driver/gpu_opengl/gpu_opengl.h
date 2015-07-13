// ----------------------------------------------------------------
// File: gpu_opengl.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/gpu/gpu_context.h>
#include <framework/gpu/gpu_buffer.h>
#include <framework/gpu/gpu_framebuffer.h>
#include <framework/gpu/gpu_command.h>
#include <framework/gpu/gpu_texture.h>
#include <framework/gpu/gpu_geometry.h>
#include <framework/gpu/gpu_resource.h>
#include <framework/gpu/gpu_attribute.h>
#include "gpu_opengl_shadercontext.h"

// ----------------------------------------------------------------
// Class:		FGpuContext_OpenGL
// Description: OpenGL implementation
// ----------------------------------------------------------------
class FGpuContext_OpenGL : public FGpuContext
{
	F_CLASS_DECLARE(FGpuContext_OpenGL, FGpuContext);

	struct LPendingDelete
	{
		FGpuResource* m_pResource;
		int m_nKeepAliveFrames;
	};

public:
	FGpuContext_OpenGL();
	~FGpuContext_OpenGL();

	virtual bool Create(FWindow*, bool bShared) override;
	virtual void Destroy() override;

	virtual void Submit(const FGpuCommandBufferDesc&) override;
	virtual void PageFlip();

	virtual void LoadPrograms(const FString& Path) override;
	virtual void ReloadPrograms() override;

	virtual void OnWindowResize(FWindow*) override;

	virtual int GetFeature(FGpuFeature) override;
	virtual ivec2 GetBackbufferDimensions() const override { return ivec2(m_BackbufferWidth, m_BackbufferHeight); }
	virtual FGpuVendor GetVendor() const override { return m_Vendor; };
	virtual const FGpuContextStats& GetInfo() const override { return m_Stat; }

	void SetViewport(const ivec2& Position, const ivec2& Dimensions, bool bOriginTopLeft);

	void Clear(int ClearFlags);
	void SetFramebuffer(FGpuCommand_SetFramebuffer*);
	void RenderGeometry(const FGpuGeometry*, const FGpuAttrib*);

	void AddToDeleteQueue(FGpuResource*);
	void ProcessDeleteQueue();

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

	void RefreshBuffer(FGpuBuffer*);
	void RefreshTexture(FGpuTexture*);
	void RefreshFramebuffer(FGpuFramebuffer*);

protected:
	FMutex m_DeleteQueueMutex;
	FArrayPOD<LPendingDelete> m_DeleteQueue;

	FShaderContext_OpenGL m_ShaderContext;
	FShaderContext_OpenGL::LShader* m_pLastShader;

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
};
