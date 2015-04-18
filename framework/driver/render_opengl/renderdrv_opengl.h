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
class FRenderDriver_OpenGL : public FRenderDriver
{
	F_CLASS_DECLARE(FRenderDriver_OpenGL, FRenderDriver);

public:
	FRenderDriver_OpenGL();
	~FRenderDriver_OpenGL();

	virtual bool Install(int Width, int Height, int Flags, const char* pName);
	virtual void Uninstall();

	virtual void LoadPrograms(const FString& Path);
	virtual void ReloadPrograms();

	virtual void Submit(const FRenderCommand* const* ppCommands, int nCommands, int Flags);
	virtual void PageFlip();

	virtual int GetFeature(FRenderFeature);
	virtual ivec2 GetBackbufferDimensions() const { return ivec2(m_BackbufferWidth, m_BackbufferHeight); }
	virtual FRenderDeviceVendor GetVendor() const { return m_Vendor; };
	virtual const FRenderDriverStats& GetInfo() const { return m_Stat; }

	void SetViewport(const ivec2& Position, const ivec2& Dimensions, bool bOriginTopLeft);

	void Command_Clear(int ClearFlags);
	void Command_SetRenderTarget(FRenderCommand_Target*);
	void Command_RenderGeometry(const FRenderGeometry*, const FRenderAttrib*);

	void OnContextResize(const ivec2& Size);
	void OnContextDestroy();

	void AddToDeleteQueue(FRenderBackendResource*);
	void ProcessDeleteQueue();

	static int TranslateUsage(FRenderUsage);
	static int TranslateDataType(FRenderDataType);
	static int TranslateClearFlags(int);
	static int TranslateStencilOp(FRenderStencilOp);
	static int TranslateStencilTest(FRenderTest);
	static int TranslateTextureFormat(FRenderTextureFormat);
	static int TranslateTextureClamp(FRenderTextureClamp);
	static int TranslateTextureType(FRenderTextureType);
	static int TranslatePrimitive(FRenderPrimitive);
	static int TranslateBufferType(FRenderBufferType);

	static FRenderDriver_OpenGL* ms_pInstance;

private:
	void ReplicateAttrib(const FRenderGeometry*, const FRenderAttrib*, bool bForce = false);

	void RefreshBuffer(FRenderBuffer*);
	void RefreshTexture(FTexture*);
	void RefreshRenderTarget(FRenderTarget*);

protected:
	FArray<FRenderBackendResource*> m_DeleteQueue;

	FShaderContext_OpenGL m_ShaderContext;
	FShaderContext_OpenGL::LShader* m_pLastShader;

	FRenderDeviceVendor m_Vendor;
	FRenderDriverStats m_Stat;
	FRenderAttrib m_CachedState;
	FRenderTarget* m_pRenderTarget;

	GLint m_UniformBufferAlignment;

	ivec2 m_ViewportPos;
	ivec2 m_ViewportDim;

	int32 m_BackbufferWidth;
	int32 m_BackbufferHeight;
	int32 m_RenderTargetHeight;

	bool m_bDebugContext;
};
