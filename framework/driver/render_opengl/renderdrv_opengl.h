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
class FRenderDriver_OpenGL : public FGPUDriver
{
	F_CLASS_DECLARE(FRenderDriver_OpenGL, FGPUDriver);

public:
	FRenderDriver_OpenGL();
	~FRenderDriver_OpenGL();

	virtual bool Install(int Width, int Height, int Flags, const char* pName);
	virtual void Uninstall();

	virtual void LoadPrograms(const FString& Path);
	virtual void ReloadPrograms();

	virtual void Submit(const FGPUCommand* const* ppCommands, int nCommands, int Flags);
	virtual void PageFlip();

	virtual int GetFeature(FGPUFeature);
	virtual ivec2 GetBackbufferDimensions() const { return ivec2(m_BackbufferWidth, m_BackbufferHeight); }
	virtual FGPUVendor GetVendor() const { return m_Vendor; };
	virtual const FGPUDriverStats& GetInfo() const { return m_Stat; }

	void SetViewport(const ivec2& Position, const ivec2& Dimensions, bool bOriginTopLeft);

	void Command_Clear(int ClearFlags);
	void Command_SetRenderTarget(FRenderCommand_Target*);
	void Command_RenderGeometry(const FGPUGeometry*, const FGPUAttrib*);

	void OnContextResize(const ivec2& Size);
	void OnContextDestroy();

	void AddToDeleteQueue(FGPUResource*);
	void ProcessDeleteQueue();

	static int TranslateUsage(FGPUUsage);
	static int TranslateDataType(FGPUDataType);
	static int TranslateClearFlags(int);
	static int TranslateStencilOp(FGPUStencilOperation);
	static int TranslateStencilTest(FRenderTest);
	static int TranslateTextureFormat(FGPUTextureFormat);
	static int TranslateTextureClamp(FGPUTextureWrap);
	static int TranslateTextureType(FGPUTextureType);
	static int TranslatePrimitive(FGPUPrimitive);
	static int TranslateBufferType(FGPUBufferType);

	static FRenderDriver_OpenGL* ms_pInstance;

private:
	void ReplicateAttrib(const FGPUGeometry*, const FGPUAttrib*, bool bForce = false);

	void RefreshBuffer(FGPUBuffer*);
	void RefreshTexture(FGPUTexture*);
	void RefreshRenderTarget(FGPUTarget*);

protected:
	FArray<FGPUResource*> m_DeleteQueue;

	FShaderContext_OpenGL m_ShaderContext;
	FShaderContext_OpenGL::LShader* m_pLastShader;

	FGPUVendor m_Vendor;
	FGPUDriverStats m_Stat;
	FGPUAttrib m_CachedState;
	FGPUTarget* m_pRenderTarget;

	GLint m_UniformBufferAlignment;

	ivec2 m_ViewportPos;
	ivec2 m_ViewportDim;

	int32 m_BackbufferWidth;
	int32 m_BackbufferHeight;
	int32 m_RenderTargetHeight;

	bool m_bDebugContext;
};
