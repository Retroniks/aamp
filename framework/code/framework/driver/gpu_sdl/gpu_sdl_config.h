// ----------------------------------------------------------------
// File: gpu_sdl_config.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/graphics/gpu/gpu_resourcemanager.h>

// Number of frames rendered in parallel. SDL GPU submits one pass at a time with no multi-frame pipelining, so 1 frame in flight
inline constexpr int F_SDL_FRAMES_IN_FLIGHT = 1;

// Largest buffer upload staged in the shared transfer buffer, and the maximum size of the shared transfer buffer (bytes)
inline constexpr uint32 F_SDL_STAGING_BUFFER_MAX_SIZE = 1 * 1024 * 1024;

// Smallest shared transfer buffer (bytes)
inline constexpr uint32 F_SDL_STAGING_BUFFER_MIN_SIZE = 64 * 1024;

// Queued GPU resource scheduling
inline constexpr FGpuResourceManagerConfig F_SDL_RESOURCE_MANAGER_CONFIG = {
	.m_MaxAdmissionTime = FDuration::FromMillisecondsF64(1.0),
	.m_MaxInFlightBytes = 64 * 1024 * 1024,
	.m_MaxAdmissionCount = 64,
	.m_bLogTiming = false
};

// Deferred GPU resource deletion
inline constexpr FGpuResourceDeleteConfig F_SDL_RESOURCE_DELETE_CONFIG = {
	.m_MaxDeleteTime = FDuration::FromMillisecondsF64(1.0),
	.m_MaxDeleteCount = 64
};

static_assert(F_SDL_RESOURCE_DELETE_CONFIG.m_MaxDeleteCount >= F_SDL_RESOURCE_MANAGER_CONFIG.m_MaxAdmissionCount);
static_assert(F_SDL_RESOURCE_DELETE_CONFIG.m_MaxDeleteTime >= F_SDL_RESOURCE_MANAGER_CONFIG.m_MaxAdmissionTime);
