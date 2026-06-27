// ----------------------------------------------------------------
// File: gpu_vulkan_buffer.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <vulkan/vulkan.h>
#include <framework/graphics/gpu/gpu_buffer.h>
#include "gpu_vulkan_memory.h"

class FGpuContext_Vulkan;

// ----------------------------------------------------------------
// Class:		FGpuBuffer_Vulkan
// Description:	Vulkan GPU buffer resource
// ----------------------------------------------------------------
class FGpuBuffer_Vulkan : public FGpuBuffer
{
public:
	FGpuBuffer_Vulkan(FGpuContext_Vulkan* pContext, const FGpuBufferDesc& Desc);
	virtual ~FGpuBuffer_Vulkan();

	// Enqueue for deletion
	virtual void Release() override final;

	// Returns the underlying Vulkan buffer handle
	VkBuffer GetBuffer() const { return m_Buffer; }

	// Resolve reference-buffer indirection and return the underlying Vulkan resource
	static FGpuBuffer_Vulkan* Get(FGpuBuffer* pBuffer, size_t& rByteOffset);
	// Resolve reference-buffer indirection and return the underlying Vulkan resource
	static FGpuBuffer_Vulkan* Get(FGpuBuffer* pBuffer);

private:
	FGpuContext_Vulkan* m_pContext = nullptr;
	VkDevice m_Device = VK_NULL_HANDLE;
	VkBuffer m_Buffer = VK_NULL_HANDLE;
	FGpuAllocation m_Allocation;
};

// ----------------------------------------------------------------
// Class:		FGpuTransferBuffer_Vulkan
// Description:	Host-visible staging buffer for CPU/GPU transfers
// ----------------------------------------------------------------
class FGpuTransferBuffer_Vulkan : public FGpuTransferBuffer
{
public:
	FGpuTransferBuffer_Vulkan(FGpuContext_Vulkan* pContext, const FGpuTransferBufferDesc& Desc);
	virtual ~FGpuTransferBuffer_Vulkan();

	// Enqueue for deletion
	virtual void Release() override final;
	// Map the buffer to CPU-accessible memory
	virtual void* Map(bool bCycle) override final;
	// Unmap the buffer from CPU-accessible memory
	virtual void Unmap() override final;

	// Returns the underlying Vulkan buffer handle
	VkBuffer GetBuffer() const { return m_Buffer; }

private:
	FGpuContext_Vulkan* m_pContext = nullptr;
	VkDevice m_Device = VK_NULL_HANDLE;
	VkBuffer m_Buffer = VK_NULL_HANDLE;
	FGpuAllocation m_Allocation;
};
