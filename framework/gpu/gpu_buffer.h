// ----------------------------------------------------------------
// File: gpu_buffer.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/concurrency/atomic.h>
#include "gpu_types.h"

class FGPUResource;

// ----------------------------------------------------------------
// Class:		FGPUBuffer
// Description: N/A
// ----------------------------------------------------------------
class FGPUBuffer
{
	F_DISALLOW_COPY_AND_ASSIGN(FGPUBuffer);

	struct LPendingUpdate
	{
		FAtomicPointer m_pLocalData;
		int32 m_ByteOffset;
		int32 m_ByteWidth;
		bool m_bNeedFree;
	};

public:
	FGPUBuffer();
	~FGPUBuffer();

	// Create buffer
	void Create(FGPUBufferType Type, FGPUUsage Usage, int ByteWidth);
	// Create a reference to a larger buffer
	void Create(FGPUBuffer* pReferenceBuffer, int ByteOffset, int ByteWidth);
	// Destroy buffer
	void Destroy();
	// Update buffer from system memory data
	void Update(FGPULocalDataUsage LocalDataUsage, const void* pLocalData, int ByteOffset = 0, int ByteWidth = -1);

public:
	FGPUResource* m_pResource;
	// If non-zero this buffer is a subset of a larger buffer
	FGPUBuffer* m_pReferenceBuffer;
	// Used to update buffer content
	LPendingUpdate m_PendingUpdate;

	FGPUUsage m_Usage;
	FGPUBufferType m_Type;

	int32 m_ByteOffset;
	int32 m_ByteWidth;
};
