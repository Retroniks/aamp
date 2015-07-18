// ----------------------------------------------------------------
// File: gpu_framebuffer.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/math/vec2.h>
#include <framework/base/types/sharedptr.h>
#include <framework/base/types/uniqueptr.h>
#include "gpu_resource.h"
#include "gpu_types.h"

class FGpuTexture;

// ----------------------------------------------------------------
// Class:		FGpuFramebuffer
// Description: N/A
// ----------------------------------------------------------------
class FGpuFramebuffer : public FGpuResource
{
	F_CLASS_DECLARE(FGpuFramebuffer, FGpuResource);

	FGpuFramebuffer();

public:
	virtual ~FGpuFramebuffer();

	// Create render target
	void Create(int Width, int Height);
	// Destroy render target
	void Destroy();
	// Attach a texture (color/depth/stencil)
	void AttachTexture(const FSharedPtr<FGpuTexture>&);
	// Attach a texture (color/depth/stencil)
	void AttachTexture(FGpuTextureFormat, FGpuTextureFilter, FGpuTextureWrap, int TextureFlags = 0);

	// Returns render target width
	int GetWidth(int iMipmap = 0) const { return m_Width >> iMipmap; }
	// Returns render target height
	int GetHeight(int iMipmap = 0) const { return m_Height >> iMipmap; }
	// Returns the number of color attachments
	int GetNumColorAttachments() const { return m_nColorAttachments; }
	// Returns render target dimensions
	ivec2 GetDimensions() const { return ivec2(m_Width, m_Height); }
	// Returns the color texture with specified index
	FGpuTexture* GetColorAttachment(int iIndex) const;
	// Returns the depth texture if available
	FGpuTexture* GetDepthAttachment() const;

	// Creates a new instance
	static FGpuFramebuffer* New() { return new FGpuFramebuffer; }
	// Creates a new shared pointer instance
	static FSharedPtr<FGpuFramebuffer> NewSharedPtr();
	// Creates a new unique pointer instance
	static FUniquePtr<FGpuFramebuffer, FGpuResourceDeleter> NewUniquePtr();

public:
	FSharedPtr<FGpuTexture> m_ColorAttachments[F_GPU_MAX_COLORATTACHMENTS];
	FSharedPtr<FGpuTexture> m_DepthAttachment;

	int32 m_Width;
	int32 m_Height;
	int32 m_nColorAttachments;
};

typedef FUniquePtr<FGpuFramebuffer, FGpuResourceDeleter> FGpuFramebufferUniquePtr;
