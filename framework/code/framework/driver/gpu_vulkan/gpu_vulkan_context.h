// ----------------------------------------------------------------
// File: gpu_vulkan_context.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <atomic>
#include <vulkan/vulkan.h>
#include <SDL3/SDL.h>
#include <framework/base/container/array.h>
#include <framework/base/container/flatmap.h>
#include <framework/graphics/gpu/gpu_context.h>
#include <framework/graphics/gpu/gpu_command.h>
#include <framework/graphics/gpu/gpu_pipelinerecord.h>
#include "gpu_vulkan_config.h"
#include "gpu_vulkan_memory.h"
#include "gpu_vulkan_pipeline.h"
#include "gpu_vulkan_shaderregistry.h"

class FString;
class FGpuBuffer;
class FGpuBaseAttrib;
class FGpuSampler;
class FGpuTexture;
class FGpuBuffer_Vulkan;
class FGpuTexture_Vulkan;
class FGpuSampler_Vulkan;
struct FGpuBufferDesc;
struct FGpuSamplerDesc;
struct FGpuTextureDesc;

// ----------------------------------------------------------------
// Class:		FGpuContext_Vulkan
// Description:	Vulkan GPU context
// ----------------------------------------------------------------
class FGpuContext_Vulkan : public FGpuContext
{
	F_CLASS_DECLARE(FGpuContext_Vulkan, FGpuContext);

	struct LFrameData
	{
		FArray<FGpuStagingRelease_Vulkan> m_StagingReleases;
		FArray<VkDescriptorPool> m_DescriptorPools;
		VkCommandPool m_CommandPool = VK_NULL_HANDLE;
		VkCommandBuffer m_CommandBuffer = VK_NULL_HANDLE;
		VkSemaphore m_ImageAvailable = VK_NULL_HANDLE;
		VkBuffer m_UniformBuffer = VK_NULL_HANDLE;
		FGpuAllocation m_UniformAllocation;
		uint8* m_pUniformData = nullptr;
		uint32 m_UniformOffset = 0;
		uint32 m_iDescriptorPool = 0; // Pool currently allocated from, earlier pools are full
		uint64 m_SubmitId = 0;
	};

	struct LPipelineRecording
	{
		FFlatMap<FGpuPipelineKey, FGpuPipelineDesc> m_Pipelines;
		FGpuPipelineRecord m_SourceRecord;
		uint64 m_LoadedPipelineDataHash = 0;
		uint64 m_LoadedRecordHash = 0;
		bool m_bRecording = false;
	};

public:
	FGpuContext_Vulkan();
	~FGpuContext_Vulkan();

	virtual bool Create(FWindow*, const FGpuContextDesc&) override final;
	virtual void Destroy() override final;
	virtual void Activate() override final {}
	virtual void Deactivate() override final {}

	virtual void StageShaderBinary(FGpuShaderBinary&& Binary) override final;
	virtual void CommitShaderBinaries() override final;

	virtual void StartPipelineRecord() override final;
	virtual FGpuPipelineRecord StopPipelineRecord() override final;
	virtual void ReplayPipelines(const FGpuPipelineRecord& Record) override final;

	virtual void Dispatch(FGpuCommandBufferDesc&) override final;
	virtual FGpuFence* DispatchAndFence(FGpuCommandBufferDesc&) override final;
	virtual void WaitForGpuIdle() override final;

	virtual FGpuBuffer* CreateBuffer(const FGpuBufferDesc&) override final;
	virtual FGpuTransferBuffer* CreateTransferBuffer(const FGpuTransferBufferDesc&) override final;
	virtual FGpuTexture* CreateTexture(const FGpuTextureDesc&) override final;
	virtual FGpuSampler* CreateSampler(const FGpuSamplerDesc&) override final;

	virtual void Delete(FGpuResource* pResource) override final;

	virtual const FGpuInfo& GetInfo() const override final { return m_Info; }
	virtual const FGpuCapabilities& GetCapabilities() const override final { return m_Capabilities; }
	virtual const FGpuTransforms& GetTransforms() const override final { return m_Transforms; }
	virtual const FGpuContextStats& GetStatistics() const override final { return m_Stat; }
	virtual uint64 GetLastSubmittedId() const override final { return m_LastSubmittedId.load(std::memory_order_acquire); }
	virtual uint64 GetLastCompletedId() const override final;

	VkDevice GetDevice() const { return m_Device; }
	VkPhysicalDevice GetPhysicalDevice() const { return m_PhysicalDevice; }
	FGpuMemoryAllocator_Vulkan& GetMemoryAllocator() { return m_MemoryAllocator; }
	VkSemaphore& GetTimelineSemaphore() { return m_TimelineSemaphore; }
	VkQueue GetTransferQueue() const { return m_TransferQueue; }
	uint32 GetGraphicsQueueFamily() const { return m_GraphicsQueueFamily; }
	uint32 GetTransferQueueFamily() const { return m_TransferQueueFamily; }

