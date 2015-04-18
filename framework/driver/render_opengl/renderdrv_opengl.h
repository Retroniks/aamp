// ----------------------------------------------------------------
// File: renderdrv_opengl.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/gpu/gpu_driver.h>
#include <framework/gpu/gpu_buffer.h>
#include <framework/gpu/gpu_target.h>
#include <framework/gpu/gpu_command.h>
#include <framework/gpu/gpu_texture.h>
#include <framework/gpu/gpu_geometry.h>
#include <framework/gpu/gpu_resource.h>
#include <framework/gpu/gpu_attribute.h>
#include "renderdrv_opengl_shadercontext.h"

// ----------------------------------------------------------------
// Class:		FRenderDriver_OpenGL
// Description: OpenGL implementation
// ----------------------------------------------------------------
class FRenderDriver_OpenGL : public FGpuDriver
{
	F_CLASS_DECLARE(FRenderDriver_OpenGL, FGpuDriver);

public:
	FRenderDriver_OpenGL();
	~FRenderDriver_OpenGL();

	virtual bool Install(int Width, int Height, int Flags, const char* pName);
	virtual void Uninstall();

	virtual void LoadPrograms(const FString& Path);
	virtual void ReloadPrograms();

	virtual void Submit(const FGpuCommand* const* ppCommands, int nCommands, int Flags);
	virtual void PageFlip();

	virtual int GetFeature(FGpuFeature);
	virtual ivec2 GetBackbufferDimensions() const { return ivec2(m_BackbufferWidth, m_BackbufferHeight); }
	virtual FGpuVendor GetVendor() const { return m_Vendor; };
	virtual const FGpuDriverStats& GetInfo() const { return m_Stat; }

	void SetViewport(const ivec2& Position, const ivec2& Dimensions, bool bOriginTopLeft);

	void Command_Clear(int ClearFlags);
	void Command_SetRenderTarget(FRenderCommand_Target*);
	void Command_RenderGeometry(const FGpuGeometry*, const FGpuAttrib*);

	void OnContextResize(const ivec2& Size);
	void OnContextDestroy();

	void AddToDeleteQueue(FGpuResource*);
	void ProcessDeleteQueue();

	static int TranslateUsage(FGpuUsage);
	static int TranslateDataType(FGpuDataType);
	static int TranslateClearFlags(int);
	static int TranslateStencilOp(FGpuStencilOperation);
	static int TranslateStencilTest(FRenderTest);
	static int TranslateTextureFormat(FGpuTextureFormat);
	static int TranslateTextureClamp(FGpuTextureWrap);
	static int TranslateTextureType(FGpuTextureType);
	static int TranslatePrimitive(FGpuPrimitive);
	static int TranslateBufferType(FGpuBufferType);

	static FRenderDriver_OpenGL* ms_pInstance;

private:
	void ReplicateAttrib(const FGpuGeometry*, const FGpuAttrib*, bool bForce = false);

	void RefreshBuffer(FGpuBuffer*);
	void RefreshTexture(FGpuTexture*);
	void RefreshRenderTarget(FGpuTarget*);

protected:
	FArray<FGpuResource*> m_DeleteQueue;

	FShaderContext_OpenGL m_ShaderContext;
	FShaderContext_OpenGL::LShader* m_pLastShader;

	FGpuVendor m_Vendor;
	FGpuDriverStats m_Stat;
	FGpuAttrib m_CachedState;
	FGpuTarget* m_pRenderTarget;

	GLint m_UniformBufferAlignment;

	ivec2 m_ViewportPos;
	ivec2 m_ViewportDim;

	int32 m_BackbufferWidth;
	int32 m_BackbufferHeight;
	int32 m_RenderTargetHeight;

	bool m_bDebugContext;
};
