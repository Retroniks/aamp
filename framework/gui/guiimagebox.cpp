// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guiimagebox.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/rtc.h>
#include <framework/base/file.h>
#include <framework/base/resourcefactory.h>
#include "guirenderadapter.h"
#include "guiimagebox.h"

using namespace NFramework;
using namespace NGui;

FW_RTC_REGISTER(CImageBox);

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Initialize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CImageBox::Initialize()
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetProperties
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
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

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Draw
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CImageBox::Draw()
{
	if (m_Image.IsValidPtr())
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
