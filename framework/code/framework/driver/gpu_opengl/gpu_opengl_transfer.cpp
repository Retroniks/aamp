// ----------------------------------------------------------------
// File: gpu_opengl_transfer.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <glad/gl.h>
#include <framework/base/base.h>
#include <framework/graphics/gpu/gpu_buffer.h>
#include <framework/graphics/gpu/gpu_texture.h>
#include "gpu_opengl_transfer.h"
#include "gpu_opengl_buffer.h"
#include "gpu_opengl_texture.h"

// ----------------------------------------------------------------
// Function:	UploadBufferData
// Description:	Queue a buffer upload to be flushed at the next Dispatch
// ----------------------------------------------------------------
void FGpuTransferManager_OpenGL::UploadBufferData(FGpuBuffer* pDest, const void* pData, size_t Size, size_t Offset, bool bCycleGpuBuffer)
{
	F_ASSERT(pDest != nullptr);
	F_ASSERT(pData != nullptr);
	F_ASSERT(Size > 0);

	size_t ResolvedOffset = Offset;
	FGpuBuffer_OpenGL* pRootBufferGL = FGpuBuffer_OpenGL::Get(pDest, ResolvedOffset);

	LQueuedBufferUpload Upload;
	Upload.m_pDest = pRootBufferGL;
	Upload.m_pData = pData;
	Upload.m_Size = Size;
	Upload.m_Offset = ResolvedOffset;
	Upload.m_bCycle = bCycleGpuBuffer;

	F_CRITICAL_SECTION_SCOPE(m_Mutex);
	m_QueuedBufferUploads.PushBack(Upload);
}

// ----------------------------------------------------------------
// Function:	UploadTextureData
// Description:	Queue a texture upload to be flushed at the next Dispatch
// ----------------------------------------------------------------
void FGpuTransferManager_OpenGL::UploadTextureData(FGpuTexture* pDest, const void* pData, int MipLevel, int Layer)
{
	F_ASSERT(pDest != nullptr);
	F_ASSERT(pData != nullptr);

	FGpuTexture_OpenGL* pDestTextureGL = static_cast<FGpuTexture_OpenGL*>(pDest);

	const int MipWidth = pDest->GetMipWidth(MipLevel);
	const int MipHeight = pDest->GetMipHeight(MipLevel);
	const int nBytes = MipWidth * MipHeight * FGpuTexture::GetFormatBytesPerPixel(pDest->GetFormat());

	uint8* pCopy = new uint8 [nBytes];
	FMemory::Copy(pCopy, pData, nBytes);

	LQueuedTextureUpload Upload;
	Upload.m_pDest = pDestTextureGL;
	Upload.m_pData = pCopy;
	Upload.m_X = 0;
	Upload.m_Y = 0;
	Upload.m_Width = 0;
	Upload.m_Height = 0;
	Upload.m_MipLevel = MipLevel;
	Upload.m_Layer = Layer;

	F_CRITICAL_SECTION_SCOPE(m_Mutex);
	m_QueuedTextureUploads.PushBack(Upload);
}

// ----------------------------------------------------------------
// Function:	UploadTextureSubData
// Description:	Queue a texture sub-region upload to be flushed at the next Dispatch
// ----------------------------------------------------------------
void FGpuTransferManager_OpenGL::UploadTextureSubData(FGpuTexture* pDest, const void* pData, int SrcRowPitch, int x, int y, int Width, int Height, int MipLevel, int Layer)
{
	F_ASSERT(pDest != nullptr);
	F_ASSERT(pData != nullptr);
	F_ASSERT(Width > 0 && Height > 0);

	FGpuTexture_OpenGL* pDestTextureGL = static_cast<FGpuTexture_OpenGL*>(pDest);

	const int BytesPerPixel = FGpuTexture::GetFormatBytesPerPixel(pDest->GetFormat());
	const int RowBytes = Width * BytesPerPixel;
	const int nBytes = RowBytes * Height;

	void* pDataCopy = new uint8 [nBytes];
	const uint8* pSrcRow = static_cast<const uint8*>(pData);
	uint8* pDstRow = static_cast<uint8*>(pDataCopy);

	for (int i = 0; i < Height; i++)
	{
		FMemory::Copy(pDstRow, pSrcRow, RowBytes);
		pSrcRow += SrcRowPitch;
		pDstRow += RowBytes;
	}

	LQueuedTextureUpload Upload;
	Upload.m_pDest = pDestTextureGL;
	Upload.m_pData = pDataCopy;
	Upload.m_X = x;
	Upload.m_Y = y;
	Upload.m_Width = Width;
	Upload.m_Height = Height;
	Upload.m_MipLevel = MipLevel;
	Upload.m_Layer = Layer;

	F_CRITICAL_SECTION_SCOPE(m_Mutex);
	m_QueuedTextureUploads.PushBack(Upload);
}

