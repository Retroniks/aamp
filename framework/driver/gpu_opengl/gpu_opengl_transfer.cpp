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
	Upload.m_MipLevel = MipLevel;
	Upload.m_Layer = Layer;
	m_QueuedTextureUploads.PushBack(Upload);
}

// ----------------------------------------------------------------
// Function:	FlushQueuedUploads
// Description:	Drain deferred uploads on the GL thread
// ----------------------------------------------------------------
void FGpuTransferManager_OpenGL::FlushQueuedUploads()
{
	for (const LQueuedBufferUpload& Upload : m_QueuedBufferUploads)
	{
		if (Upload.m_bCycle)
			Upload.m_pDest->Orphan();

		Upload.m_pDest->Update(Upload.m_pData, Upload.m_Offset, Upload.m_Size);
	}
	m_QueuedBufferUploads.Clear();

	for (const LQueuedTextureUpload& Upload : m_QueuedTextureUploads)
	{
		Upload.m_pDest->UpdateData(Upload.m_pData, Upload.m_MipLevel, Upload.m_Layer);
		delete[] reinterpret_cast<const uint8*>(Upload.m_pData);
	}
	m_QueuedTextureUploads.Clear();
}
