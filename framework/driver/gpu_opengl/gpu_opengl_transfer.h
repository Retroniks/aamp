// ----------------------------------------------------------------
// File: gpu_opengl_transfer.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/container/array.h>
#include <framework/graphics/gpu/gpu_transfer.h>
#include <framework/graphics/gpu/gpu_resource.h>

class FGpuBuffer;
class FGpuBuffer_OpenGL;
class FGpuTexture_OpenGL;

// ----------------------------------------------------------------
// Class:		FGpuTransferManager_OpenGL
// Description:	N/A
// ----------------------------------------------------------------
class FGpuTransferManager_OpenGL : public FGpuTransferManager
{
	struct LQueuedBufferUpload
	{
		FGpuBuffer_OpenGL* m_pDest;
		const void* m_pData;
		size_t m_Size;
		size_t m_Offset;
		bool m_bCycle;
	};

	struct LQueuedTextureUpload
	{
		FGpuTexture_OpenGL* m_pDest;
		const void* m_pData;
		int m_MipLevel;
		int m_Layer;
	};

public:
	// Queue a buffer upload to be flushed at the next Dispatch
	virtual void UploadBufferData(FGpuBuffer* pDest, const void* pData, size_t Size, size_t Offset, bool bCycleGpuBuffer) override final;
	// Queue a texture upload to be flushed at the next Dispatch
	virtual void UploadTextureData(FGpuTexture* pDest, const void* pData, int MipLevel, int Layer) override final;

	// Drain deferred uploads on the GL thread
	void FlushQueuedUploads();

private:
	FArray<LQueuedBufferUpload> m_QueuedBufferUploads;
	FArray<LQueuedTextureUpload> m_QueuedTextureUploads;
};
