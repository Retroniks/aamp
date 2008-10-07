// ----------------------------------------------------------------
// File: guiarrowbutton.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------
#ifdef FIXME
#include "components.h"

using namespace NFramework;
using namespace NGui;

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CArrowButton::CArrowButton()
{
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CArrowButton::CArrowButton(int x, int y)
{
	m_Position.x = x;
	m_Position.y = y;
}

// ----------------------------------------------------------------
// Name:		Initialize
// Description: None
// ----------------------------------------------------------------
void CArrowButton::Initialize()
{
	m_pElement = m_pSkin->GetElement("arrowbutton");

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
void CArrowButton::Draw()
{
	//m_pSkin->DrawElement(m_pElement, m_ButtonStatus == 1 ? 1 : 0, m_Position);
	//m_pSkin->DrawElement(m_pElement, m_ButtonStatus == 2 ? 3 : 2, m_Position.x + m_pElement->GetWidth(0), m_Position.y);
}

// ----------------------------------------------------------------
// Name:		OnMouseDown
// Description: None
// ----------------------------------------------------------------
void CArrowButton::OnMouseDown(const NInputKit::CMouseController &Mouse, int Button)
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
void CArrowButton::OnMouseUp(const NInputKit::CMouseController &, int Button)
{
	m_ButtonStatus = 0;
}

// ----------------------------------------------------------------
// Name:		OnMouseEnter
// Description: None
// ----------------------------------------------------------------
void CArrowButton::OnMouseEnter(const NInputKit::CMouseController &)
{
}

// ----------------------------------------------------------------
// Name:		OnMouseLeave
// Description: None
// ----------------------------------------------------------------
void CArrowButton::OnMouseLeave(const NInputKit::CMouseController &)
{
	m_ButtonStatus = 0;
}
#endif