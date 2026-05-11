// ----------------------------------------------------------------
// File: gpu_vulkan_config.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <vulkan/vulkan.h>

// Vulkan API version requested at instance creation
inline constexpr uint32 F_VULKAN_API_VERSION = VK_API_VERSION_1_3;

// Number of frames rendered in parallel (command buffer / resource ring size)
inline constexpr int F_VULKAN_FRAMES_IN_FLIGHT = 2;

// Maximum swapchain images (sizes the image specific semaphore array)
inline constexpr int F_VULKAN_MAX_SWAPCHAIN_IMAGES = 8;

// Frame local uniform buffer size (bytes)
inline constexpr int F_VULKAN_UNIFORM_BUFFER_SIZE = 1 * 1024 * 1024;

// Frame local descriptor pool limits
inline constexpr int F_VULKAN_DESCRIPTOR_POOL_MAX_SETS = 20480; // 4096 * 5
inline constexpr int F_VULKAN_DESCRIPTOR_POOL_MAX_COMBINED_IMAGE_SAMPLERS = 32768;
inline constexpr int F_VULKAN_DESCRIPTOR_POOL_MAX_UNIFORM_BUFFERS = 8192;
inline constexpr int F_VULKAN_DESCRIPTOR_POOL_MAX_STORAGE_BUFFERS = 4096;