// ----------------------------------------------------------------
// Function:	QueueInitialBuffer
// Description:	N/A
// ----------------------------------------------------------------
void FGpuTransferManager_OpenGL::QueueInitialBuffer(FGpuBuffer* pBuffer)
{
	FGpuBuffer_OpenGL* pBufferGL = FGpuBuffer_OpenGL::Get(pBuffer);
	pBufferGL->Realize();
	m_InitialResources.PushBack(pBufferGL);
}

// ----------------------------------------------------------------
// Function:	QueueInitialTexture
// Description:	N/A
// ----------------------------------------------------------------
void FGpuTransferManager_OpenGL::QueueInitialTexture(FGpuTexture* pTexture)
{
	FGpuTexture_OpenGL* pTextureGL = static_cast<FGpuTexture_OpenGL*>(pTexture);
	pTextureGL->Realize();
	m_InitialResources.PushBack(pTextureGL);
}

// ----------------------------------------------------------------
// Function:	SubmitInitialResources
// Description:	Fence queued resource realization performed during admission
// ----------------------------------------------------------------
void FGpuTransferManager_OpenGL::SubmitInitialResources()
{
	if (m_InitialResources.IsEmpty())
		return;

	LInitialBatch Batch;
	Batch.m_Resources = FMove(m_InitialResources);
	Batch.m_Sync = glFenceSync(GL_SYNC_GPU_COMMANDS_COMPLETE, 0);
	F_ASSERT(Batch.m_Sync != nullptr);
	glFlush();
	m_InitialBatches.Push(FMove(Batch));
}

// ----------------------------------------------------------------
// Function:	PollCompletedInitialResources
// Description:	N/A
// ----------------------------------------------------------------
void FGpuTransferManager_OpenGL::PollCompletedInitialResources(FArray<FGpuNativeResource*>& rCompleted)
{
	rCompleted.Append(m_CompletedInitialResources);
	m_CompletedInitialResources.Clear();

	while (m_InitialBatches.IsNonEmpty())
	{
		const LInitialBatch& rBatch = m_InitialBatches.GetFirst();
		const GLenum Status = glClientWaitSync(rBatch.m_Sync, 0, 0);
		if (Status != GL_ALREADY_SIGNALED && Status != GL_CONDITION_SATISFIED)
			break;

		LInitialBatch Batch = m_InitialBatches.Pop();
		glDeleteSync(Batch.m_Sync);
		rCompleted.Append(Batch.m_Resources);
	}
}

// ----------------------------------------------------------------
// Function:	DrainInitialResources
// Description:	N/A
// ----------------------------------------------------------------
void FGpuTransferManager_OpenGL::DrainInitialResources()
{
	glFinish();
	while (m_InitialBatches.IsNonEmpty())
	{
		LInitialBatch Batch = m_InitialBatches.Pop();
		glDeleteSync(Batch.m_Sync);
		m_CompletedInitialResources.Append(Batch.m_Resources);
	}
	m_CompletedInitialResources.Append(m_InitialResources);
	m_InitialResources.Clear();
}

// ----------------------------------------------------------------
// Function:	FlushQueuedUploads
// Description:	Drain deferred uploads on the GL thread
// ----------------------------------------------------------------
void FGpuTransferManager_OpenGL::FlushQueuedUploads()
{
	FArray<LQueuedBufferUpload> LocalBuffers;
	FArray<LQueuedTextureUpload> LocalTextures;
	{
		F_CRITICAL_SECTION_SCOPE(m_Mutex);
		FSwap(LocalBuffers, m_QueuedBufferUploads);
		FSwap(LocalTextures, m_QueuedTextureUploads);
	}

	for (const LQueuedBufferUpload& Upload : LocalBuffers)
	{
		if (Upload.m_bCycle)
			Upload.m_pDest->Orphan();

		Upload.m_pDest->Update(Upload.m_pData, Upload.m_Offset, Upload.m_Size);
	}

	for (const LQueuedTextureUpload& Upload : LocalTextures)
	{
		Upload.m_pDest->Realize();

		if (Upload.m_Width == 0)
			Upload.m_pDest->UpdateData(Upload.m_pData, Upload.m_MipLevel, Upload.m_Layer);
		else
			Upload.m_pDest->UpdateSubData(Upload.m_pData, Upload.m_X, Upload.m_Y, Upload.m_Width, Upload.m_Height, Upload.m_MipLevel, Upload.m_Layer);

		delete[] static_cast<uint8*>(Upload.m_pData);
	}
}
