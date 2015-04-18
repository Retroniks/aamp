// ----------------------------------------------------------------
// File: gpu_buffer.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/concurrency/atomic.h>
#include "gpu_types.h"

class FGpuResource;

// ----------------------------------------------------------------
// Class:		FGpuBuffer
// Description: N/A
// ----------------------------------------------------------------
class FGpuBuffer
{
	F_DISALLOW_COPY_AND_ASSIGN(FGpuBuffer);

	struct LPendingUpdate
	{
		FAtomicPointer m_pLocalData;
		int32 m_ByteOffset;
		int32 m_ByteWidth;
		bool m_bNeedFree;
	};

public:
	FGpuBuffer();
	~FGpuBuffer();

	// Create buffer
	void Create(FGpuBufferType Type, FGpuUsage Usage, int ByteWidth);
	// Create a reference to a larger buffer
	void Create(FGpuBuffer* pReferenceBuffer, int ByteOffset, int ByteWidth);
	// Destroy buffer
	void Destroy();
	// Update buffer from system memory data
	void Update(FGpuLocalDataUsage LocalDataUsage, const void* pLocalData, int ByteOffset = 0, int ByteWidth = -1);

public:
	// GPU resource
	FGpuResource* m_pResource;
	// If non-zero this buffer is a subset of a larger buffer
	FGpuBuffer* m_pReferenceBuffer;
	// Used to update buffer content
	LPendingUpdate m_PendingUpdate;
	// Buffer usage
	FGpuUsage m_Usage;
	// Buffer type
	FGpuBufferType m_Type;
	// Byte offset into reference buffer
	int32 m_ByteOffset;
	// Byffer byte width
	int32 m_ByteWidth;
};
