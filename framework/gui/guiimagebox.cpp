// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guiimagebox.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/class.h>
#include <framework/base/io/file.h>
#include <framework/render/canvas.h>
#include "guiimagebox.h"

F_CLASS_REGISTER(FGTKImageBox);

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnCreate
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGTKImageBox::OnCreate(FGTKRoot* pRoot)
{
	FGTKElement::OnCreate(pRoot);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnProperties
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGTKImageBox::OnProperties(const FPropertyTree<>& Reg)
{
	FGTKElement::OnProperties(Reg);

	FImage Image;
	FString Filename;

	Reg.GetValue("Filename", Filename);
	Reg.GetValue("Position", m_Position);

	if (Image.Load(Filename))
	{
		m_Texture.Create(Image, F_RENDER_TEXTURE_FILTER_NEAREST, F_RENDER_TEXTURE_CLAMP_EDGE);
		m_Size = m_Texture.GetDimensions();
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnPaint
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGTKImageBox::OnPaint(FCanvas* pCanvas)
{
	pCanvas->PaintTexture(FCanvasRect(m_Position, m_Position + m_Texture.GetDimensions()), &m_Texture, F_COLOR_WHITE);
}
