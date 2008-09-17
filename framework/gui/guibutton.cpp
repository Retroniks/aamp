// ----------------------------------------------------------------
// File: guibutton.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/classfactory.h>
#include "guirenderadapter.h"
#include "guibutton.h"

using namespace NFramework;

REGISTER_CLASS(CGuiButton);

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CGuiButton::CGuiButton()
{
	m_Size.x = 92;
}

// ----------------------------------------------------------------
// Name:		Initialize
// Description: None
// ----------------------------------------------------------------
void CGuiButton::Initialize()
{
	const CPropertyContainer &Container = m_pSkin->GetElementContainer("Button");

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
void CGuiButton::SetProperties(const CPropertyContainer &p)
{
	CGuiElement::SetProperties(p);

	p.GetValue("Id", m_Id);
	p.GetValue("Text", m_Text);
	p.GetValue("Size", m_Size);
	p.GetValue("Position", m_Position);

	m_Size.y = m_ButtonUpImage.GetHeight();
}

// ----------------------------------------------------------------
// Name:		Draw
// Description: None
// ----------------------------------------------------------------
void CGuiButton::Draw()
{
	if (m_ButtonStatus)
		m_ButtonDownImage.DrawTiledH(m_pRenderAdapter, ivec2(0, 0), m_Size.x);
	else
		m_ButtonUpImage.DrawTiledH(m_pRenderAdapter, ivec2(0, 0), m_Size.x);

	// Draw text
	const CBitmapFont &Font = m_pSkin->GetFont("Regular");

	int tx = m_Size.x / 2 - Font.GetStringWidth(m_Text) / 2;
	int ty = m_Size.y / 2 - Font.GetCharHeight() / 2;

	if (m_ButtonStatus)
		m_pRenderAdapter->DrawText(Font, tx+1, ty+1, m_Text);
	else
		m_pRenderAdapter->DrawText(Font, tx, ty, m_Text);
}

// ----------------------------------------------------------------
// Name:		OnMouseDown
// Description: None
// ----------------------------------------------------------------
bool CGuiButton::OnMouseDown(const ivec2 &MousePosition, int Button)
{
	if (Button == NInputKit::MB_LEFT)
		m_ButtonStatus = 1;

	return true;
}

// ----------------------------------------------------------------
// Name:		OnMouseUp
// Description: None
// ----------------------------------------------------------------
bool CGuiButton::OnMouseUp(const ivec2 &MousePosition, int Button)
{
	if (Button == NInputKit::MB_LEFT)
	{
		if (m_ButtonStatus)
			ClickSignal(CGuiEvent(m_WeakThis.Lock()));

		m_ButtonStatus = 0;
	}

	return true;
}

// ----------------------------------------------------------------
// Name:		OnMouseEnter
// Description: None
// ----------------------------------------------------------------
void CGuiButton::OnMouseEnter(const NInputKit::CMouseController &)
{
}

// ----------------------------------------------------------------
// Name:		OnMouseLeave
// Description: None
// ----------------------------------------------------------------
void CGuiButton::OnMouseLeave(const NInputKit::CMouseController &)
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
// Name:		OnMouseDown
// Description: None
// ----------------------------------------------------------------
bool CGuiSwitchButton::OnMouseDown(const ivec2 &MousePosition, int Button)
{
	if (Button == NInputKit::MB_LEFT)
	{
		m_ButtonStatus = 1;
		//PostEvent(0, 0);
	}

	return true;
}

// ----------------------------------------------------------------
// Name:		OnMouseUp
// Description: None
// ----------------------------------------------------------------
bool CGuiSwitchButton::OnMouseUp(const ivec2 &MousePosition, int Button)
{
	return true;
}

// ----------------------------------------------------------------
// Name:		OnMouseEnter
// Description: None
// ----------------------------------------------------------------
void CGuiSwitchButton::OnMouseEnter(const NInputKit::CMouseController &)
{
}

// ----------------------------------------------------------------
// Name:		OnMouseLeave
// Description: None
// ----------------------------------------------------------------
void CGuiSwitchButton::OnMouseLeave(const NInputKit::CMouseController &)
{
}
