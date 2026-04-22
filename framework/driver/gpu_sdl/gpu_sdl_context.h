// ----------------------------------------------------------------
// File: gpu_sdl_context.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <SDL3/SDL.h>
#include <framework/base/container/array.h>
#include <framework/base/container/flatmap.h>
#include <framework/graphics/gpu/gpu_buffer.h>
#include <framework/graphics/gpu/gpu_command.h>
#include <framework/graphics/gpu/gpu_context.h>
#include <framework/graphics/gpu/gpu_texture.h>
#include <framework/graphics/gpu/gpu_resource.h>
#include <framework/graphics/gpu/gpu_resource_delete_queue.h>
#include "gpu_sdl_pipeline.h"
#include "gpu_sdl_transfer.h"

class FGpuTexture_SDL;
class FGpuBuffer_SDL;
class FGpuTransferBuffer_SDL;
class FGpuSampler_SDL;
class FGpuFramebuffer;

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
		uint64 m_SubmitID;
	};

public:
	FGpuContext_SDL();
	~FGpuContext_SDL();

	virtual bool Create(FWindow*, const FWindowGpuContextInfo&) override final;
	virtual void Destroy() override;
	virtual void Activate() override final {}
	virtual void Deactivate() override final {}

	virtual bool LoadShaders(const FArray<FGpuShaderBinary>&) override final;

	virtual void StartPipelineRecord() override;
	virtual FArray<FGpuPipelineDesc> StopPipelineRecord() override;
	virtual void BuildPipelines(const FArray<FGpuPipelineDesc>& Pipelines) override;

	virtual void Dispatch(FGpuCommandBufferDesc&) override final;
	virtual FGpuFence* DispatchAndFence(FGpuCommandBufferDesc&) override final;
	virtual void WaitForGPUIdle() override final;

	virtual FGpuBuffer* CreateBuffer(const FGpuBufferDesc&) override final;
	virtual FGpuTransferBuffer* CreateTransferBuffer(const FGpuTransferBufferDesc&) override final;
	virtual FGpuTexture* CreateTexture(const FGpuTextureDesc&) override final;
	virtual FGpuSampler* CreateSampler(const FGpuSamplerDesc&) override final;

	virtual void Delete(FGpuResource* pResource) override;

	virtual void SetSwapInterval(FGpuSwapInterval Interval) override;

	virtual ivec2 GetBackbufferSize() const override final { return m_BackbufferSize; }
	virtual FGpuVendor GetVendor() const override final { return m_Vendor; }
	virtual const FGpuCapabilities& GetCapabilities() const override final { return m_Capabilities; }
	virtual const FGpuContextStats& GetStatistics() const override final { static FGpuContextStats Stat{}; return Stat; }
	virtual uint64 GetLastSubmittedID() const override final { return m_LastSubmittedID; }
	virtual uint64 GetLastCompletedID() const override final { return m_LastCompletedID; }

	virtual void OnWindowResize(FWindow*) override final;

	SDL_Window* GetSDLWindow() const { return m_pSDLWindow; }
	SDL_GPUDevice* GetSDLDevice() const { return m_pSDLDevice; }

private:
	void DetectVendor();
	void RenderGeometry(SDL_GPURenderPass*, SDL_GPUCommandBuffer*, const FGpuCommand_Geometry*);
	void PollCompletedSubmissions();

private:
	FString m_DriverName;

	SDL_Window* m_pSDLWindow = nullptr;
	SDL_GPUDevice* m_pSDLDevice = nullptr;

	FGpuVendor m_Vendor = F_GPU_VENDOR_UNKNOWN;
	FGpuCapabilities m_Capabilities;
	FUniquePtr<FGpuShaderRegistry_SDL> m_ShaderRegistry;
	FGpuPipelineCache_SDL m_PipelineCache;
	FGpuComputePipelineCache_SDL m_ComputePipelineCache;
	FGpuResourceDeleteQueue m_DeleteQueue;
	FArray<LPendingSubmission> m_PendingSubmissions;

	SDL_GPUTextureFormat m_ActiveColorFormat = SDL_GPU_TEXTUREFORMAT_INVALID;
	SDL_GPUTextureFormat m_ActiveDepthFormat = SDL_GPU_TEXTUREFORMAT_INVALID;

	ivec2 m_BackbufferSize = { 0, 0 };
	int m_BeginRenderCount = 0;
	int m_DispatchDepth = 0;

	uint64 m_LastSubmittedID = 0;
	uint64 m_LastCompletedID = 0;

	bool m_bRecording = false;
	FFlatMap<FGpuPipelineKey, FGpuPipelineDesc> m_RecordedPipelines;
};
