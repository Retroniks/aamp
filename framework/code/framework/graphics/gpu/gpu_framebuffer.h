// ----------------------------------------------------------------
// File: gpu_framebuffer.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/math/vec2.h>
#include <framework/base/types/sharedptr.h>
#include "gpu_resource.h"
#include "gpu_types.h"

class FGpuContext;
class FGpuTexture;

// ----------------------------------------------------------------
// Class:		FGpuFramebuffer
// Description:	N/A
// ----------------------------------------------------------------
class FGpuFramebuffer : public FGpuProxyResource
{
public:
	FGpuFramebuffer() = default;
	virtual ~FGpuFramebuffer();

	// Create render target
	void Create(FGpuContext* pContext, int Width, int Height);
	// Destroy render target
	void Destroy();
	// Attach a texture (color/depth/stencil)
	void AttachTexture(const FSharedPtr<FGpuTexture>&);
	// Create and attach a texture (color/depth/stencil). Texture flags refers to FGpuTextureFlag
	void AttachTexture(FGpuTextureFormat, int TextureFlags = 0);

	// Returns render target width
	int GetWidth() const { return m_Width; }
	// Returns render target height
	int GetHeight() const { return m_Height; }
	// Returns render target width at a specific mip level, clamped to minimum 1
	int GetMipWidth(int MipLevel) const { return FMax(1, m_Width >> MipLevel); }
	// Returns render target height at a specific mip level, clamped to minimum 1
	int GetMipHeight(int MipLevel) const { return FMax(1, m_Height >> MipLevel); }
	// Returns the number of color attachments
	int GetNumColorAttachments() const { return m_nColorAttachments; }
	// Returns render target dimensions
	ivec2 GetDimensions() const { return ivec2(m_Width, m_Height); }
	// Returns the color texture with specified index
	FGpuTexture* GetColorAttachment(int iIndex) const;
	// Returns the depth texture if available
	FGpuTexture* GetDepthAttachment() const;
	// Returns the shared depth texture reference if available
	const FSharedPtr<FGpuTexture>& GetDepthAttachmentRef() const { return m_DepthAttachment; }

private:
	// Color attachments
	FSharedPtr<FGpuTexture> m_ColorAttachments[F_GPU_MAX_COLOR_ATTACHMENTS];
	// Depth/stencil attachment
	FSharedPtr<FGpuTexture> m_DepthAttachment;
	// Framebuffer width
	uint16 m_Width = 0;
	// Framebuffer height
	uint16 m_Height = 0;
	// Number of color attachments
	uint16 m_nColorAttachments = 0;
};
