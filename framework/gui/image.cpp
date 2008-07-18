// ----------------------------------------------------------------
// File: image.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/file.h>
#include <framework/base/resourcefactory.h>
#include "components.h"

using namespace NFramework;

// ----------------------------------------------------------------
// Name:		Initialize
// Description: None
// ----------------------------------------------------------------
void CGuiImage::Initialize(const CGuiSkin &Skin)
{
	CBufferedFileReader File("editor/sample.utex");
	m_Image = CResourceFactory::Create<CTexture>(File);
}

// ----------------------------------------------------------------
// Name:		Draw
// Description: None
// ----------------------------------------------------------------
void CGuiImage::Draw(const CGuiSkin &Skin)
{
	if (m_Image)
	{
		int w = m_Image->GetWidth();
		int h = m_Image->GetHeight();
		int x = m_Position.x;
		int y = m_Position.y;

		m_pRenderAdapter->DrawRect(m_Image, x, y, x+w, y+h, 0, 0, w, h);
	}
}
