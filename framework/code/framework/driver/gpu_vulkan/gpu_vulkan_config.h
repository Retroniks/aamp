// ----------------------------------------------------------------
// File: gpu_vulkan_config.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <vulkan/vulkan.h>
#include <framework/graphics/gpu/gpu_resourcemanager.h>

// Vulkan API version requested at instance creation
inline constexpr uint32 F_VULKAN_API_VERSION = VK_API_VERSION_1_3;

// Number of frames rendered in parallel (command buffer / resource ring size)
inline constexpr int F_VULKAN_FRAMES_IN_FLIGHT = 2;

// Maximum swapchain images (sizes the image specific semaphore array)
inline constexpr int F_VULKAN_MAX_SWAPCHAIN_IMAGES = 8;

// Frame local uniform buffer size (bytes)
inline constexpr int F_VULKAN_UNIFORM_BUFFER_SIZE = 1 * 1024 * 1024;

// Buffer uploads up to this size recycle their staging buffer (bytes)
inline constexpr VkDeviceSize F_VULKAN_STAGING_POOL_MAX_SIZE = 1 * 1024 * 1024;

// Smallest pooled staging buffer (bytes)
inline constexpr VkDeviceSize F_VULKAN_STAGING_POOL_MIN_SIZE = 64 * 1024;

// Pooled staging buffers not reused for this many submissions are destroyed
inline constexpr int F_VULKAN_STAGING_POOL_MAX_AGE = 64;

// Frame local descriptor pool limits
inline constexpr int F_VULKAN_DESCRIPTOR_POOL_MAX_SETS = 20480; // 4096 * 5
inline constexpr int F_VULKAN_DESCRIPTOR_POOL_MAX_COMBINED_IMAGE_SAMPLERS = 32768;
inline constexpr int F_VULKAN_DESCRIPTOR_POOL_MAX_UNIFORM_BUFFERS = 8192;
inline constexpr int F_VULKAN_DESCRIPTOR_POOL_MAX_STORAGE_BUFFERS = 4096;
inline constexpr int F_VULKAN_DESCRIPTOR_POOL_MAX_STORAGE_IMAGES = 4096;

inline constexpr int F_VULKAN_INITIAL_TRANSFER_POOL_WARNING_COUNT = 32;

// Queued GPU resource scheduling
inline constexpr FGpuResourceManagerConfig F_VULKAN_RESOURCE_MANAGER_CONFIG = {
	.m_MaxAdmissionTime = FDuration::FromMillisecondsF64(1.0),
	.m_MaxInFlightBytes = 64 * 1024 * 1024,
	.m_MaxAdmissionCount = 64,
	.m_bLogTiming = false
};

// Deferred GPU resource deletion
inline constexpr FGpuResourceDeleteConfig F_VULKAN_RESOURCE_DELETE_CONFIG = {
	.m_MaxDeleteTime = FDuration::FromMillisecondsF64(1.0),
	.m_MaxDeleteCount = 64
};

static_assert(F_VULKAN_RESOURCE_DELETE_CONFIG.m_MaxDeleteCount >= F_VULKAN_RESOURCE_MANAGER_CONFIG.m_MaxAdmissionCount);
static_assert(F_VULKAN_RESOURCE_DELETE_CONFIG.m_MaxDeleteTime >= F_VULKAN_RESOURCE_MANAGER_CONFIG.m_MaxAdmissionTime);
static_assert(F_VULKAN_STAGING_POOL_MAX_AGE >= F_VULKAN_FRAMES_IN_FLIGHT);
