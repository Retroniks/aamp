// ----------------------------------------------------------------
// File: label.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/graphics/graphicsdevice.h>
#include "components.h"

using namespace NFramework;

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CLabel::CLabel(const char *pText, int x, int y)
{
	m_Position.x = x;
	m_Position.y = y;
	m_pText = pText;
}

// ----------------------------------------------------------------
// Name:		DrawText
// Description: None
// ----------------------------------------------------------------
void CLabel::DrawText(const CGuiSkin &Skin)
{
	NGraphics::SetColor(m_TextColor);

	Skin.GetFont().Print(m_Position.x, m_Position.y, m_pText);
}
