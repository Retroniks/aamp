// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guicheckbox.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/rtc.h>
#include "guirenderadapter.h"
#include "guicheckbox.h"

using namespace NFramework;
using namespace NGui;

FW_RTC_REGISTER(CCheckBox);

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CCheckBox
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CCheckBox::CCheckBox()
{
	m_bChecked = false;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Initialize
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CCheckBox::Initialize()
{
	const CPropertyContainer &Container = m_pSkin->GetElementContainer("CheckBox");

	ivec4 CheckedRect;
	ivec4 UncheckedRect;

	Container.GetValue("Checked", CheckedRect);
	Container.GetValue("Unchecked", UncheckedRect);

	m_CheckedImage = CSkin::CImage(CheckedRect);
	m_UncheckedImage = CSkin::CImage(UncheckedRect);

	m_Size = m_CheckedImage.GetSize();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetProperties
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CCheckBox::SetProperties(const CPropertyContainer &p)
{
	CElement::SetProperties(p);

	p.GetValue("Text", m_Text);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Draw
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CCheckBox::Draw()
{
	if (m_bChecked)
		m_CheckedImage.Draw(m_pRenderAdapter, ivec2(0, 0));
	else
		m_UncheckedImage.Draw(m_pRenderAdapter, ivec2(0, 0));

	if (!m_Text.IsEmpty())
	{
		ivec2 TextOffset(2 + m_Size.x, 2);
		m_pRenderAdapter->DrawText(m_pSkin->GetFont(FNT_DEFAULT), TextOffset, m_Text);
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseDown
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CCheckBox::OnMouseDown(const NInputKit::CMouseController &Mouse, int Button)
{
	if (Button == NInputKit::MB_LEFT)
	{
		m_bChecked = !m_bChecked;

		OnChangeSignal(m_bChecked);
	}

	return true;
}
