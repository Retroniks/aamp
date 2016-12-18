// ----------------------------------------------------------------
// File: gpu_framebuffer.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include "gpu_framebuffer.h"
#include "gpu_texture.h"

// ----------------------------------------------------------------
// Function:	FGpuFramebuffer
// Description: N/A
// ----------------------------------------------------------------
FGpuFramebuffer::FGpuFramebuffer()
{
	m_Width = m_Height = 0;
	m_nColorAttachments = 0;
}

// ----------------------------------------------------------------
// Function:	~FGpuFramebuffer
// Description: N/A
// ----------------------------------------------------------------
FGpuFramebuffer::~FGpuFramebuffer()
{
	Destroy();
}

// ----------------------------------------------------------------
// Function:	Create
// Description: N/A
// ----------------------------------------------------------------
void FGpuFramebuffer::Create(int Width, int Height)
{
	Destroy();

	m_Width = Width;
	m_Height = Height;
	m_nColorAttachments = 0;
}

// ----------------------------------------------------------------
// Function:	Destroy
// Description: N/A
// ----------------------------------------------------------------
void FGpuFramebuffer::Destroy()
{
	delete m_pApiResource.Exchange(nullptr);

	for (int i = F_GPU_MAX_COLORATTACHMENTS; i--;)
		m_ColorAttachments[i].Reset();

	m_DepthAttachment.Reset();
}

// ----------------------------------------------------------------
// Function:	AttachTexture
// Description: N/A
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
		F_ASSERT_MSG(m_nColorAttachments < F_GPU_MAX_COLORATTACHMENTS, "Too many color attachments");
		m_ColorAttachments[m_nColorAttachments++] = Texture;
	}
}

// ----------------------------------------------------------------
// Function:	AttachTexture
// Description: N/A
// ----------------------------------------------------------------
void FGpuFramebuffer::AttachTexture(FGpuTextureFormat Format, FGpuTextureFilter Filter, FGpuTextureWrap Wrap, int TextureFlags)
{
	FSharedPtr<FGpuTexture> Texture = FGpuTexture::NewSharedPtr();
	Texture->Create(m_Width, m_Height, nullptr, Format, Filter, Wrap, TextureFlags);
	AttachTexture(Texture);
}

// ----------------------------------------------------------------
// Function:	GetColorAttachment
// Description: N/A
// ----------------------------------------------------------------
FGpuTexture* FGpuFramebuffer::GetColorAttachment(int iIndex) const
{
	F_ASSERT(iIndex >= 0 && iIndex < F_GPU_MAX_COLORATTACHMENTS);
	return m_ColorAttachments[iIndex];
}

// ----------------------------------------------------------------
// Function:	GetDepthAttachment
// Description: N/A
// ----------------------------------------------------------------
FGpuTexture* FGpuFramebuffer::GetDepthAttachment() const
{
	return m_DepthAttachment;
}

// ----------------------------------------------------------------
// Function:	NewSharedPtr
// Description: N/A
// ----------------------------------------------------------------
FSharedPtr<FGpuFramebuffer> FGpuFramebuffer::NewSharedPtr()
{
	FSharedPtr<FGpuFramebuffer> Shared(new FGpuFramebuffer, FGpuResourceDeleter());
	Shared->ClassConstruct(Shared);
	return Shared;
}

// ----------------------------------------------------------------
// Function:	NewUniquePtr
// Description: N/A
// ----------------------------------------------------------------
FUniquePtr<FGpuFramebuffer, FGpuResourceDeleter> FGpuFramebuffer::NewUniquePtr()
{
	return FGpuFramebufferUniquePtr(new FGpuFramebuffer);
}
