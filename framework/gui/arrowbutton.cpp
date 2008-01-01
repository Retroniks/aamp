// ----------------------------------------------------------------
// File: arrowbutton.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include "components.h"

using namespace NFramework;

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
void CArrowButton::Initialize(const CSkin &Skin)
{
	m_pComponent = Skin.GetComponent("arrowbutton");

	m_ButtonStatus = 0;

	if (m_pComponent)
	{
		m_Size.x = m_pComponent->GetWidth(0) + m_pComponent->GetWidth(1);
		m_Size.y = m_pComponent->GetHeight(0);
	}
}

// ----------------------------------------------------------------
// Name:		Draw
// Description: None
// ----------------------------------------------------------------
void CArrowButton::Draw(const CSkin &Skin)
{
	//Skin.DrawComponent(m_pComponent, m_ButtonStatus == 1 ? 1 : 0, m_Position);
	//Skin.DrawComponent(m_pComponent, m_ButtonStatus == 2 ? 3 : 2, m_Position.x + m_pComponent->GetWidth(0), m_Position.y);
}

// ----------------------------------------------------------------
// Name:		OnMouseDown
// Description: None
// ----------------------------------------------------------------
void CArrowButton::OnMouseDown(const ivec2 &MousePosition, int Button)
{
	int x = MousePosition.x - m_Position.x;

	if (x < 11)
	{
		PostEvent(CGui::EVENT_MOUSE_CLICK, Button ? 10 : 1);
		m_ButtonStatus = 1;
	}
	else
	{
		PostEvent(CGui::EVENT_MOUSE_CLICK, Button ? -10 : -1);
		m_ButtonStatus = 2;
	}
}

// ----------------------------------------------------------------
// Name:		OnMouseUp
// Description: None
// ----------------------------------------------------------------
void CArrowButton::OnMouseUp(const ivec2 &MousePosition, int Button)
{
	m_ButtonStatus = 0;
}

// ----------------------------------------------------------------
// Name:		OnMouseEnter
// Description: None
// ----------------------------------------------------------------
void CArrowButton::OnMouseEnter()
{
}

// ----------------------------------------------------------------
// Name:		OnMouseLeave
// Description: None
// ----------------------------------------------------------------
void CArrowButton::OnMouseLeave()
{
	m_ButtonStatus = 0;
}
