// ----------------------------------------------------------------
// File: guibutton.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/classfactory.h>
#include "guirenderadapter.h"
#include "guibutton.h"

using namespace NFramework;
using namespace NGui;

REGISTER_CLASS(CButton);

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CButton::CButton()
{
	m_Size.x = 92;
	m_ClickTextOffset = ivec2(1, 1);
}

// ----------------------------------------------------------------
// Name:		Initialize
// Description: None
// ----------------------------------------------------------------
void CButton::Initialize()
{
	const CPropertyContainer &Container = m_pSkin->GetElementContainer("Button");

	ivec4 ButtonUpRect;
	ivec4 ButtonDownRect;
	ivec2 BorderSize;

	Container.GetValue("ButtonUp", ButtonUpRect);
	Container.GetValue("ButtonDown", ButtonDownRect);
	Container.GetValue("BorderSize", BorderSize);

	m_ButtonUpImage = CSkin::CImage(ButtonUpRect, BorderSize);
	m_ButtonDownImage = CSkin::CImage(ButtonDownRect, BorderSize);

	m_ButtonStatus = 0;
	m_Size.y = m_ButtonUpImage.GetHeight();
}

// ----------------------------------------------------------------
// Name:		SetProperties
// Description: None
// ----------------------------------------------------------------
void CButton::SetProperties(const CPropertyContainer &p)
{
	CElement::SetProperties(p);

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
void CButton::Draw()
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
		m_pRenderAdapter->DrawText(Font, tx+m_ClickTextOffset.x, ty+m_ClickTextOffset.y, m_Text);
	else
		m_pRenderAdapter->DrawText(Font, tx, ty, m_Text);
}

// ----------------------------------------------------------------
// Name:		OnMouseDown
// Description: None
// ----------------------------------------------------------------
bool CButton::OnMouseDown(const NInputKit::CMouseController &Mouse, int Button)
{
	if (Button == NInputKit::MB_LEFT)
		m_ButtonStatus = 1;

	return true;
}

// ----------------------------------------------------------------
// Name:		OnMouseUp
// Description: None
// ----------------------------------------------------------------
bool CButton::OnMouseUp(const NInputKit::CMouseController &, int Button)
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
void CButton::OnMouseEnter(const NInputKit::CMouseController &)
{
}

// ----------------------------------------------------------------
// Name:		OnMouseLeave
// Description: None
// ----------------------------------------------------------------
void CButton::OnMouseLeave(const NInputKit::CMouseController &)
{
	m_ButtonStatus = 0;
}

//////////////////////////////////////////////////////////////////////////

REGISTER_CLASS(CTabButton);

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CTabButton::CTabButton()
{
	m_ClickTextOffset = ivec2(0, 1);
}

// ----------------------------------------------------------------
// Name:		Initialize
// Description: None
// ----------------------------------------------------------------
void NFramework::NGui::CTabButton::Initialize()
{
	const CPropertyContainer &Container = m_pSkin->GetElementContainer("TabButton");

	ivec4 ActiveRect;
	ivec4 InactiveRect;
	ivec2 BorderSize;

	Container.GetValue("Active", ActiveRect);
	Container.GetValue("Inactive", InactiveRect);
	Container.GetValue("BorderSize", BorderSize);

	m_ButtonUpImage = CSkin::CImage(InactiveRect, BorderSize);
	m_ButtonDownImage = CSkin::CImage(ActiveRect, BorderSize);

	m_ButtonStatus = 0;
	m_Size.y = m_ButtonUpImage.GetHeight();
}

// ----------------------------------------------------------------
// Name:		OnMouseDown
// Description: None
// ----------------------------------------------------------------
bool CTabButton::OnMouseDown(const NInputKit::CMouseController &Mouse, int Button)
{
	if (Button == NInputKit::MB_LEFT)
	{
		m_ButtonStatus = 1;
		ClickSignal(CGuiEvent(m_WeakThis.Lock()));
	}

	return true;
}

// ----------------------------------------------------------------
// Name:		OnMouseUp
// Description: None
// ----------------------------------------------------------------
bool CTabButton::OnMouseUp(const NInputKit::CMouseController &, int Button)
{
	return true;
}

// ----------------------------------------------------------------
// Name:		OnMouseEnter
// Description: None
// ----------------------------------------------------------------
void CTabButton::OnMouseEnter(const NInputKit::CMouseController &)
{
}

// ----------------------------------------------------------------
// Name:		OnMouseLeave
// Description: None
// ----------------------------------------------------------------
void CTabButton::OnMouseLeave(const NInputKit::CMouseController &)
{
}
