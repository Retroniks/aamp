// ----------------------------------------------------------------
// File: label.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include "components.h"

using namespace NFramework;

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CGuiLabel::CGuiLabel(const char *pText, int x, int y)
{
	m_Position.x = x;
	m_Position.y = y;
	m_pText = pText;
}

// ----------------------------------------------------------------
// Name:		DrawText
// Description: None
// ----------------------------------------------------------------
void CGuiLabel::DrawText(const CGuiSkin &Skin)
{
//	NGraphics::SetColor(m_TextColor);

	Skin.GetFont().Print(m_Position.x, m_Position.y, m_pText);
}
