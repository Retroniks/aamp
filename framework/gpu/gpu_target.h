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

class FGpuResource;

// ----------------------------------------------------------------
// Class:		FGpuTarget
// Description: N/A
// ----------------------------------------------------------------
class FGpuTarget
{
	F_DISALLOW_COPY_AND_ASSIGN(FGpuTarget);

	struct LDepthAttachment
	{
		FGpuTarget* m_RenderTarget;
		FSharedPtr<FGpuTexture> m_Texture;
	};

public:
	FGpuTarget();
	virtual ~FGpuTarget();

	// Create render target
	void Create(int Width, int Height);
	// Destroy render target
	void Destroy();
	// Attach a texture (color/depth/stencil)
	void AttachTexture(const FSharedPtr<FGpuTexture>&);
	// Attach a texture (color/depth/stencil)
	void AttachTexture(FGpuTextureFormat Format, FGpuTextureFilter Filter, FGpuTextureWrap Clamp, int TextureFlags = 0);

	// Returns render target width
	int GetWidth(int iMipmap = 0) const { return m_Width >> iMipmap; }
	// Returns render target height
	int GetHeight(int iMipmap = 0) const { return m_Height >> iMipmap; }
	// Returns the number of color attachments
	int GetNumColorAttachments() const { return m_nColorAttachments; }
	// Returns render target dimensions
	ivec2 GetDimensions() const { return ivec2(m_Width, m_Height); }
	// Returns the color texture with specified index
	FGpuTexture* GetColorAttachment(int iIndex);
	// Returns the depth texture if available
	FGpuTexture* GetDepthAttachment();

public:
	FGpuResource* m_pResource;

	FSharedPtr<FGpuTexture> m_ColorAttachments[F_RENDER_MAX_COLORATTACHMENTS];
	FSharedPtr<FGpuTexture> m_DepthAttachment;

	int32 m_Width;
	int32 m_Height;
	int32 m_nColorAttachments;
};
