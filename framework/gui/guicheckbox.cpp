// ----------------------------------------------------------------
// File: guicheckbox.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/classfactory.h>
#include "guicheckbox.h"

using namespace NFramework;

REGISTER_CLASS(CGuiCheckBox);

// ----------------------------------------------------------------
// Name:		CGuiCheckBox
// Description: None
// ----------------------------------------------------------------
NFramework::CGuiCheckBox::CGuiCheckBox()
{
	m_Checked = false;
}

// ----------------------------------------------------------------
// Name:		Initialize
// Description: None
// ----------------------------------------------------------------
void NFramework::CGuiCheckBox::Initialize(const CGuiSkin *pSkin)
{
	const CPropertyContainer &Container = pSkin->GetElementContainer("CheckBox");

	ivec4 CheckedRect;
	ivec4 UncheckedRect;

	Container.GetValue("Checked", CheckedRect);
	Container.GetValue("Unchecked", UncheckedRect);

	m_CheckedImage = CGuiSkin::CImage(CheckedRect);
	m_UncheckedImage = CGuiSkin::CImage(UncheckedRect);

	m_Size = m_CheckedImage.GetSize();
}

// ----------------------------------------------------------------
// Name:		SetProperties
// Description: None
// ----------------------------------------------------------------
void NFramework::CGuiCheckBox::SetProperties(const CPropertyContainer &p)
{
	CGuiElement::SetProperties(p);

	p.GetValue("Text", m_Text);
}

// ----------------------------------------------------------------
// Name:		Draw
// Description: None
// ----------------------------------------------------------------
void NFramework::CGuiCheckBox::Draw(const CGuiSkin *pSkin)
{
	if (m_Checked)
		m_CheckedImage.Draw(m_pRenderAdapter, m_Position);
	else
		m_UncheckedImage.Draw(m_pRenderAdapter, m_Position);

	if (!m_Text.IsEmpty())
	{
		ivec2 TextOffset(2 + m_Size.x, 2);
		m_pRenderAdapter->DrawText(pSkin->GetFont(), m_Position.x + TextOffset.x, m_Position.y + TextOffset.y, m_Text);
	}
}

// ----------------------------------------------------------------
// Name:		OnMouseDown
// Description: None
// ----------------------------------------------------------------
bool NFramework::CGuiCheckBox::OnMouseDown(const ivec2 &MousePosition, int Button)
{
	if (Button == NInputKit::MB_LEFT)
	{
		m_Checked = !m_Checked;

		ChangeSignal(m_Checked);
	}

	return true;
}