	// Take ownership of a staging buffer and release it when the current frame completes
	void EnqueueStagingRelease(VkBuffer Buffer, const FGpuAllocation& Allocation);
	// Mark the device as lost and stop all GPU work
	void SetDeviceLost(const char* pCall);

private:
	bool IsDeviceLost() const { return m_bDeviceLost.load(std::memory_order_acquire); }
	bool CreateInstance(const FString& ApplicationName, int ValidationLevel);
	bool SelectPhysicalDevice(bool bFavorDiscreteGPU);
	bool CreateDevice();
	bool CreateSurface(SDL_Window* pSDLWindow);
	bool RecreateSurface();
	bool CreateSwapchain();
	void DestroySwapchain();
	bool AcquireSwapchainImage();
	bool CreateFrameData();
	void DestroyFrameData();

	VkDescriptorPool CreateDescriptorPool();
	bool AllocateDescriptorSets(LFrameData& rFrameData, const VkDescriptorSetLayout* pLayouts, VkDescriptorSet* pSets);

	void LoadPipelineCache();
	void SavePipelineCache();
	FString GetPipelineCacheFilename() const;

	void DispatchCommands(VkCommandBuffer CommandBuffer, const FGpuCommand* const* ppCommands, int nCommands);
	void RenderGeometry(VkCommandBuffer CommandBuffer, const FGpuCommand_Geometry* pCommand);
	void FlushDeleteQueue();
	void TransitionImageLayout(VkCommandBuffer CommandBuffer, FGpuTexture_Vulkan* pTexture, VkImageLayout TargetLayout);
	void TransitionSwapchainImage(VkCommandBuffer CommandBuffer, VkImage Image, VkImageLayout OldLayout, VkImageLayout NewLayout);
	FGpuSampler_Vulkan* GetResolvedSampler(const FGpuBaseAttrib* pAttrib, int iBinding);
	uint32 AllocateUniformSlot(uint32 Size);

private:
	SDL_Window* m_pSDLWindow = nullptr;
	VkInstance m_Instance = VK_NULL_HANDLE;
	VkPhysicalDevice m_PhysicalDevice = VK_NULL_HANDLE;
	VkDevice m_Device = VK_NULL_HANDLE;
	VkSurfaceKHR m_Surface = VK_NULL_HANDLE;
	VkDebugUtilsMessengerEXT m_DebugMessenger = VK_NULL_HANDLE;
	VkQueue m_GraphicsQueue = VK_NULL_HANDLE;
	VkQueue m_TransferQueue = VK_NULL_HANDLE;
	uint32 m_GraphicsQueueFamily = 0;
	uint32 m_TransferQueueFamily = 0;
	uint32 m_iTransferQueue = 0;

	// Swapchain
	VkSwapchainKHR m_Swapchain = VK_NULL_HANDLE;
	FArray<VkImage> m_SwapchainImages;
	FArray<VkImageView> m_SwapchainImageViews;
	VkSemaphore m_aRenderComplete[F_VULKAN_MAX_SWAPCHAIN_IMAGES]{};
	VkFormat m_SwapchainFormat = VK_FORMAT_UNDEFINED;
	VkExtent2D m_SwapchainExtent{};
	uint32 m_CurrentSwapchainImageIndex = 0;
	FGpuSwapchainDesc m_SwapchainDesc;
	FGpuSwapInterval m_FallbackSwapInterval = FGpuSwapInterval::VSYNC; // Requested interval the swapchain fell back to VSYNC from, VSYNC if none
	bool m_bSwapchainUsedThisFrame = false;
	bool m_bRecreateSwapchain = false;
	bool m_bRecreateSurface = false;

	// Frame data
	LFrameData m_aFrameData[F_VULKAN_FRAMES_IN_FLIGHT];
	int m_FrameIndex = 0;
	uint32 m_nDescriptorPoolDraws = 0; // Draws and dispatches each frame local descriptor pool holds

	// Timeline semaphore
	VkSemaphore m_TimelineSemaphore = VK_NULL_HANDLE;
	std::atomic<uint64> m_LastSubmittedId = 0;
	std::atomic<bool> m_bDeviceLost = false;

	// Physical device limits
	VkDeviceSize m_MinUniformBufferOffsetAlignment = 256;

	// GPU subsystems
	FGpuMemoryAllocator_Vulkan m_MemoryAllocator;
	FUniquePtr<FGpuShaderRegistry_Vulkan> m_ShaderRegistry;
	FGpuPipelineCache_Vulkan m_PipelineCache;
	FGpuComputePipelineCache_Vulkan m_ComputePipelineCache;
	FGpuInfo m_Info;
	FGpuCapabilities m_Capabilities;
	FGpuTransforms m_Transforms;
	FGpuContextStats m_Stat;

	// Pipeline recording
	LPipelineRecording m_PipelineRecording;

	// Active render pass state
	VkFormat m_aActiveColorFormats[F_GPU_MAX_COLOR_ATTACHMENTS]{};
	VkFormat m_ActiveDepthFormat = VK_FORMAT_UNDEFINED;
	FGpuTexture_Vulkan* m_apActiveColorTextures[F_GPU_MAX_COLOR_ATTACHMENTS]{};
	FGpuTexture_Vulkan* m_pActiveDepthTexture = nullptr;
	int m_nActiveColorAttachments = 0;
	int m_BeginRenderCount = 0;
	bool m_bSkipRenderPass = false;

	// Viewport tracking
	uint64 m_ActiveViewport = 0;
};
