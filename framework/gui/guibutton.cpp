// ----------------------------------------------------------------
// File: guibutton.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/classfactory.h>
#include "guirenderadapter.h"
#include "components.h"

using namespace NFramework;

REGISTER_CLASS(CGuiWindow);

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CGuiButton::CGuiButton()
{
	m_Size.x = 92;
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CGuiButton::CGuiButton(const char *pText, int x, int y, int w)
{
	m_Position.x = x;
	m_Position.y = y;
	m_Size.x = w;
	m_Text = pText;
}

// ----------------------------------------------------------------
// Name:		Initialize
// Description: None
// ----------------------------------------------------------------
void CGuiButton::Initialize(const CGuiSkin &Skin)
{
	const CPropertyContainer &Container = Skin.GetElementContainer("Button");

	ivec4 ButtonUpRect;
	ivec4 ButtonDownRect;
	ivec2 BorderSize;

	Container.GetValue("ButtonUp", ButtonUpRect);
	Container.GetValue("ButtonDown", ButtonDownRect);
	Container.GetValue("BorderSize", BorderSize);

	m_ButtonUpImage = CGuiSkin::CImage(ButtonUpRect, BorderSize);
	m_ButtonDownImage = CGuiSkin::CImage(ButtonDownRect, BorderSize);

	m_ButtonStatus = 0;
	m_Size.y = m_ButtonUpImage.GetHeight();
}

// ----------------------------------------------------------------
// Name:		SetProperties
// Description: None
// ----------------------------------------------------------------
void CGuiButton::SetProperties(const CPropertyContainer &pc)
{
	pc.GetValue("Text", m_Text);
	pc.GetValue("Size", m_Size);
	pc.GetValue("Position", m_Position);

	m_Size.y = m_ButtonUpImage.GetHeight();
}

// ----------------------------------------------------------------
// Name:		Draw
// Description: None
// ----------------------------------------------------------------
void CGuiButton::Draw(const CGuiSkin &Skin)
{
	if (m_ButtonStatus)
		m_ButtonDownImage.DrawTiledH(m_pRenderAdapter, m_Position, m_Size.x);
	else
		m_ButtonUpImage.DrawTiledH(m_pRenderAdapter, m_Position, m_Size.x);
}

// ----------------------------------------------------------------
// Name:		DrawText
// Description: None
// ----------------------------------------------------------------
void CGuiButton::DrawText(const CGuiSkin &Skin)
{
	const CBitmapFont &Font = Skin.GetFont();

	int tx = m_Position.x + m_Size.x / 2 - Font.GetStringWidth(m_Text) / 2;
	int ty = m_Position.y + m_Size.y / 2 - Font.GetCharHeight() / 2;

	if (m_ButtonStatus)
		m_pRenderAdapter->DrawText(Font, tx+1, ty+1, m_Text);
	else
		m_pRenderAdapter->DrawText(Font, tx, ty, m_Text);
}

// ----------------------------------------------------------------
// Name:		OnMouseDown
// Description: None
// ----------------------------------------------------------------
void CGuiButton::OnMouseDown(const ivec2 &MousePosition, int Button)
{
	if (Button == 0)
		m_ButtonStatus = 1;
}

// ----------------------------------------------------------------
// Name:		OnMouseUp
// Description: None
// ----------------------------------------------------------------
void CGuiButton::OnMouseUp(const ivec2 &MousePosition, int Button)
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
void CGuiButton::OnMouseEnter()
{
}

// ----------------------------------------------------------------
// Name:		OnMouseLeave
// Description: None
// ----------------------------------------------------------------
void CGuiButton::OnMouseLeave()
{
	m_ButtonStatus = 0;
}



// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CGuiSwitchButton::CGuiSwitchButton()
{
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CGuiSwitchButton::CGuiSwitchButton(const char *pText, int x, int y, int w) : CGuiButton(pText, x, y, w)
{
}

// ----------------------------------------------------------------
// Name:		OnMouseDown
// Description: None
// ----------------------------------------------------------------
void CGuiSwitchButton::OnMouseDown(const ivec2 &MousePosition, int Button)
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
void CGuiSwitchButton::OnMouseUp(const ivec2 &MousePosition, int Button)
{
}

// ----------------------------------------------------------------
// Name:		OnMouseEnter
// Description: None
// ----------------------------------------------------------------
void CGuiSwitchButton::OnMouseEnter()
{
}

// ----------------------------------------------------------------
// Name:		OnMouseLeave
// Description: None
// ----------------------------------------------------------------
void CGuiSwitchButton::OnMouseLeave()
{
}
