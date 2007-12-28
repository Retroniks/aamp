// ----------------------------------------------------------------
// File: button.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/graphics/graphics.h>
#include "components.h"

using namespace NFramework;

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CButton::CButton()
{
	m_Size.x = 92;
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CButton::CButton(const char *pText, int x, int y, int w)
{
	m_Position.x = x;
	m_Position.y = y;
	m_Size.x = w;
	m_pText = pText;
}

// ----------------------------------------------------------------
// Name:		Initialize
// Description: None
// ----------------------------------------------------------------
void CButton::Initialize(const CSkin &Skin)
{
	m_pComponent = Skin.GetComponent("button");

	m_ButtonStatus = 0;

	if (m_pComponent)
		m_Size.y = m_pComponent->GetHeight();
}

// ----------------------------------------------------------------
// Name:		Draw
// Description: None
// ----------------------------------------------------------------
void CButton::Draw(const CSkin &Skin)
{
	//Skin.DrawTiledComponentH(m_pComponent, m_ButtonStatus, m_Position, m_Size.x);
}

// ----------------------------------------------------------------
// Name:		DrawText
// Description: None
// ----------------------------------------------------------------
void CButton::DrawText(const CSkin &Skin)
{
	NGraphics::SetColor(m_TextColor);

	int tx = m_Position.x + m_Size.x / 2 - Skin.GetFont().GetStringWidth(m_pText) / 2;
	int ty = m_Position.y + m_Size.y / 2 - Skin.GetFont().GetCharHeight() / 2 - 1;

	if (m_ButtonStatus)
		Skin.GetFont().Print(tx+1, ty+1, m_pText);
	else
		Skin.GetFont().Print(tx, ty, m_pText);
}

// ----------------------------------------------------------------
// Name:		OnMouseDown
// Description: None
// ----------------------------------------------------------------
void CButton::OnMouseDown(const ivec2 &MousePosition, int Button)
{
	if (Button == 0)
		m_ButtonStatus = 1;
}

// ----------------------------------------------------------------
// Name:		OnMouseUp
// Description: None
// ----------------------------------------------------------------
void CButton::OnMouseUp(const ivec2 &MousePosition, int Button)
{
	if (Button != 0)
		return;

	if (m_ButtonStatus)
		PostEvent(0, 0);

	m_ButtonStatus = 0;
}

// ----------------------------------------------------------------
// Name:		OnMouseEnter
// Description: None
// ----------------------------------------------------------------
void CButton::OnMouseEnter()
{
}

// ----------------------------------------------------------------
// Name:		OnMouseLeave
// Description: None
// ----------------------------------------------------------------
void CButton::OnMouseLeave()
{
	m_ButtonStatus = 0;
}



// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CSwitchButton::CSwitchButton()
{
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CSwitchButton::CSwitchButton(const char *pText, int x, int y, int w) : CButton(pText, x, y, w)
{
}

// ----------------------------------------------------------------
// Name:		OnMouseDown
// Description: None
// ----------------------------------------------------------------
void CSwitchButton::OnMouseDown(const ivec2 &MousePosition, int Button)
{
	if (Button == 0)
	{
		m_ButtonStatus = 1;
		PostEvent(0, 0);
	}
}

// ----------------------------------------------------------------
// Name:		OnMouseUp
// Description: None
// ----------------------------------------------------------------
void CSwitchButton::OnMouseUp(const ivec2 &MousePosition, int Button)
{
}

// ----------------------------------------------------------------
// Name:		OnMouseEnter
// Description: None
// ----------------------------------------------------------------
void CSwitchButton::OnMouseEnter()
{
}

// ----------------------------------------------------------------
// Name:		OnMouseLeave
// Description: None
// ----------------------------------------------------------------
void CSwitchButton::OnMouseLeave()
{
}
