// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: rendertarget.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_RENDERTARGET_H
#define FRAMEWORK_RENDERTARGET_H

#include <framework/base/smartptr.h>
#include "renderdevice.h"
#include "texture.h"

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FRenderTarget
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FRenderTarget
{
	F_CLASS_COPYPROTECT(FRenderTarget);

	enum
	{
		MAX_COLORATTACHMENTS = 8
	};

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
	void AttachTexture(const FTextureSP &);
	// Attach a texture (color/depth/stencil)
	void AttachTexture(ERenderDeviceTexFormat Format, ERenderDeviceTexFilter Filter, ERenderDeviceTexClamp Clamp, int TextureFlags = 0);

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

	FTextureSP m_ColorAttachments[MAX_COLORATTACHMENTS];
	FTextureSP m_DepthAttachment;

	int32 m_Width;
	int32 m_Height;
	int32 m_nColorAttachments;
};

typedef FWeakPtr<FRenderTarget> FRenderTargetWP;
typedef FSharedPtr<FRenderTarget> FRenderTargetSP;

#endif
