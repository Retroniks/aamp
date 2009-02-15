// ----------------------------------------------------------------
// File: guiimagebox.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/file.h>
#include <framework/base/classfactory.h>
#include <framework/base/resourcefactory.h>
#include "guirenderadapter.h"
#include "guiimagebox.h"

using namespace NFramework;
using namespace NGui;

FW_REGISTER_CLASS(CImageBox);

// ----------------------------------------------------------------
// Name:		Initialize
// Description: None
// ----------------------------------------------------------------
void CImageBox::Initialize()
{
}

// ----------------------------------------------------------------
// Name:		SetProperties
// Description: None
// ----------------------------------------------------------------
void CImageBox::SetProperties(const CPropertyContainer &p)
{
	CElement::SetProperties(p);

	CString Filename;

	p.GetValue("Filename", Filename);
	p.GetValue("Position", m_Position);

	CBufferedFileReader Stream(Filename);

	m_Image = CResourceFactory::Create<CTexture>(Stream);
	m_Size = m_Image->GetSize();
}

// ----------------------------------------------------------------
// Name:		Draw
// Description: None
// ----------------------------------------------------------------
void CImageBox::Draw()
{
	if (m_Image)
	{
		int w = m_Image->GetWidth();
		int h = m_Image->GetHeight();
		int x = m_Position.x;
		int y = m_Position.y;

		m_pRenderAdapter->SetAlphaBlend(true);
		m_pRenderAdapter->SetTexture(m_Image);
		m_pRenderAdapter->DrawRect(x, y, x+w, y+h, 0, 0, w, h);
		m_pRenderAdapter->SetTexture(m_pSkin->GetTexture());
		m_pRenderAdapter->SetAlphaBlend(false);
	}
}
