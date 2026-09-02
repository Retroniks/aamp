// ----------------------------------------------------------------
// File: gpu_opengl_config.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/graphics/gpu/gpu_resourcemanager.h>

// Frame local uniform scratch buffer size (bytes)
inline constexpr int F_OPENGL_UNIFORM_BUFFER_SIZE = 256 * 1024;

// Queued GPU resource scheduling
inline constexpr FGpuResourceManagerConfig F_OPENGL_RESOURCE_MANAGER_CONFIG = {
	.m_MaxAdmissionTime = FDuration::FromMillisecondsF64(1.0),
	.m_MaxInFlightBytes = 64 * 1024 * 1024,
	.m_MaxAdmissionCount = 64,
	.m_QueueCompactCount = 64,
	.m_bLogTiming = false
};

// Deferred GPU resource deletion
inline constexpr FGpuResourceDeleteConfig F_OPENGL_RESOURCE_DELETE_CONFIG = {
	.m_MaxDeleteTime = FDuration::FromMillisecondsF64(1.0),
	.m_MaxDeleteCount = 64
};

static_assert(F_OPENGL_RESOURCE_DELETE_CONFIG.m_MaxDeleteCount >= F_OPENGL_RESOURCE_MANAGER_CONFIG.m_MaxAdmissionCount);
static_assert(F_OPENGL_RESOURCE_DELETE_CONFIG.m_MaxDeleteTime >= F_OPENGL_RESOURCE_MANAGER_CONFIG.m_MaxAdmissionTime);
