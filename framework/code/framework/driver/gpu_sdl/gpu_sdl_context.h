// ----------------------------------------------------------------
// File: gpu_sdl_context.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <atomic>
#include <SDL3/SDL.h>
#include <framework/base/container/array.h>
#include <framework/base/container/flatmap.h>
#include <framework/graphics/gpu/gpu_command.h>
#include <framework/graphics/gpu/gpu_context.h>
#include "gpu_sdl_pipeline.h"

class FGpuBuffer;
class FGpuBaseAttrib;
class FGpuSampler;
class FGpuTexture;
class FGpuSampler_SDL;
struct FGpuBufferDesc;
struct FGpuSamplerDesc;
struct FGpuTextureDesc;

// ----------------------------------------------------------------
// Class:		FGpuContext_SDL
// Description:	SDL GPU implementation
// ----------------------------------------------------------------
class FGpuContext_SDL : public FGpuContext
{
	F_CLASS_DECLARE(FGpuContext_SDL, FGpuContext);

	struct LPendingSubmission
	{
		SDL_GPUFence* m_pFence;
		uint64 m_SubmitId;
	};

	struct LPipelineRecording
	{
		FFlatMap<FGpuPipelineKey, FGpuPipelineDesc> m_Pipelines;
		bool m_bRecording = false;
	};

public:
	FGpuContext_SDL();
	~FGpuContext_SDL();

	virtual bool Create(FWindow*, const FWindowGpuContextInfo&) override final;
	virtual void Destroy() override;
	virtual void Activate() override final {}
	virtual void Deactivate() override final {}

	virtual void StageShaderBinary(FGpuShaderBinary&& Binary) override final;
	virtual void CommitShaderBinaries() override final;

	virtual void StartPipelineRecord() override;
	virtual FGpuPipelineRecord StopPipelineRecord() override;
	virtual void ReplayPipelines(const FGpuPipelineRecord& Record) override;

	virtual void Dispatch(FGpuCommandBufferDesc&) override final;
	virtual FGpuFence* DispatchAndFence(FGpuCommandBufferDesc&) override final;
	virtual void WaitForGpuIdle() override final;

	virtual FGpuBuffer* CreateBuffer(const FGpuBufferDesc&) override final;
	virtual FGpuTransferBuffer* CreateTransferBuffer(const FGpuTransferBufferDesc&) override final;
	virtual FGpuTexture* CreateTexture(const FGpuTextureDesc&) override final;
	virtual FGpuSampler* CreateSampler(const FGpuSamplerDesc&) override final;

	virtual void Delete(FGpuResource* pResource) override;

	virtual void SetSwapInterval(FGpuSwapInterval Interval) override;
	virtual FGpuSwapInterval GetSwapInterval() const override final { return m_SwapInterval; }

	virtual ivec2 GetBackbufferSize() const override final { return m_BackbufferSize; }
	virtual const FGpuInfo& GetInfo() const override final { return m_Info; }
	virtual const FGpuCapabilities& GetCapabilities() const override final { return m_Capabilities; }
	virtual const FGpuTransforms& GetTransforms() const override final { return m_Transforms; }
	virtual const FGpuContextStats& GetStatistics() const override final { static FGpuContextStats Stat{}; return Stat; }
	virtual uint64 GetLastSubmittedId() const override final { return m_LastSubmittedId.load(std::memory_order_acquire); }
	virtual uint64 GetLastCompletedId() const override final { return m_LastCompletedId; }

	virtual void OnWindowResize(FWindow*) override final;

	SDL_Window* GetSDLWindow() const { return m_pSDLWindow; }
	SDL_GPUDevice* GetSDLDevice() const { return m_pSDLDevice; }

private:
	void DetectVendor();
	void DispatchCommands(SDL_GPUCommandBuffer*, SDL_GPURenderPass*&, uint64&, const FGpuCommand* const*, int);
	void RenderGeometry(SDL_GPURenderPass*, SDL_GPUCommandBuffer*, const FGpuCommand_Geometry*);
	void PollCompletedSubmissions();
	void FlushDeleteQueue();
	FGpuSampler_SDL* GetResolvedSampler(const FGpuBaseAttrib* pAttrib, int iBinding);

private:
	SDL_Window* m_pSDLWindow = nullptr;
	SDL_GPUDevice* m_pSDLDevice = nullptr;
	FGpuSwapInterval m_SwapInterval = FGpuSwapInterval::VSYNC;

	FGpuInfo m_Info;
	FGpuCapabilities m_Capabilities;
	FGpuTransforms m_Transforms;
	FUniquePtr<FGpuShaderRegistry_SDL> m_ShaderRegistry;
	FGpuPipelineCache_SDL m_PipelineCache;
	FGpuComputePipelineCache_SDL m_ComputePipelineCache;
	FArray<LPendingSubmission> m_PendingSubmissions;
	LPipelineRecording m_PipelineRecording;

	SDL_GPUTextureFormat m_aActiveColorFormats[F_GPU_MAX_COLOR_ATTACHMENTS] = {};
	SDL_GPUTextureFormat m_ActiveDepthFormat = SDL_GPU_TEXTUREFORMAT_INVALID;
	int m_nActiveColorAttachments = 0;
	int m_BeginRenderCount = 0;

	ivec2 m_BackbufferSize = { 0, 0 };

	std::atomic<uint64> m_LastSubmittedId = 0;
	uint64 m_LastCompletedId = 0;
};
