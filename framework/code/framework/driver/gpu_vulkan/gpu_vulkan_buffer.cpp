// ----------------------------------------------------------------
// File: gpu_vulkan_buffer.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/memory/memory.h>
#include "gpu_vulkan_buffer.h"
#include "gpu_vulkan_context.h"

// ----------------------------------------------------------------
// Function:	FGpuBuffer_Vulkan
// Description:	N/A
// ----------------------------------------------------------------
FGpuBuffer_Vulkan::FGpuBuffer_Vulkan(FGpuContext_Vulkan* pContext, const FGpuBufferDesc& Desc)
	: m_pContext(pContext)
	, m_Device(pContext->GetDevice())
{
	m_Usage = Desc.m_Usage;
	m_Hint = Desc.m_Hint;
	m_Size = Desc.m_Size;

	VkBufferUsageFlags UsageFlags = VK_BUFFER_USAGE_TRANSFER_DST_BIT;
	if (Desc.m_Usage & F_GPU_BUFFER_USAGE_VERTEX)
		UsageFlags |= VK_BUFFER_USAGE_VERTEX_BUFFER_BIT;
	if (Desc.m_Usage & F_GPU_BUFFER_USAGE_INDEX)
		UsageFlags |= VK_BUFFER_USAGE_INDEX_BUFFER_BIT;
	if (Desc.m_Usage & F_GPU_BUFFER_USAGE_CONSTANT)
		UsageFlags |= VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT;
	if (Desc.m_Usage & (F_GPU_BUFFER_USAGE_STORAGE_READ | F_GPU_BUFFER_USAGE_STORAGE_WRITE))
		UsageFlags |= VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;
	if (Desc.m_Usage & F_GPU_BUFFER_USAGE_INDIRECT)
		UsageFlags |= VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT;

	VkBufferCreateInfo BufferInfo{};
	BufferInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
	BufferInfo.size = Desc.m_Size;
	BufferInfo.usage = UsageFlags;
	BufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

	if (vkCreateBuffer(m_Device, &BufferInfo, nullptr, &m_Buffer) != VK_SUCCESS)
	{
		FLog::Error("[VulkanDrv] vkCreateBuffer failed");
		return;
	}

	VkMemoryRequirements MemoryRequirements{};
	vkGetBufferMemoryRequirements(m_Device, m_Buffer, &MemoryRequirements);

	if (!pContext->GetMemoryAllocator().Allocate(MemoryRequirements, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, m_Allocation))
	{
		FLog::Error("[VulkanDrv] Buffer memory allocation failed");
		return;
	}

	vkBindBufferMemory(m_Device, m_Buffer, m_Allocation.m_Memory, 0);
}

// ----------------------------------------------------------------
// Function:	~FGpuBuffer_Vulkan
// Description:	N/A
// ----------------------------------------------------------------
FGpuBuffer_Vulkan::~FGpuBuffer_Vulkan()
{
	if (m_Buffer != VK_NULL_HANDLE)
	{
		vkDestroyBuffer(m_Device, m_Buffer, nullptr);
		m_Buffer = VK_NULL_HANDLE;
	}

	m_pContext->GetMemoryAllocator().Free(m_Allocation);
}

// ----------------------------------------------------------------
// Function:	Release
// Description:	N/A
// ----------------------------------------------------------------
void FGpuBuffer_Vulkan::Release()
{
	m_pContext->Delete(this);
}

// ----------------------------------------------------------------
// Function:	Get
// Description:	N/A
// ----------------------------------------------------------------
FGpuBuffer_Vulkan* FGpuBuffer_Vulkan::Get(FGpuBuffer* pBuffer, size_t& rByteOffset)
{
	FGpuBuffer* pResolved = ResolveBuffer(pBuffer, rByteOffset);
	return static_cast<FGpuBuffer_Vulkan*>(pResolved);
}

// ----------------------------------------------------------------
// Function:	Get
// Description:	N/A
// ----------------------------------------------------------------
FGpuBuffer_Vulkan* FGpuBuffer_Vulkan::Get(FGpuBuffer* pBuffer)
{
	size_t ByteOffset = 0;
	return Get(pBuffer, ByteOffset);
}

//////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	FGpuTransferBuffer_Vulkan
// Description:	N/A
// ----------------------------------------------------------------
FGpuTransferBuffer_Vulkan::FGpuTransferBuffer_Vulkan(FGpuContext_Vulkan* pContext, const FGpuTransferBufferDesc& Desc)
	: m_pContext(pContext)
	, m_Device(pContext->GetDevice())
{
	m_Usage = Desc.m_Usage;
	m_Size = Desc.m_Size;

	VkBufferCreateInfo BufferInfo{};
	BufferInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
	BufferInfo.size = Desc.m_Size;
	BufferInfo.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT;
	BufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

	if (vkCreateBuffer(m_Device, &BufferInfo, nullptr, &m_Buffer) != VK_SUCCESS)
	{
		FLog::Error("[VulkanDrv] vkCreateBuffer (transfer) failed");
		return;
	}

	VkMemoryRequirements MemoryRequirements{};
	vkGetBufferMemoryRequirements(m_Device, m_Buffer, &MemoryRequirements);

	const VkMemoryPropertyFlags MemoryPropertyFlags = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
	if (!pContext->GetMemoryAllocator().Allocate(MemoryRequirements, MemoryPropertyFlags, m_Allocation))
	{
		FLog::Error("[VulkanDrv] Transfer buffer memory allocation failed");
		return;
	}

	vkBindBufferMemory(m_Device, m_Buffer, m_Allocation.m_Memory, 0);
}

// ----------------------------------------------------------------
// Function:	~FGpuTransferBuffer_Vulkan
// Description:	N/A
// ----------------------------------------------------------------
FGpuTransferBuffer_Vulkan::~FGpuTransferBuffer_Vulkan()
{
	if (m_Buffer != VK_NULL_HANDLE)
	{
		vkDestroyBuffer(m_Device, m_Buffer, nullptr);
		m_Buffer = VK_NULL_HANDLE;
	}

	m_pContext->GetMemoryAllocator().Free(m_Allocation);
}

// ----------------------------------------------------------------
// Function:	Release
// Description:	N/A
// ----------------------------------------------------------------
void FGpuTransferBuffer_Vulkan::Release()
{
	m_pContext->Delete(this);
}

// ----------------------------------------------------------------
// Function:	Map
// Description:	N/A
// ----------------------------------------------------------------
void* FGpuTransferBuffer_Vulkan::Map(bool /*bCycle*/)
{
	return m_Allocation.m_pMappedData;
}

// ----------------------------------------------------------------
// Function:	Unmap
// Description:	N/A
// ----------------------------------------------------------------
void FGpuTransferBuffer_Vulkan::Unmap()
{
}
