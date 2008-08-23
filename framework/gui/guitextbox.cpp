// ----------------------------------------------------------------
// File: guitextbox.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/classfactory.h>
#include "guitextbox.h"

using namespace NFramework;

REGISTER_CLASS(CGuiTextBox);

// ----------------------------------------------------------------
// Name:		CGuiTextBox
// Description: None
// ----------------------------------------------------------------
NFramework::CGuiTextBox::CGuiTextBox()
{
	m_MultiLine = false;
	m_BorderLess = false;
}

// ----------------------------------------------------------------
// Name:		Initialize
// Description: None
// ----------------------------------------------------------------
void NFramework::CGuiTextBox::Initialize(const CGuiSkin *pSkin)
{
	const CPropertyContainer &Container = pSkin->GetElementContainer("TextBox");

	ivec4 Coords;
	ivec2 BorderSize;

	Container.GetValue("Coords", Coords);
	Container.GetValue("BorderSize", BorderSize);

	m_Image = CGuiSkin::CImage(Coords, BorderSize);
}

// ----------------------------------------------------------------
// Name:		SetProperties
// Description: None
// ----------------------------------------------------------------
void NFramework::CGuiTextBox::SetProperties(const CPropertyContainer &p)
{
	CGuiElement::SetProperties(p);

	p.GetValue("Text", m_Text);
}

// ----------------------------------------------------------------
// Name:		Draw
// Description: None
// ----------------------------------------------------------------
void NFramework::CGuiTextBox::Draw(const CGuiSkin *pSkin)
{
	if (m_BorderLess)
	{
		m_pRenderAdapter->DrawText(pSkin->GetFont(), m_Position.x, m_Position.y, m_Text);
	}
	else
	{
		m_Image.DrawTiled(m_pRenderAdapter, m_Position, m_Size);
		m_pRenderAdapter->DrawText(pSkin->GetFont(), m_Position.x + 4, m_Position.y + 4, m_Text);
	}
}

// ----------------------------------------------------------------
// Name:		OnKeyEvent
// Description: None
// ----------------------------------------------------------------
void NFramework::CGuiTextBox::OnKeyEvent(const NInputKit::CController::SEvent &Event)
{
	if (Event.m_Flags & NInputKit::FLAG_PRESSED)
	{
		switch (Event.m_Key)
		{
			case NInputKit::KEY_BACKSPACE:
				m_Text.EraseLast();
				break;

			case NInputKit::KEY_ENTER:
				break;
		}

		if (Event.m_Char != -1)
			m_Text += Event.m_Char;
	}
}

// ----------------------------------------------------------------
// Name:		OnMouseDown
// Description: None
// ----------------------------------------------------------------
bool NFramework::CGuiTextBox::OnMouseDown(const ivec2 &MousePosition, int Button)
{
	return true;
}

// ----------------------------------------------------------------
// Name:		OnMouseUp
// Description: None
// ----------------------------------------------------------------
bool NFramework::CGuiTextBox::OnMouseUp(const ivec2 &MousePosition, int Button)
{
	return true;
}

// ----------------------------------------------------------------
// Name:		OnMouseMove
// Description: None
// ----------------------------------------------------------------
bool NFramework::CGuiTextBox::OnMouseMove(const ivec2 &MouseDelta, const ivec2 &MousePosition)
{
	return true;
}
