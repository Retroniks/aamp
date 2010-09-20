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
void CGTK_ImageBox::SetProperties(const FRegistry<>& Reg)
{
	CGTK_Element::SetProperties(Reg);

	FImage Image;
	FString Filename;

	Reg.GetValue("Filename", Filename);
	Reg.GetValue("Position", m_Position);

	if (Image.Load(Filename))
	{
		m_Texture.Create(Image, RD_TEXTURE_FILTER_NEAREST, RD_TEXTURE_CLAMP_EDGE);
		m_Size = m_Texture.GetDimensions();
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnPaint
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_ImageBox::OnPaint(FCanvas* pCanvas)
{
	pCanvas->PaintTexture(FCanvasRect(m_Position, m_Position + m_Texture.GetDimensions()), &m_Texture, F_COLOR_WHITE);
}
