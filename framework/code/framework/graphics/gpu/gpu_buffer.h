// ----------------------------------------------------------------
// File: gpu_buffer.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include "gpu_types.h"
#include "gpu_resource.h"

// ----------------------------------------------------------------
// Class:		FGpuBufferDesc
// Description:	Buffer descriptor
// ----------------------------------------------------------------
struct FGpuBufferDesc
{
	// Buffer usage flags (FGpuBufferUsage)
	uint32 m_Usage = 0;
	// Buffer update hint
	FGpuUsage m_Hint = F_GPU_USAGE_STATIC;
	// Byte size
	size_t m_Size = 0;
	// Optional initialization data
	const void* m_pData = nullptr;
	// If true, the GPU context takes ownership of the data and will free using delete[]
	bool m_bFreeData = false;
};

// ----------------------------------------------------------------
// Class:		FGpuBuffer
// Description:	N/A
// ----------------------------------------------------------------
class FGpuBuffer : public FGpuNativeResource
{
public:
	// Returns the reference buffer or nullptr
	FGpuBuffer* GetReferenceBuffer() const { return m_pReferenceBuffer; }
	// Returns the buffer usage flags
	uint32 GetUsage() const { return m_Usage; }
	// Returns the buffer update hint
	FGpuUsage GetHint() const { return m_Hint; }
	// Returns the byte offset into the reference buffer
	size_t GetOffset() const { return m_Offset; }
	// Returns the buffer size in bytes
	size_t GetSize() const { return m_Size; }

protected:
	// Only the GPU context can create buffers
	FGpuBuffer() = default;
	// Resolve reference-buffer indirection and accumulate byte offset
	static FGpuBuffer* ResolveBuffer(FGpuBuffer* pBuffer, size_t& rByteOffset);
	// Resolve reference-buffer indirection and accumulate byte offset
	static const FGpuBuffer* ResolveBuffer(const FGpuBuffer* pBuffer, size_t& rByteOffset);

	// If non-null this buffer is a view into a larger buffer
	FGpuBuffer* m_pReferenceBuffer = nullptr;
	// Buffer usage flags
	uint32 m_Usage = 0;
	// Buffer update hint
	FGpuUsage m_Hint = F_GPU_USAGE_STATIC;
	// Byte offset into reference buffer
	size_t m_Offset = 0;
	// Byte size
	size_t m_Size = 0;
};

// ----------------------------------------------------------------
// Class:		FGpuBufferView
// Description:	N/A
// ----------------------------------------------------------------
class FGpuBufferView : public FGpuBuffer
{
	F_ALLOW_PLACEMENT_NEW();

public:
	// Construct a view into a reference buffer at the given offset and size
	FGpuBufferView(FGpuBuffer* pReferenceBuffer, size_t Offset, size_t Size);
	// Default destructor
	~FGpuBufferView() = default;
};

// ----------------------------------------------------------------
// Class:		FGpuTransferBufferDesc
// Description:	Transfer buffer descriptor
// ----------------------------------------------------------------
struct FGpuTransferBufferDesc
{
	// Buffer usage
	FGpuTransferBufferUsage m_Usage = FGpuTransferBufferUsage::UNASSIGNED;
	// Byte size
	size_t m_Size = 0;
};

// ----------------------------------------------------------------
// Class:		FGpuTransferBuffer
// Description:	Used for transferring data between CPU and GPU
// ----------------------------------------------------------------
class FGpuTransferBuffer : public FGpuNativeResource
{
public:
	// Map transfer buffer to CPU accessible memory
	virtual void* Map(bool bCycle) pure;
	// Unmap transfer buffer from CPU accessible memory
	virtual void Unmap() pure;

	// Returns the transfer buffer usage
	FGpuTransferBufferUsage GetUsage() const { return m_Usage; }
	// Returns the transfer buffer size in bytes
	size_t GetSize() const { return m_Size; }

protected:
	// Only the GPU context can create transfer buffers
	FGpuTransferBuffer() = default;

	// Buffer usage
	FGpuTransferBufferUsage m_Usage = FGpuTransferBufferUsage::UNASSIGNED;
	// Byte size
	size_t m_Size = 0;
};
