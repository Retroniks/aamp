// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: gui_levelcontrol.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/class.h>
#include "gui_levelcontrol.h"

F_CLASS_REGISTER(FGUILevelControl);

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FGUILevelControl
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FGUILevelControl::FGUILevelControl()
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnCreate
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUILevelControl::OnCreate(FGUIRoot* pRoot)
{
	FGUIElement::OnCreate(pRoot);

	ivec4 Coords;
	const FPropertyTreeHashKey& Properties = m_pSkin->GetElementProperties("LevelControl");
	Properties.GetValue("Coords", Coords);

	m_SkinPart = FGUISkinPart(Coords);
	m_Size.x = m_SkinPart.GetWidth();
	m_Size.y = m_SkinPart.GetHeight();

	m_CurValue = 128;
	m_MaxValue = 255;
	m_ButtonStatus = 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnPaint
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUILevelControl::OnPaint(FCanvas* pCanvas)
{
	m_pSkin->Paint(pCanvas, m_SkinPart, m_Position);
//	m_pSkin->DrawElement(m_pElement, 0, m_Position);
//
//	int x0 = m_Position.x + m_Size.x/2;
//	int y0 = m_Position.y + m_Size.y/2;
//
//	NGraphics::PushTransform();
//	NGraphics::Translate((fp32)x0, (fp32)y0, 0);
//	NGraphics::Rotate(fp32(45 + 270*m_CurValue / m_MaxValue), 0, 0, 1);
//
//	NGraphics::SetLineWidth(2);
//	NGraphics::SetTextureRect(false);
//
//	NGraphics::QuickDrawLine(0, 0, 0, 8);
//
//	NGraphics::SetTextureRect(true);
//	NGraphics::SetLineWidth(1);
//	NGraphics::PopTransform();

	// Paint text
//	int tx = m_Position.x + m_Size.x / 2 - m_pSkin->GetFont(GUI_FNT_DEFAULT)->MeasureString(m_Text) / 2;
//	int ty = m_Position.y + m_Size.y;

	//m_pSkin->GetFont(GUI_FNT_DEFAULT).Print(tx, ty, m_pText);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseClick
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FGUILevelControl::OnMouseClick(const FInputState& InputState, int Button)
{
	if (Button == F_INPUT_MOUSE_0)
	{
		m_pRoot->LockChild(m_This.Lock());
		m_ButtonStatus = 1;
	}

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseRelease
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FGUILevelControl::OnMouseRelease(const FInputState&, int Button)
{
	m_pRoot->UnlockChild();

	if (Button == F_INPUT_MOUSE_0)
		m_ButtonStatus = 0;

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseMove
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FGUILevelControl::OnMouseMove(const FInputState& InputState)
{
	if (m_ButtonStatus)
		m_CurValue = FClamp(m_CurValue - InputState.GetMouseMovement().y, 0, m_MaxValue);

	return true;
}
