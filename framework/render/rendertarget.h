// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: rendertarget.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/base/adt/smartptr.h>
#include "renderdrv.h"
#include "texture.h"

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FRenderTarget
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FRenderTarget
{
	F_CLASS_COPYPROTECT(FRenderTarget);

	struct LDepthAttachment
	{
		FRenderTarget* m_RenderTarget;
		FSharedPtr<FTexture> m_Texture;
	};

public:
	FRenderTarget();
	virtual ~FRenderTarget();

	// Create render target
	void Create(int Width, int Height);
	// Destroy render target
	void Destroy();
	// Attach a texture (color/depth/stencil)
	void AttachTexture(const FTextureSP&);
	// Attach a texture (color/depth/stencil)
	void AttachTexture(ERenderDriverTexFormat Format, ERenderDriverTexFilter Filter, ERenderDriverTexClamp Clamp, int TextureFlags = 0);

	// Returns render target width
	int GetWidth() const { return m_Width; }
	// Returns render target height
	int GetHeight() const { return m_Height; }
	// Returns the number of color attachments
	int GetNumColorAttachments() const { return m_nColorAttachments; }
	// Returns render target dimensions
	ivec2 GetDimensions() const { return ivec2(m_Width, m_Height); }
	// Returns the color texture with specified index
	FTexture* GetColorAttachment(int iIndex);
	// Returns the depth texture if available
	FTexture* GetDepthAttachment();

public:
	FRenderResource F_ALIGN(4)* m_pHandle;

	FTextureSP m_ColorAttachments[RD_MAX_COLORATTACHMENTS];
	FTextureSP m_DepthAttachment;

	int32 m_Width;
	int32 m_Height;
	int32 m_nColorAttachments;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FRenderTargetInfo
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
struct FRenderTargetInfo
{
	// Sets the mipmap level to render to
	int16 m_ColorAttachmentMipLevel[RD_MAX_COLORATTACHMENTS];
};

typedef FWeakPtr<FRenderTarget> FRenderTargetWP;
typedef FSharedPtr<FRenderTarget> FRenderTargetSP;
