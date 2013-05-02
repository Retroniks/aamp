// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: gui_imagebox.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/class.h>
#include <framework/base/io/file.h>
#include <framework/graphics/raster/canvas.h>
#include "gui_imagebox.h"

F_CLASS_REGISTER(FGUIImageBox);

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnCreate
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUIImageBox::OnCreate(FGUIRoot* pRoot)
{
	FGUIElement::OnCreate(pRoot);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnProperties
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUIImageBox::OnProperties(const FPropertyTreeHashKey& Properties)
{
	FGUIElement::OnProperties(Properties);

	//FImage Image;
	//FString Filename;

	//Properties.GetValue("FILENAME", Filename);
	//Properties.GetValue("POSITION", m_Position);

	//if (Image.Load(Filename))
	//{
	//	m_Texture.Create(Image, F_RENDER_TEXTURE_FILTER_NEAREST, F_RENDER_TEXTURE_CLAMP_EDGE);
	//	m_Size = m_Texture.GetDimensions();
	//}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnPaint
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUIImageBox::OnPaint(FCanvas* pCanvas)
{
	pCanvas->PaintTextureStretched(FCanvasRect::SizeConstruct(m_Position, m_Texture.GetDimensions()), &m_Texture, F_COLOR_WHITE);
}
