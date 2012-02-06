// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guilabel.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/class.h>
#include <framework/render/canvas.h>
#include "guilabel.h"

F_CLASS_REGISTER(FGTKLabel);

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnProperties
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGTKLabel::OnProperties(const FPropertyTree<>& Properties)
{
	FGTKElement::OnProperties(Properties);

	Properties.GetValue("Text", m_Text);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnPaint
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGTKLabel::OnPaint(FCanvas* pCanvas)
{
	FFont* pFont = m_pSkin->GetFont(GTK_FONT_DEFAULT);

	pCanvas->PaintText(pFont, ivec2(0, 0), F_COLOR_BLACK, m_Text, GetDefaultFontSize());
}
