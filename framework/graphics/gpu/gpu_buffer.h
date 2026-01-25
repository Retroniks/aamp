// ----------------------------------------------------------------
// File: gpu_buffer.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/types/uniqueptr.h>
#include <framework/base/concurrency/atomic.h>
#include "gpu_resource.h"
#include "gpu_types.h"

// ----------------------------------------------------------------
// Class:		FGpuBuffer
// Description: N/A
// ----------------------------------------------------------------
class FGpuBuffer : public FGpuResource
{
	F_CLASS_DECLARE(FGpuBuffer, FGpuResource);
	F_ALLOW_PLACEMENT_NEW();

	struct LPendingUpdate
	{
		std::atomic<uint8*> m_pLocalData = nullptr;
		int32 m_ByteOffset = 0;
		int32 m_ByteWidth = 0;
		bool m_bNeedFree = false;
	};

public:
	~FGpuBuffer();

	// Create buffer
	void Create(FGpuBufferType Type, FGpuUsage Usage, int ByteWidth);
	// Create a reference to a larger buffer
	void Create(FGpuBuffer* pReferenceBuffer, int ByteOffset, int ByteWidth);
	// Destroy buffer
	void Destroy();
	// Update buffer from system memory data
	void Update(FGpuLocalDataUsage LocalDataUsage, const void* pLocalData, int ByteOffset = 0, int ByteWidth = -1);

	// Creates a new instance
	static FGpuBuffer* New() { return new FGpuBuffer; }
	// Creates a new instance
	static FGpuBuffer* PlacementNew(void* pPtr);
	// Creates a new shared pointer instance
	static FSharedPtr<FGpuBuffer> NewSharedPtr();
	// Creates a new unique pointer instance
	static FUniquePtr<FGpuBuffer, FGpuResourceDeleter> NewUniquePtr();

public:
	// If non-zero this buffer is a subset of a larger buffer
	FGpuBuffer* m_pReferenceBuffer = nullptr;
	// Used to update buffer content
	LPendingUpdate m_PendingUpdate;
	// Buffer usage
	FGpuUsage m_Usage = F_GPU_USAGE_STATIC;
	// Buffer type
	FGpuBufferType m_Type = F_GPU_BUFFER_UNASSIGNED;
	// Byte offset into reference buffer
	int32 m_ByteOffset = 0;
	// Byffer byte width
	int32 m_ByteWidth = 0;
};

typedef FUniquePtr<FGpuBuffer, FGpuResourceDeleter> FGpuBufferUniquePtr;
