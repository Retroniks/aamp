// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guicheckbox.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/class.h>
#include <framework/render/canvas.h>
#include "guicheckbox.h"

using namespace NFramework;


F_CLASS_REGISTER(CGTK_CheckBox);

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CGTK_CheckBox
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CGTK_CheckBox::CGTK_CheckBox()
{
	m_bChecked = false;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Initialize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_CheckBox::Initialize()
{
	const CRegistry &Container = m_pSkin->GetElementContainer("CheckBox");

	ivec4 CheckedRect;
	ivec4 UncheckedRect;

	Container.GetValue("Checked", CheckedRect);
	Container.GetValue("Unchecked", UncheckedRect);

	m_SkinPart_Checked = CGTK_SkinPart(CheckedRect);
	m_SkinPart_Unchecked = CGTK_SkinPart(UncheckedRect);

	m_Size = m_SkinPart_Checked.GetSize();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetProperties
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_CheckBox::SetProperties(const CRegistry &Reg)
{
	CGTK_Element::SetProperties(Reg);

	Reg.GetValue("Text", m_Text);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Draw
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_CheckBox::Draw()
{
	if (m_bChecked)
		m_pSkin->Draw(m_pCanvas, m_SkinPart_Checked, ivec2(0, 0));
	else
		m_pSkin->Draw(m_pCanvas, m_SkinPart_Unchecked, ivec2(0, 0));

	if (!m_Text.IsEmpty())
	{
		ivec2 TextOffset(2 + m_Size.x, 2);
		m_pCanvas->DrawText(m_pSkin->GetFont(GTK_FNT_DEFAULT), TextOffset, COLOR_BLACK, m_Text);
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseClick
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CGTK_CheckBox::OnMouseClick(const CMouse &Mouse, int Button)
{
	if (Button == MOUSEBUTTON_LEFT)
	{
		m_bChecked = !m_bChecked;

		Signal_OnChange(m_bChecked);
	}

	return true;
}
