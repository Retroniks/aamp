// ----------------------------------------------------------------
// File: gpu_vulkan_memory.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <vulkan/vulkan.h>
#include <framework/base/base.h>

// ----------------------------------------------------------------
// Struct:		FGpuAllocation
// Description:	Represents a single Vulkan device memory allocation
// ----------------------------------------------------------------
struct FGpuAllocation
{
	VkDeviceMemory m_Memory = VK_NULL_HANDLE;
	void* m_pMappedData = nullptr;
};

// ----------------------------------------------------------------
// Struct:		FGpuStagingRelease_Vulkan
// Description:	Staging allocation retained until the submission that reads it completes
// ----------------------------------------------------------------
struct FGpuStagingRelease_Vulkan
{
	VkBuffer m_Buffer = VK_NULL_HANDLE;
	FGpuAllocation m_Allocation;
};

// ----------------------------------------------------------------
// Class:		FGpuMemoryAllocator_Vulkan
// Description:	Simple dedicated-allocation memory manager for Vulkan resources
// ----------------------------------------------------------------
class FGpuMemoryAllocator_Vulkan
{
public:
	// Initialize the allocator with a device and the matching physical device
	bool Create(VkDevice Device, VkPhysicalDevice PhysicalDevice);
	// Destroy all tracked allocations
	void Destroy();

	// Allocate memory satisfying Requirements with the given property flags
	bool Allocate(const VkMemoryRequirements& Requirements, VkMemoryPropertyFlags PropertyFlags, FGpuAllocation& rAllocation);
	// Free a previously allocated block
	void Free(FGpuAllocation& rAllocation);

	// Find a memory type index satisfying TypeFilter bits and PropertyFlags
	uint32 FindMemoryType(uint32 TypeFilter, VkMemoryPropertyFlags PropertyFlags) const;

private:
	VkDevice m_Device = VK_NULL_HANDLE;
	VkPhysicalDeviceMemoryProperties m_MemoryProperties{};
};
