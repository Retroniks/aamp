// ----------------------------------------------------------------
// File: guiarrowbutton.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------
#ifdef FIXME
#include "components.h"

using namespace NFramework;

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CGuiArrowButton::CGuiArrowButton()
{
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CGuiArrowButton::CGuiArrowButton(int x, int y)
{
	m_Position.x = x;
	m_Position.y = y;
}

// ----------------------------------------------------------------
// Name:		Initialize
// Description: None
// ----------------------------------------------------------------
void CGuiArrowButton::Initialize(const CGuiSkin *pSkin)
{
	m_pElement = pSkin->GetElement("arrowbutton");

	m_ButtonStatus = 0;

	if (m_pElement)
	{
		m_Size.x = m_pElement->GetWidth(0) + m_pElement->GetWidth(1);
		m_Size.y = m_pElement->GetHeight(0);
	}
}

// ----------------------------------------------------------------
// Name:		Draw
// Description: None
// ----------------------------------------------------------------
void CGuiArrowButton::Draw(const CGuiSkin *pSkin)
{
	//pSkin->DrawElement(m_pElement, m_ButtonStatus == 1 ? 1 : 0, m_Position);
	//pSkin->DrawElement(m_pElement, m_ButtonStatus == 2 ? 3 : 2, m_Position.x + m_pElement->GetWidth(0), m_Position.y);
}

// ----------------------------------------------------------------
// Name:		OnMouseDown
// Description: None
// ----------------------------------------------------------------
void CGuiArrowButton::OnMouseDown(const ivec2 &MousePosition, int Button)
{
	int x = MousePosition.x - m_Position.x;

	if (x < 11)
	{
		PostEvent(CGuiSystem::EVENT_MOUSE_CLICK, Button ? 10 : 1);
		m_ButtonStatus = 1;
	}
	else
	{
		PostEvent(CGuiSystem::EVENT_MOUSE_CLICK, Button ? -10 : -1);
		m_ButtonStatus = 2;
	}
}

// ----------------------------------------------------------------
// Name:		OnMouseUp
// Description: None
// ----------------------------------------------------------------
void CGuiArrowButton::OnMouseUp(const ivec2 &MousePosition, int Button)
{
	m_ButtonStatus = 0;
}

// ----------------------------------------------------------------
// Name:		OnMouseEnter
// Description: None
// ----------------------------------------------------------------
void CGuiArrowButton::OnMouseEnter()
{
}

// ----------------------------------------------------------------
// Name:		OnMouseLeave
// Description: None
// ----------------------------------------------------------------
void CGuiArrowButton::OnMouseLeave()
{
	m_ButtonStatus = 0;
}
#endif