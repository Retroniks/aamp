// ----------------------------------------------------------------
// File: gpu_target.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include "gpu_target.h"

// ----------------------------------------------------------------
// Function:	FGPUTarget
// Description: N/A
// ----------------------------------------------------------------
FGPUTarget::FGPUTarget()
{
	m_pResource = nullptr;
	m_Width = m_Height = 0;
	m_nColorAttachments = 0;
}

// ----------------------------------------------------------------
// Function:	~FGPUTarget
// Description: N/A
// ----------------------------------------------------------------
FGPUTarget::~FGPUTarget()
{
	Destroy();
}

// ----------------------------------------------------------------
// Function:	Create
// Description: N/A
// ----------------------------------------------------------------
void FGPUTarget::Create(int Width, int Height)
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
void FGPUTarget::Destroy()
{
	if (m_pResource)
	{
		m_pResource->OnDestroy();
		m_pResource = nullptr;
	}

	for (int i = F_RENDER_MAX_COLORATTACHMENTS; i--;)
		m_ColorAttachments[i].Reset();

	m_DepthAttachment.Reset();
}

// ----------------------------------------------------------------
// Function:	AttachTexture
// Description: N/A
// ----------------------------------------------------------------
void FGPUTarget::AttachTexture(const FSharedPtr<FGPUTexture>& Texture)
{
	F_ASSERT2(m_Width == Texture->GetWidth() && m_Height == Texture->GetHeight(), "Render target and texture dimensions must match");

	if (Texture->IsDepthTexture())
	{
		F_ASSERT2(m_DepthAttachment == nullptr, "Depth texture already attached");
		m_DepthAttachment = Texture;
	}
	else
	{
		F_ASSERT2(m_nColorAttachments < F_RENDER_MAX_COLORATTACHMENTS, "Too many color attachments");
		m_ColorAttachments[m_nColorAttachments++] = Texture;
	}
}

// ----------------------------------------------------------------
// Function:	AttachTexture
// Description: N/A
// ----------------------------------------------------------------
void FGPUTarget::AttachTexture(FGPUTextureFormat Format, FGPUTextureFilter Filter, FGPUTextureWrap Clamp, int TextureFlags)
{
	FSharedPtr<FGPUTexture> Texture(new FGPUTexture);
	Texture->Create(m_Width, m_Height, nullptr, Format, Filter, Clamp, TextureFlags);
	AttachTexture(Texture);
}

// ----------------------------------------------------------------
// Function:	GetColorAttachment
// Description: N/A
// ----------------------------------------------------------------
FGPUTexture* FGPUTarget::GetColorAttachment(int iIndex)
{
	F_ASSERT(iIndex >= 0 && iIndex < F_RENDER_MAX_COLORATTACHMENTS);
	return m_ColorAttachments[iIndex];
}

// ----------------------------------------------------------------
// Function:	GetDepthAttachment
// Description: N/A
// ----------------------------------------------------------------
FGPUTexture* FGPUTarget::GetDepthAttachment()
{
	return m_DepthAttachment;
}
