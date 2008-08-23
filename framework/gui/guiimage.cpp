// ----------------------------------------------------------------
// File: guiimage.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/file.h>
#include <framework/base/classfactory.h>
#include <framework/base/resourcefactory.h>
#include "guirenderadapter.h"
#include "guiimage.h"

using namespace NFramework;

REGISTER_CLASS(CGuiImage);

// ----------------------------------------------------------------
// Name:		Initialize
// Description: None
// ----------------------------------------------------------------
void CGuiImage::Initialize(const CGuiSkin *pSkin)
{
}

// ----------------------------------------------------------------
// Name:		SetProperties
// Description: None
// ----------------------------------------------------------------
void CGuiImage::SetProperties(const CPropertyContainer &p)
{
	CGuiElement::SetProperties(p);

	CString Filename;

	p.GetValue("Filename", Filename);
	p.GetValue("Position", m_Position);

	m_Image = CResourceFactory::Create<CTexture>(CBufferedFileReader(Filename));
	m_Size = m_Image->GetSize();
}

// ----------------------------------------------------------------
// Name:		Draw
// Description: None
// ----------------------------------------------------------------
void CGuiImage::Draw(const CGuiSkin *pSkin)
{
	if (m_Image)
	{
		int w = m_Image->GetWidth();
		int h = m_Image->GetHeight();
		int x = m_Position.x;
		int y = m_Position.y;

		m_pRenderAdapter->SetTexture(m_Image);
		m_pRenderAdapter->DrawRect(x, y, x+w, y+h, 0, 0, w, h);
		m_pRenderAdapter->SetTexture(pSkin->GetTexture());
	}
}
