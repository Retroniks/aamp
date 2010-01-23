// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guitoolbar.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/class.h>
#include "guitoolbar.h"

using namespace NFramework;


F_CLASS_REGISTER(CGTK_ToolBar);

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CGTK_ToolBar
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
NFramework::CGTK_ToolBar::CGTK_ToolBar()
{
	m_Spacing = 2;
	m_iPushedButton = -1;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	~CGTK_ToolBar
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
NFramework::CGTK_ToolBar::~CGTK_ToolBar()
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Initialize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CGTK_ToolBar::Initialize()
{
	m_Size.y = 32;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetProperties
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CGTK_ToolBar::SetProperties(const CRegistry &)
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Draw
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CGTK_ToolBar::Draw()
{
	int x = m_Margin.x;

	for (int i = 0; i < m_Buttons.GetSize(); i++)
	{
		if (i == m_iPushedButton)
			m_pSkin->Draw32x32Icon(m_pCanvas, ivec2(x+1, 1), m_Buttons[i].m_iIcon);
		else
			m_pSkin->Draw32x32Icon(m_pCanvas, ivec2(x, 0), m_Buttons[i].m_iIcon);

		x += m_Buttons[i].m_Width + m_Spacing;
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AddButton
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CGTK_ToolBar::AddButton(int iIcon, int Spacing)
{
	m_Buttons.PushBack(SButton(iIcon, Spacing));
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseClick
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool NFramework::CGTK_ToolBar::OnMouseClick(const CMouse &Mouse, int Button)
{
	int iHotButton = GetHotButton(Mouse.GetCursorPosition());

	m_iPushedButton = iHotButton;

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseRelease
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool NFramework::CGTK_ToolBar::OnMouseRelease(const CMouse &, int Button)
{
	if (m_iPushedButton >= 0)
		Signal_OnClick(CGTK_ToolBarEvent(m_This.Lock(), m_iPushedButton));

	m_iPushedButton = -1;

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseLeave
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CGTK_ToolBar::OnMouseLeave(const CMouse &)
{
	m_iPushedButton = -1;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetHotButton
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int NFramework::CGTK_ToolBar::GetHotButton(const ivec2 &Position)
{
	if (Position.x < m_Margin.x)
		return -1;

	int x = m_Margin.x;

	for (int i = 0; i < m_Buttons.GetSize(); i++)
	{
		if (Position.x >= x && Position.x < x + m_Buttons[i].m_Width)
			return i;

		x += m_Buttons[i].m_Width + m_Spacing;
	}

	return -1;
}
