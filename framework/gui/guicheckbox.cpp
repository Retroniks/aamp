// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guicheckbox.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/rtc.h>
#include <framework/render/canvas.h>
#include "guicheckbox.h"

using namespace NFramework;
using namespace NGui;

F_RTC_REGISTER(CCheckBox);

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CCheckBox
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CCheckBox::CCheckBox()
{
	m_bChecked = false;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Initialize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CCheckBox::Initialize()
{
	const CPropertyContainer &Container = m_pSkin->GetElementContainer("CheckBox");

	ivec4 CheckedRect;
	ivec4 UncheckedRect;

	Container.GetValue("Checked", CheckedRect);
	Container.GetValue("Unchecked", UncheckedRect);

	m_SkinPart_Checked = CSkinPart(CheckedRect);
	m_SkinPart_Unchecked = CSkinPart(UncheckedRect);

	m_Size = m_SkinPart_Checked.GetSize();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetProperties
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CCheckBox::SetProperties(const CPropertyContainer &p)
{
	CElement::SetProperties(p);

	p.GetValue("Text", m_Text);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Draw
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CCheckBox::Draw()
{
	if (m_bChecked)
		m_pSkin->Draw(m_pCanvas, m_SkinPart_Checked, ivec2(0, 0));
	else
		m_pSkin->Draw(m_pCanvas, m_SkinPart_Unchecked, ivec2(0, 0));

	if (!m_Text.IsEmpty())
	{
		ivec2 TextOffset(2 + m_Size.x, 2);
		m_pCanvas->DrawText(m_pSkin->GetFont(FNT_DEFAULT), TextOffset, m_Text);
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseClick
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CCheckBox::OnMouseClick(const NInputKit::CMouseController &Mouse, int Button)
{
	if (Button == NInputKit::MB_LEFT)
	{
		m_bChecked = !m_bChecked;

		Signal_OnChange(m_bChecked);
	}

	return true;
}
