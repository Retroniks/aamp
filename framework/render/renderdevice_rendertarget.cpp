// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: renderdevice_rendertarget.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include "renderdriver.h"
#include "rendertarget.h"

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FRenderTarget
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FRenderTarget::FRenderTarget()
{
	m_pHandle = 0x0;
	m_Width = m_Height = 0;
	m_nColorAttachments = 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	~FRenderTarget
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FRenderTarget::~FRenderTarget()
{
	Destroy();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Create
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FRenderTarget::Create(int Width, int Height)
{
	Destroy();

	m_Width = Width;
	m_Height = Height;
	m_nColorAttachments = 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Destroy
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FRenderTarget::Destroy()
{
	if (m_pHandle)
	{
		m_pHandle->OnDestroy();
		m_pHandle = 0x0;
	}

	for (int i = RD_MAX_COLORATTACHMENTS; i--;)
		m_ColorAttachments[i].Reset();

	m_DepthAttachment.Reset();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AttachTexture
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FRenderTarget::AttachTexture(const FTextureSP& Texture)
{
	F_ASSERT2(m_Width == Texture->GetWidth() && m_Height == Texture->GetHeight(), "Render target and texture dimensions must match");

	if (Texture->IsDepthTexture())
	{
		F_ASSERT2(m_DepthAttachment == 0x0, "Depth texture already attached");
		m_DepthAttachment = Texture;
	}
	else
	{
		F_ASSERT2(m_nColorAttachments < RD_MAX_COLORATTACHMENTS, "Too many color attachments");
		m_ColorAttachments[m_nColorAttachments++] = Texture;
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AttachTexture
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FRenderTarget::AttachTexture(ERenderDriverTexFormat Format, ERenderDriverTexFilter Filter, ERenderDriverTexClamp Clamp, int TextureFlags)
{
	FTextureSP Texture(FNew FTexture);
	Texture->Create(m_Width, m_Height, 0x0, Format, Filter, Clamp, TextureFlags);
	AttachTexture(Texture);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetColorAttachment
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FTexture* FRenderTarget::GetColorAttachment(int iIndex)
{
	F_ASSERT(iIndex >= 0 && iIndex < RD_MAX_COLORATTACHMENTS);
	return m_ColorAttachments[iIndex];
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetDepthAttachment
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FTexture* FRenderTarget::GetDepthAttachment()
{
	return m_DepthAttachment;
}
