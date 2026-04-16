// ----------------------------------------------------------------
// File: gpu_framebuffer.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include "gpu_framebuffer.h"
#include "gpu_texture.h"
#include "gpu_context.h"

// ----------------------------------------------------------------
// Function:	~FGpuFramebuffer
// Description:	N/A
// ----------------------------------------------------------------
FGpuFramebuffer::~FGpuFramebuffer()
{
	Destroy();
}

// ----------------------------------------------------------------
// Function:	Create
// Description:	N/A
// ----------------------------------------------------------------
void FGpuFramebuffer::Create(FGpuContext* pContext, int Width, int Height)
{
	F_ASSERT(Width > 0 && Width < F_GPU_MAX_TEXTURE_SIZE && Height > 0 && Height < F_GPU_MAX_TEXTURE_SIZE);

	Destroy();

	m_pContext = pContext;
	m_Width = uint16(Width);
	m_Height = uint16(Height);
	m_nColorAttachments = 0;
}

// ----------------------------------------------------------------
// Function:	Destroy
// Description:	N/A
// ----------------------------------------------------------------
void FGpuFramebuffer::Destroy()
{
	ReleaseApiResource();

	for (int i = F_GPU_MAX_COLOR_ATTACHMENTS; i--;)
		m_ColorAttachments[i].Reset();

	m_DepthAttachment.Reset();
}

// ----------------------------------------------------------------
// Function:	AttachTexture
// Description:	N/A
// ----------------------------------------------------------------
void FGpuFramebuffer::AttachTexture(const FSharedPtr<FGpuTexture>& Texture)
{
	F_ASSERT_MSG(m_Width == Texture->GetWidth() && m_Height == Texture->GetHeight(), "Render target and texture dimensions must match");

	if (Texture->IsDepthTexture())
	{
		F_ASSERT_MSG(m_DepthAttachment == nullptr, "Depth texture already attached");
		m_DepthAttachment = Texture;
	}
	else
	{
		F_ASSERT_MSG(m_nColorAttachments < F_GPU_MAX_COLOR_ATTACHMENTS, "Too many color attachments");
		m_ColorAttachments[m_nColorAttachments++] = Texture;
	}
}

// ----------------------------------------------------------------
// Function:	AttachTexture
// Description:	N/A
// ----------------------------------------------------------------
void FGpuFramebuffer::AttachTexture(FGpuTextureFormat Format, int TextureFlags)
{
	F_ASSERT(m_pContext != nullptr);

	FGpuTextureDesc Desc;
	Desc.m_Width = m_Width;
	Desc.m_Height = m_Height;
	Desc.m_Format = Format;
	Desc.m_Flags = FTruncateCast<uint16>(TextureFlags);

	FSharedPtr<FGpuTexture> Texture(m_pContext->CreateTexture(Desc));
	AttachTexture(Texture);
}

// ----------------------------------------------------------------
// Function:	GetColorAttachment
// Description:	N/A
// ----------------------------------------------------------------
FGpuTexture* FGpuFramebuffer::GetColorAttachment(int iIndex) const
{
	F_ASSERT(iIndex >= 0 && iIndex < F_GPU_MAX_COLOR_ATTACHMENTS);
	return m_ColorAttachments[iIndex];
}

// ----------------------------------------------------------------
// Function:	GetDepthAttachment
// Description:	N/A
// ----------------------------------------------------------------
FGpuTexture* FGpuFramebuffer::GetDepthAttachment() const
{
	return m_DepthAttachment;
}
