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


F_CLASS_REGISTER(CGTK_ImageBox);

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Initialize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_ImageBox::Initialize()
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetProperties
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_ImageBox::SetProperties(const CRegistry &Reg)
{
	CGTK_Element::SetProperties(Reg);

	CString Filename;

	Reg.GetValue("Filename", Filename);
	Reg.GetValue("Position", m_Position);

	CBlockFileReader Stream(Filename);

	m_Texture = CResourceFactory::Load<CTexture>(Stream);
	m_Size = m_Texture->GetSize();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Draw
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_ImageBox::Draw()
{
	if (m_Texture.IsValidPtr())
		m_pCanvas->DrawTexture(CCanvasRect(m_Position, m_Position + m_Texture->GetSize()), m_Texture, COLOR_WHITE);
}
