// ----------------------------------------------------------------
// File: gpu_opengl_transfer.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/container/array.h>
#include <framework/base/concurrency/mutex.h>
#include <framework/graphics/gpu/gpu_transfer.h>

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
		void* m_pData;
		int m_X;
		int m_Y;
		int m_Width; // 0 = full mip upload
		int m_Height;
		int m_MipLevel;
		int m_Layer;
	};

public:
	// Queue a buffer upload to be flushed at the next Dispatch
	virtual void UploadBufferData(FGpuBuffer* pDest, const void* pData, size_t Size, size_t Offset, bool bCycleGpuBuffer) override final;
	// Queue a texture upload to be flushed at the next Dispatch
	virtual void UploadTextureData(FGpuTexture* pDest, const void* pData, int MipLevel, int Layer) override final;
	// Queue a texture sub-region upload to be flushed at the next Dispatch
	virtual void UploadTextureSubData(FGpuTexture* pDest, const void* pData, int SrcRowPitch, int x, int y, int Width, int Height, int MipLevel, int Layer) override final;

	// Drain deferred uploads on the GL thread
	void FlushQueuedUploads();

private:
	FMutex m_Mutex;
	FArray<LQueuedBufferUpload> m_QueuedBufferUploads;
	FArray<LQueuedTextureUpload> m_QueuedTextureUploads;
};
