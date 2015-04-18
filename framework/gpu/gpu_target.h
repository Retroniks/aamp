// ----------------------------------------------------------------
// File: gpu_target.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/math/vec2.h>
#include <framework/base/types/sharedptr.h>
#include "gpu_types.h"
#include "gpu_texture.h"

class FGPUResource;

// ----------------------------------------------------------------
// Class:		FGPUTarget
// Description: N/A
// ----------------------------------------------------------------
class FGPUTarget
{
	F_DISALLOW_COPY_AND_ASSIGN(FGPUTarget);

	struct LDepthAttachment
	{
		FGPUTarget* m_RenderTarget;
		FSharedPtr<FGPUTexture> m_Texture;
	};

public:
	FGPUTarget();
	virtual ~FGPUTarget();

	// Create render target
	void Create(int Width, int Height);
	// Destroy render target
	void Destroy();
	// Attach a texture (color/depth/stencil)
	void AttachTexture(const FSharedPtr<FGPUTexture>&);
	// Attach a texture (color/depth/stencil)
	void AttachTexture(FGPUTextureFormat Format, FGPUTextureFilter Filter, FGPUTextureWrap Clamp, int TextureFlags = 0);

	// Returns render target width
	int GetWidth(int iMipmap = 0) const { return m_Width >> iMipmap; }
	// Returns render target height
	int GetHeight(int iMipmap = 0) const { return m_Height >> iMipmap; }
	// Returns the number of color attachments
	int GetNumColorAttachments() const { return m_nColorAttachments; }
	// Returns render target dimensions
	ivec2 GetDimensions() const { return ivec2(m_Width, m_Height); }
	// Returns the color texture with specified index
	FGPUTexture* GetColorAttachment(int iIndex);
	// Returns the depth texture if available
	FGPUTexture* GetDepthAttachment();

public:
	FGPUResource* m_pResource;

	FSharedPtr<FGPUTexture> m_ColorAttachments[F_RENDER_MAX_COLORATTACHMENTS];
	FSharedPtr<FGPUTexture> m_DepthAttachment;

	int32 m_Width;
	int32 m_Height;
	int32 m_nColorAttachments;
};
