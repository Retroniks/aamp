// ----------------------------------------------------------------
// File: gpu_vulkan_memory.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/base.h>
#include "gpu_vulkan_memory.h"

// ----------------------------------------------------------------
// Function:	Create
// Description:	Store device handles and query memory properties
// ----------------------------------------------------------------
bool FGpuMemoryAllocator_Vulkan::Create(VkDevice Device, VkPhysicalDevice PhysicalDevice)
{
	m_Device = Device;
	vkGetPhysicalDeviceMemoryProperties(PhysicalDevice, &m_MemoryProperties);
	return true;
}

// ----------------------------------------------------------------
// Function:	Destroy
// Description:	N/A
// ----------------------------------------------------------------
void FGpuMemoryAllocator_Vulkan::Destroy()
{
	m_Device = VK_NULL_HANDLE;
}

// ----------------------------------------------------------------
// Function:	FindMemoryType
// Description:	Return the index of a memory type matching TypeFilter bits and PropertyFlags
// ----------------------------------------------------------------
uint32 FGpuMemoryAllocator_Vulkan::FindMemoryType(uint32 TypeFilter, VkMemoryPropertyFlags PropertyFlags) const
{
	for (uint32 iType = 0; iType < m_MemoryProperties.memoryTypeCount; iType++)
	{
		const bool bTypeAllowed = (TypeFilter & (1u << iType)) != 0;
		const bool bPropertiesMatch = (m_MemoryProperties.memoryTypes[iType].propertyFlags & PropertyFlags) == PropertyFlags;
		if (bTypeAllowed && bPropertiesMatch)
			return iType;
	}

	F_ASSERT_MSG(false, "No suitable memory type found");
	return 0;
}

// ----------------------------------------------------------------
// Function:	Allocate
// Description:	Perform a dedicated VkDeviceMemory allocation
// ----------------------------------------------------------------
bool FGpuMemoryAllocator_Vulkan::Allocate(const VkMemoryRequirements& Requirements, VkMemoryPropertyFlags PropertyFlags, FGpuAllocation& rAllocation)
{
	rAllocation = {};

	VkMemoryAllocateInfo AllocateInfo{};
	AllocateInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
	AllocateInfo.allocationSize = Requirements.size;
	AllocateInfo.memoryTypeIndex = FindMemoryType(Requirements.memoryTypeBits, PropertyFlags);

	if (vkAllocateMemory(m_Device, &AllocateInfo, nullptr, &rAllocation.m_Memory) != VK_SUCCESS)
	{
		FLog::Error("[VulkanDrv] vkAllocateMemory failed (size=%llu)", (unsigned long long)Requirements.size);
		return false;
	}

	if (PropertyFlags & VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT)
	{
		if (vkMapMemory(m_Device, rAllocation.m_Memory, 0, VK_WHOLE_SIZE, 0, &rAllocation.m_pMappedData) != VK_SUCCESS)
		{
			FLog::Error("[VulkanDrv] vkMapMemory failed");
			vkFreeMemory(m_Device, rAllocation.m_Memory, nullptr);
			rAllocation = {};
			return false;
		}
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	Free
// Description:	Unmap (if mapped) and free a VkDeviceMemory allocation
// ----------------------------------------------------------------
void FGpuMemoryAllocator_Vulkan::Free(FGpuAllocation& rAllocation)
{
	if (rAllocation.m_Memory != VK_NULL_HANDLE)
	{
		if (rAllocation.m_pMappedData)
		{
			vkUnmapMemory(m_Device, rAllocation.m_Memory);
			rAllocation.m_pMappedData = nullptr;
		}

		vkFreeMemory(m_Device, rAllocation.m_Memory, nullptr);
		rAllocation.m_Memory = VK_NULL_HANDLE;
	}
}
