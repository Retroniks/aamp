// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: gui_checkbox.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/class.h>
#include <framework/graphics/raster/canvas.h>
#include "gui_checkbox.h"

F_CLASS_REGISTER(FGUICheckBox);

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FGUICheckBox
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FGUICheckBox::FGUICheckBox()
{
	m_bChecked = false;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnCreate
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUICheckBox::OnCreate(FGUIRoot* pRoot)
{
	FGUIElement::OnCreate(pRoot);

	const FPropertyTreeHashKey& Properties = m_pSkin->GetElementProperties("CHECKBOX");

	ivec4 CheckedRect;
	ivec4 UncheckedRect;

	Properties.GetValue("CHECKED", CheckedRect);
	Properties.GetValue("UNCHECKED", UncheckedRect);

	m_SkinPart_Checked = FGUISkinPart(CheckedRect);
	m_SkinPart_Unchecked = FGUISkinPart(UncheckedRect);

	SetSize(m_SkinPart_Checked.GetSize());
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnProperties
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUICheckBox::OnProperties(const FPropertyTreeHashKey& Properties)
{
	FGUIElement::OnProperties(Properties);

	Properties.GetValue("TEXT", m_Text);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnPaint
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUICheckBox::OnPaint(FCanvas* pCanvas)
{
	if (m_bChecked)
		m_pSkin->Paint(pCanvas, m_SkinPart_Checked, ivec2(0, 0));
	else
		m_pSkin->Paint(pCanvas, m_SkinPart_Unchecked, ivec2(0, 0));

	//if (!m_Text.IsEmpty())
	//{
	//	FCanvasRect Rect = GetContentRect();
	//	Rect += ivec2(GetSize().x, 0);
	//	Rect.MoveRight(128);
	//	pCanvas->PaintText(Rect, m_Text, m_pSkin->GetFont(F_GUI_FONT_DEFAULT), GetDefaultFontSize(), F_COLOR_BLACK, F_TEXTSTYLE_ALIGN_V_CENTER);
	//}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseClick
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FGUICheckBox::OnMouseClick(const FInputState& InputState, int Button)
{
	if (Button == F_INPUT_MOUSE_0)
	{
		m_bChecked = !m_bChecked;

		m_Signal_OnChange(m_bChecked);
	}

	return true;
}
