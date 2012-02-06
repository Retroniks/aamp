// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guitoolbar.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/class.h>
#include "guitoolbar.h"

F_CLASS_REGISTER(FGTKToolBar);

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FGTKToolBar
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FGTKToolBar::FGTKToolBar()
{
	m_Spacing = 2;
	m_iPushedButton = -1;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	~FGTKToolBar
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FGTKToolBar::~FGTKToolBar()
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnCreate
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGTKToolBar::OnCreate(FGTKRoot* pRoot)
{
	FGTKElement::OnCreate(pRoot);

	m_Size.y = 32;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnProperties
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGTKToolBar::OnProperties(const FPropertyTree<>& )
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnPaint
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGTKToolBar::OnPaint(FCanvas* pCanvas)
{
	int x = m_Margin.x;

	for (int i = 0; i < m_Buttons.GetSize(); i++)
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
void FGTKToolBar::AddButton(int iIcon, int Spacing)
{
	m_Buttons.PushBack(SButton(iIcon, Spacing));
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseClick
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FGTKToolBar::OnMouseClick(const FInputState& InputState, int Button)
{
	int iHotButton = GetHotButton(InputState.GetMousePosition());

	m_iPushedButton = iHotButton;

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseRelease
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FGTKToolBar::OnMouseRelease(const FInputState&, int Button)
{
	if (m_iPushedButton >= 0)
		m_Signal_OnClick(FGTKToolBarEvent(m_This.Lock(), m_iPushedButton));

	m_iPushedButton = -1;

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseLeave
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGTKToolBar::OnMouseLeave(const FInputState&)
{
	m_iPushedButton = -1;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetHotButton
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int FGTKToolBar::GetHotButton(const ivec2& Position)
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
