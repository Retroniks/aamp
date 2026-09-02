// ----------------------------------------------------------------
// File:	gpu_stub_config.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/graphics/gpu/gpu_resourcemanager.h>

// Queued GPU resource scheduling
inline constexpr FGpuResourceManagerConfig F_STUB_RESOURCE_MANAGER_CONFIG = {
	.m_MaxAdmissionTime = FDuration::FromMillisecondsF64(1.0),
	.m_MaxInFlightBytes = 64 * 1024 * 1024,
	.m_MaxAdmissionCount = 64,
	.m_QueueCompactCount = 64,
	.m_bLogTiming = false
};
