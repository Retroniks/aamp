// ----------------------------------------------------------------
// File: gpu_buffer.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/concurrency/atomic.h>
#include "gpu_types.h"

class FRenderBackendResource;

// ----------------------------------------------------------------
// Class:		FRenderBuffer
// Description: N/A
// ----------------------------------------------------------------
class FRenderBuffer
{
	F_DISALLOW_COPY_AND_ASSIGN(FRenderBuffer);

	struct LPendingUpdate
	{
		FAtomicPointer m_pLocalData;
		int32 m_ByteOffset;
		int32 m_ByteWidth;
		bool m_bNeedFree;
	};

public:
	FRenderBuffer();
	~FRenderBuffer();

	// Create buffer
	void Create(FRenderBufferType Type, FRenderUsage Usage, int ByteWidth);
	// Create a reference to a larger buffer
	void Create(FRenderBuffer* pReferenceBuffer, int ByteOffset, int ByteWidth);
	// Destroy buffer
	void Destroy();
	// Update buffer from system memory data
	void Update(FRenderLocalDataUsage LocalDataUsage, const void* pLocalData, int ByteOffset = 0, int ByteWidth = -1);

public:
	FRenderBackendResource* m_pResource;
	// If non-zero this buffer is a subset of a larger buffer
	FRenderBuffer* m_pReferenceBuffer;
	// Used to update buffer content
	LPendingUpdate m_PendingUpdate;

	FRenderUsage m_Usage;
	FRenderBufferType m_Type;

	int32 m_ByteOffset;
	int32 m_ByteWidth;
};
