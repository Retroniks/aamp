// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guicheckbox.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/class.h>
#include <framework/render/canvas.h>
#include "guicheckbox.h"

F_CLASS_REGISTER(FGTKCheckBox);

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FGTKCheckBox
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FGTKCheckBox::FGTKCheckBox()
{
	m_bChecked = false;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnCreate
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGTKCheckBox::OnCreate(FGTKRoot* pRoot)
{
	FGTKElement::OnCreate(pRoot);

	const FPropertyTree<>& Properties = m_pSkin->GetElementProperties("CheckBox");

	ivec4 CheckedRect;
	ivec4 UncheckedRect;

	Properties.GetValue("Checked", CheckedRect);
	Properties.GetValue("Unchecked", UncheckedRect);

	m_SkinPart_Checked = FGTKSkinPart(CheckedRect);
	m_SkinPart_Unchecked = FGTKSkinPart(UncheckedRect);

	m_Size = m_SkinPart_Checked.GetSize();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnProperties
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGTKCheckBox::OnProperties(const FPropertyTree<>& Properties)
{
	FGTKElement::OnProperties(Properties);

	Properties.GetValue("Text", m_Text);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnPaint
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGTKCheckBox::OnPaint(FCanvas* pCanvas)
{
	if (m_bChecked)
		m_pSkin->Paint(pCanvas, m_SkinPart_Checked, ivec2(0, 0));
	else
		m_pSkin->Paint(pCanvas, m_SkinPart_Unchecked, ivec2(0, 0));

	if (!m_Text.IsEmpty())
	{
		ivec2 TextOffset(2 + m_Size.x, 2);
		pCanvas->PaintText(m_pSkin->GetFont(GTK_FONT_DEFAULT), TextOffset, F_COLOR_BLACK, m_Text, GetDefaultFontSize());
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseClick
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FGTKCheckBox::OnMouseClick(const FInputState& InputState, int Button)
{
	if (Button == F_INPUT_MOUSE_0)
	{
		m_bChecked = !m_bChecked;

		m_Signal_OnChange(m_bChecked);
	}

	return true;
}
