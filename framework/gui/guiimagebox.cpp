// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guiimagebox.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/class.h>
#include <framework/base/file.h>
#include <framework/base/resourcefactory.h>
#include <framework/render/canvas.h>
#include "guiimagebox.h"

using namespace NFramework;
using namespace NGui;

F_CLASS_REGISTER(CImageBox);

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
void CImageBox::SetProperties(const CRegistry &Reg)
{
	CElement::SetProperties(Reg);

	CString Filename;

	Reg.GetValue("Filename", Filename);
	Reg.GetValue("Position", m_Position);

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
