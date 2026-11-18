// ----------------------------------------------------------------
// File: gpu_opengl_context.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <atomic>
#include <framework/base/types/sharedptr.h>
#include <framework/graphics/gpu/gpu_context.h>
#include <framework/graphics/gpu/gpu_command.h>
#include <framework/graphics/gpu/gpu_attribute.h>
#include <framework/graphics/gpu/gpu_pipelinerecord.h>
#include "gpu_opengl_shaderregistry.h"

class FGpuBuffer;
class FGpuBaseAttrib;
class FGpuSampler;
class FGpuTexture;
class FGpuGeometry;
class FGpuFramebuffer;
class FGpuBuffer_OpenGL;
class FGpuSampler_OpenGL;
class FGpuTexture_OpenGL;
struct FGpuBufferDesc;
struct FGpuSamplerDesc;
struct FGpuTextureDesc;

// ----------------------------------------------------------------
// Class:		FGpuContext_OpenGL
// Description:	OpenGL implementation
// ----------------------------------------------------------------
class FGpuContext_OpenGL : public FGpuContext
{
	F_CLASS_DECLARE(FGpuContext_OpenGL, FGpuContext);

	struct LConstantScratch
	{
		FGpuBuffer_OpenGL* m_pBuffer = nullptr;
		size_t m_Offset = 0;
		int m_Alignment = 256;
	};

	struct LPendingSync
	{
		GLsync m_Sync;
		uint64 m_SubmitId;
	};

public:
	FGpuContext_OpenGL();
	~FGpuContext_OpenGL();

	virtual bool Create(FWindow*, const FGpuContextDesc&) override;
	virtual void Destroy() override;
	virtual void PageFlip() pure;

	virtual void StageShaderBinary(FGpuShaderBinary&& Binary) override final;
	virtual void CommitShaderBinaries() override final;

	virtual void StartPipelineRecord() override final { }
	virtual FGpuPipelineRecord StopPipelineRecord() override final { return FGpuPipelineRecord(this); }
	virtual void ReplayPipelines(const FGpuPipelineRecord&) override final { }

	virtual void Dispatch(FGpuCommandBufferDesc&) override final;
	virtual FGpuFence* DispatchAndFence(FGpuCommandBufferDesc&) override final;
	virtual void WaitForGpuIdle() override final;

	virtual FGpuBuffer* CreateBuffer(const FGpuBufferDesc&) override final;
	virtual FGpuTransferBuffer* CreateTransferBuffer(const FGpuTransferBufferDesc&) override final;
	virtual FGpuTexture* CreateTexture(const FGpuTextureDesc&) override final;
	virtual FGpuSampler* CreateSampler(const FGpuSamplerDesc&) override final;

	virtual void Delete(FGpuResource* pResource) override;

	virtual const FGpuInfo& GetInfo() const override final { return m_Info; }
	virtual const FGpuCapabilities& GetCapabilities() const override final { return m_Capabilities; }
	virtual const FGpuTransforms& GetTransforms() const override final { return m_Transforms; }
	virtual const FGpuContextStats& GetStatistics() const override final { return m_Stat; }
	virtual uint64 GetLastSubmittedId() const override final { return m_LastSubmittedId.load(std::memory_order_acquire); }
	virtual uint64 GetLastCompletedId() const override final { return m_LastCompletedId; }

protected:
	virtual void ApplySwapInterval(FGpuSwapInterval) pure;

private:
	void ApplySwapchainDesc(const FGpuSwapchainDesc&);
	void DetectVendor();
	void Clear(int ClearFlags);
	void SetViewport(const ivec2& Position, const ivec2& Dimensions);
	void SetFramebuffer(FGpuFramebuffer* pFramebuffer, int ColorAttachmentMipLevel, int ColorAttachmentLayer);
	void ApplyAttrib(const FGpuGeometry*, const FGpuGraphicsAttrib*, bool bForce);
	void RenderGeometry(const FGpuCommand_Geometry*);
	void RealizeTexture(FGpuTexture_OpenGL*);
	void RealizeFramebuffer(FGpuFramebuffer*);
	void PollCompletedSyncs();
	void FlushDeleteQueue();
	FGpuSampler_OpenGL* GetResolvedSampler(const FGpuBaseAttrib* pAttrib, int iBinding);

protected:
	FGpuInfo m_Info;
	FGpuCapabilities m_Capabilities;
	FGpuTransforms m_Transforms;
	FGpuContextStats m_Stat;
	FGpuGraphicsAttrib m_CachedState;
	FGpuFramebuffer* m_pFramebuffer = nullptr;
	FGpuSwapchainDesc m_SwapchainDesc;

	FSharedPtr<FGpuShaderRegistry_OpenGL> m_ShaderRegistry;
	FArray<LPendingSync> m_PendingSyncs;
	LConstantScratch m_ConstantScratch;
	std::atomic<uint64> m_LastSubmittedId = 0;
	uint64 m_LastCompletedId = 0;
	GLuint m_hLastProgram = 0;

	ivec2 m_ViewportPos;
	ivec2 m_ViewportDim;

	int m_FramebufferHeight = 0;
	int m_ScissorFlipY = 0; // Row the applied scissor rect was flipped against
	int m_BeginRenderCount = 0;
	int m_OpenGLVersion = 0; // 330 = OpenGL 3.3, 460 = OpenGL 4.6
	int m_DispatchDepth = 0;
};
