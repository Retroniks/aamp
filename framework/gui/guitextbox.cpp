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
	m_EmbeddedMode = false;
	m_CursorPosition = 0;
	m_BlinkTimer = 0.0f;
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
	const CBitmapFont &Font = pSkin->GetFont();

	bool InFocus = m_pGuiSystem->GetFocusElement() == m_WeakThis;

	if (m_EmbeddedMode)
	{
		m_pRenderAdapter->DrawText(Font, m_Position, m_Text);

		if (InFocus)
		{
			ivec2 CursorPixelPos;
			CursorPixelPos.x = m_CursorPosition * Font.GetSpacing() - Font.GetSpacing() / 2;
			CursorPixelPos.y = -1;

			m_pRenderAdapter->DrawText(Font, m_Position + CursorPixelPos, "\xB3");
		}
	}
	else
	{
		m_Image.DrawTiled(m_pRenderAdapter, m_Position, m_Size);
		m_pRenderAdapter->DrawText(Font, m_Position.x + 4, m_Position.y + 4, m_Text);
	}
}

// ----------------------------------------------------------------
// Name:		OnKeyEvent
// Description: None
// ----------------------------------------------------------------
void NFramework::CGuiTextBox::OnKeyEvent(const NInputKit::CController::SEvent &Event)
{
	Assert(m_CursorPosition >= 0 && m_CursorPosition <= m_Text.GetLength());

	if (Event.m_Flags & NInputKit::FLAG_PRESSED)
	{
		switch (Event.m_Key)
		{
			case NInputKit::KEY_DELETE:
				if (m_CursorPosition < m_Text.GetLength())
					m_Text.Erase(m_CursorPosition);
				break;
			case NInputKit::KEY_BACKSPACE:
				if (m_CursorPosition > 0)
					m_Text.Erase(--m_CursorPosition);
				break;
			case NInputKit::KEY_ENTER:
				break;
			case NInputKit::KEY_LEFT:
				m_CursorPosition = Max(m_CursorPosition - 1, 0);
				break;
			case NInputKit::KEY_RIGHT:
				m_CursorPosition = Min(m_CursorPosition + 1, m_Text.GetLength());
				break;
		}

		if (Event.m_Char != -1)
		{
			m_Text.Insert(m_CursorPosition, Event.m_Char);
			m_CursorPosition++;
		}

		TypeSignal(CGuiTypeEvent(m_WeakThis.Lock(), Event.m_Key, Event.m_Char));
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

// ----------------------------------------------------------------
// Name:		SetText
// Description: None
// ----------------------------------------------------------------
void NFramework::CGuiTextBox::SetText(const CString &Text)
{
	m_Text = Text;
	m_CursorPosition = m_Text.GetLength();
}
