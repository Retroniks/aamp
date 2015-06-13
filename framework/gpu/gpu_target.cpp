// ----------------------------------------------------------------
// File: gpu_target.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include "gpu_target.h"

// ----------------------------------------------------------------
// Function:	FGpuTarget
// Description: N/A
// ----------------------------------------------------------------
FGpuTarget::FGpuTarget()
{
	m_pResource = nullptr;
	m_Width = m_Height = 0;
	m_nColorAttachments = 0;
}

// ----------------------------------------------------------------
// Function:	~FGpuTarget
// Description: N/A
// ----------------------------------------------------------------
FGpuTarget::~FGpuTarget()
{
	Destroy();
}

// ----------------------------------------------------------------
// Function:	Create
// Description: N/A
// ----------------------------------------------------------------
void FGpuTarget::Create(int Width, int Height)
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
void FGpuTarget::Destroy()
{
	if (m_pResource)
	{
		m_pResource->OnDestroy();
		m_pResource = nullptr;
	}

	for (int i = F_GPU_MAX_COLORATTACHMENTS; i--;)
		m_ColorAttachments[i].Reset();

	m_DepthAttachment.Reset();
}

// ----------------------------------------------------------------
// Function:	AttachTexture
// Description: N/A
// ----------------------------------------------------------------
void FGpuTarget::AttachTexture(const FSharedPtr<FGpuTexture>& Texture)
{
	F_ASSERT2(m_Width == Texture->GetWidth() && m_Height == Texture->GetHeight(), "Render target and texture dimensions must match");

	if (Texture->IsDepthTexture())
	{
		F_ASSERT2(m_DepthAttachment == nullptr, "Depth texture already attached");
		m_DepthAttachment = Texture;
	}
	else
	{
		F_ASSERT2(m_nColorAttachments < F_GPU_MAX_COLORATTACHMENTS, "Too many color attachments");
		m_ColorAttachments[m_nColorAttachments++] = Texture;
	}
}

// ----------------------------------------------------------------
// Function:	AttachTexture
// Description: N/A
// ----------------------------------------------------------------
void FGpuTarget::AttachTexture(FGpuTextureFormat Format, FGpuTextureFilter Filter, FGpuTextureWrap Wrap, int TextureFlags)
{
	FSharedPtr<FGpuTexture> Texture(new FGpuTexture);
	Texture->Create(m_Width, m_Height, nullptr, Format, Filter, Wrap, TextureFlags);
	AttachTexture(Texture);
}

// ----------------------------------------------------------------
// Function:	GetColorAttachment
// Description: N/A
// ----------------------------------------------------------------
FGpuTexture* FGpuTarget::GetColorAttachment(int iIndex) const
{
	F_ASSERT(iIndex >= 0 && iIndex < F_GPU_MAX_COLORATTACHMENTS);
	return m_ColorAttachments[iIndex];
}

// ----------------------------------------------------------------
// Function:	GetDepthAttachment
// Description: N/A
// ----------------------------------------------------------------
FGpuTexture* FGpuTarget::GetDepthAttachment() const
{
	return m_DepthAttachment;
}
