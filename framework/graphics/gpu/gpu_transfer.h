// ----------------------------------------------------------------
// File: gpu_transfer.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/base.h>

class FGpuBuffer;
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
};
