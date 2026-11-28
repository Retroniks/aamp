// ----------------------------------------------------------------
// File: gpu_transfer.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/base.h>
#include <framework/base/container/array.h>

class FGpuBuffer;
class FGpuNativeResource;
class FGpuTexture;

// ----------------------------------------------------------------
// Class:		FGpuTransferManager
// Description:	CPU <-> GPU transfer manager interface
// ----------------------------------------------------------------
class FGpuTransferManager
{
public:
	virtual ~FGpuTransferManager() = default;

	// Upload CPU data to GPU buffer
	virtual void UploadBufferData(FGpuBuffer* pDest, const void* pData, size_t Size, size_t Offset, bool bCycleGpuBuffer) pure;
	// Upload CPU data to a specific mip level and layer of a GPU texture
	virtual void UploadTextureData(FGpuTexture* pDest, const void* pData, int MipLevel, int Layer) pure;
	// Upload CPU data to a sub-region of a GPU texture. SrcRowPitch is the row pitch in bytes of the source buffer (may be larger than Width * BytesPerPixel)
	virtual void UploadTextureSubData(FGpuTexture* pDest, const void* pData, int SrcRowPitch, int x, int y, int Width, int Height, int MipLevel, int Layer) pure;
	// Move the initial upload of a newly created queued buffer into the next initial-transfer batch
	virtual void QueueInitialBuffer(FGpuBuffer* pBuffer) pure;
	// Move the initial upload of a newly created queued texture into the next initial-transfer batch
	virtual void QueueInitialTexture(FGpuTexture* pTexture) pure;
	// Submit all initial resources queued since the previous submission
	virtual void SubmitInitialResources() pure;
	// Append initial resources whose upload has completed
	virtual void PollCompletedInitialResources(FArray<FGpuNativeResource*>& rCompleted) pure;
	// Wait for and release all initial-transfer work during context teardown
	virtual void DrainInitialResources() pure;
};
