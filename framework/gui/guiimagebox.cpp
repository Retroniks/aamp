// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guiimagebox.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/rtc.h>
#include <framework/base/file.h>
#include <framework/base/resourcefactory.h>
#include <framework/render/canvas.h>
#include "guiimagebox.h"

using namespace NFramework;
using namespace NGui;

F_RTC_REGISTER(CImageBox);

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

	m_Texture = CResourceFactory::Create<CTexture>(Stream);
	m_Size = m_Texture->GetSize();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Draw
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CImageBox::Draw()
{
	if (m_Texture.IsValidPtr())
	{
		CCanvasAttrib Attrib;
		Attrib.SetTexture(m_Texture);
		Attrib.SetBlendMode(RD_BLENDMODE_ALPHABLEND);

		m_pCanvas->DrawRect(Attrib, m_Position, m_Position + m_Texture->GetSize(), ivec2(0, 0), m_Texture->GetSize());
	}
}
