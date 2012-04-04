// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: gui_toolbar.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/class.h>
#include "gui_toolbar.h"

F_CLASS_REGISTER(FGUIToolBar);

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FGUIToolBar
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FGUIToolBar::FGUIToolBar()
{
	m_Spacing = 2;
	m_iPushedButton = -1;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	~FGUIToolBar
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FGUIToolBar::~FGUIToolBar()
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnCreate
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUIToolBar::OnCreate(FGUIRoot* pRoot)
{
	FGUIElement::OnCreate(pRoot);

	m_Size.y = 32;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnProperties
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUIToolBar::OnProperties(const FPropertyTreeHashKey& )
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnPaint
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUIToolBar::OnPaint(FCanvas* pCanvas)
{
	int x = m_Padding.x;

	for (int i = 0; i < m_Buttons.GetLength(); i++)
	{
		if (i == m_iPushedButton)
			m_pSkin->PaintIcon32(pCanvas, ivec2(x+1, 1), m_Buttons[i].m_iIcon);
		else
			m_pSkin->PaintIcon32(pCanvas, ivec2(x, 0), m_Buttons[i].m_iIcon);

		x += m_Buttons[i].m_Width + m_Spacing;
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AddButton
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUIToolBar::AddButton(int iIcon, int Spacing)
{
	m_Buttons.PushBack(SButton(iIcon, Spacing));
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseClick
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FGUIToolBar::OnMouseClick(const FInputState& InputState, int Button)
{
	int iHotButton = GetHotButton(InputState.GetMousePosition());

	m_iPushedButton = iHotButton;

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseRelease
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FGUIToolBar::OnMouseRelease(const FInputState&, int Button)
{
	if (m_iPushedButton >= 0)
		m_Signal_OnClick(FGUIToolBarEvent(m_This.Lock(), m_iPushedButton));

	m_iPushedButton = -1;

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseLeave
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUIToolBar::OnMouseLeave(const FInputState&)
{
	m_iPushedButton = -1;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetHotButton
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int FGUIToolBar::GetHotButton(const ivec2& Position)
{
	if (Position.x < m_Padding.x)
		return -1;

	int x = m_Padding.x;

	for (int i = 0; i < m_Buttons.GetLength(); i++)
	{
		if (Position.x >= x && Position.x < x + m_Buttons[i].m_Width)
			return i;

		x += m_Buttons[i].m_Width + m_Spacing;
	}

	return -1;
}
