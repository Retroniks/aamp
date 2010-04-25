// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guiimagebox.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/class.h>
#include <framework/base/file.h>
#include <framework/render/canvas.h>
#include "guiimagebox.h"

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
void CGTK_ImageBox::SetProperties(const FRegistry<> &Reg)
{
	CGTK_Element::SetProperties(Reg);

	FString Filename;

	Reg.GetValue("Filename", Filename);
	Reg.GetValue("Position", m_Position);

	FBlockFileReader Stream(Filename);

//	m_Texture = CResourceFactory::Load<CTexture>(Stream);
	m_Size = m_Texture->GetDimensions();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Draw
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_ImageBox::Draw()
{
	if (m_Texture.IsValidPtr())
		m_pCanvas->DrawTexture(CCanvasRect(m_Position, m_Position + m_Texture->GetDimensions()), m_Texture, COLOR_WHITE);
}
