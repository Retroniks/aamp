// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guitoolbar.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/rtc.h>
#include "guitoolbar.h"

using namespace NFramework;
using namespace NGui;

F_RTC_REGISTER(CToolBar);

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CToolBar
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
NFramework::NGui::CToolBar::CToolBar()
{
	m_Spacing = 2;
	m_iPushedButton = -1;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	~CToolBar
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
NFramework::NGui::CToolBar::~CToolBar()
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Initialize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::NGui::CToolBar::Initialize()
{
	m_Size.y = 32;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetProperties
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::NGui::CToolBar::SetProperties(const CPropertyContainer &)
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Draw
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::NGui::CToolBar::Draw()
{
	int x = m_Margin.x;

	for (int i = 0; i < m_Buttons.GetSize(); i++)
	{
		if (i == m_iPushedButton)
			m_pSkin->Draw32x32Icon(m_pRenderAdapter, ivec2(x+1, 1), m_Buttons[i].m_iIcon);
		else
			m_pSkin->Draw32x32Icon(m_pRenderAdapter, ivec2(x, 0), m_Buttons[i].m_iIcon);

		x += m_Buttons[i].m_Width + m_Spacing;
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AddButton
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::NGui::CToolBar::AddButton(int iIcon, int Spacing)
{
	m_Buttons.PushBack(SButton(iIcon, Spacing));
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseClick
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool NFramework::NGui::CToolBar::OnMouseClick(const NInputKit::CMouseController &Mouse, int Button)
{
	int iHotButton = GetHotButton(Mouse.GetCursorPosition());

	m_iPushedButton = iHotButton;

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseRelease
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool NFramework::NGui::CToolBar::OnMouseRelease(const NInputKit::CMouseController &, int Button)
{
	if (m_iPushedButton >= 0)
		Signal_OnClick(CToolBarEvent(m_WeakThis.Lock(), m_iPushedButton));

	m_iPushedButton = -1;

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseLeave
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::NGui::CToolBar::OnMouseLeave(const NInputKit::CMouseController &)
{
	m_iPushedButton = -1;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetHotButton
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int NFramework::NGui::CToolBar::GetHotButton(const ivec2 &Position)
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
