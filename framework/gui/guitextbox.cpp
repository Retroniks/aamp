// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guitextbox.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/rtc.h>
#include "guirenderadapter.h"
#include "guitextbox.h"

using namespace NFramework;
using namespace NGui;

FW_RTC_REGISTER(CTextBox);

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CTextBox
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CTextBox::CTextBox()
{
	m_bReadOnly = false;
	m_bMultiLine = false;
	m_bEmbeddedMode = false;
	m_CursorPosition = 0;
	m_BlinkTimer = 0.0f;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Initialize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CTextBox::Initialize()
{
	const CPropertyContainer &Container = m_pSkin->GetElementContainer("TextBox");

	ivec4 Coords;
	ivec2 BorderSize;

	Container.GetValue("Coords", Coords);
	Container.GetValue("BorderSize", BorderSize);

	m_Image = CSkin::CImage(Coords, BorderSize);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetProperties
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CTextBox::SetProperties(const CPropertyContainer &p)
{
	CElement::SetProperties(p);

	p.GetValue("Text", m_Text);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Draw
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CTextBox::Draw()
{
	const CBitmapFont &Font = m_pSkin->GetFont(FNT_DEFAULT);

	if (m_bEmbeddedMode)
	{
		m_pRenderAdapter->DrawText(Font, ivec2(0, 0), m_Text);

		if (!m_bReadOnly && HasFocus())
		{
			ivec2 CursorPixelPos;
			CursorPixelPos.x = m_CursorPosition * Font.GetSpacing() - Font.GetSpacing() / 2;
			CursorPixelPos.y = 0;

			m_pRenderAdapter->DrawText(Font, CursorPixelPos, "|");
		}
	}
	else
	{
		m_Image.DrawTiled(m_pRenderAdapter, ivec2(0, 0), m_Size);
		m_pRenderAdapter->DrawText(Font, ivec2(4, 4), m_Text);

		if (!m_bReadOnly && HasFocus())
		{
			ivec2 CursorPixelPos;
			CursorPixelPos.x = 4 + m_CursorPosition * Font.GetSpacing() - Font.GetSpacing() / 2;
			CursorPixelPos.y = 4;

			m_pRenderAdapter->DrawText(Font, CursorPixelPos, "|");
		}
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnKeyEvent
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CTextBox::OnKeyEvent(const NInputKit::CController::SEvent &Event)
{
	if (m_bReadOnly)
		return;

	FW_ASSERT(m_CursorPosition >= 0 && m_CursorPosition <= m_Text.GetLength());

	if (Event.m_Flags & NInputKit::FLAG_PRESSED)
	{
		switch (Event.m_Key)
		{
			case NInputKit::KEY_DELETE:
				if (m_CursorPosition < m_Text.GetLength())
					m_Text.RemoveAt(m_CursorPosition);
				break;
			case NInputKit::KEY_BACKSPACE:
				if (m_CursorPosition > 0)
					m_Text.RemoveAt(--m_CursorPosition);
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
			m_Text.InsertAt(m_CursorPosition, Event.m_Char);
			m_CursorPosition++;
		}

		OnTypeSignal(CTypeEvent(m_WeakThis.Lock(), Event.m_Key, Event.m_Char));
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseClick
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CTextBox::OnMouseClick(const NInputKit::CMouseController &Mouse, int Button)
{
	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseRelease
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CTextBox::OnMouseRelease(const NInputKit::CMouseController &, int Button)
{
	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseMove
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CTextBox::OnMouseMove(const NInputKit::CMouseController &)
{
	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetText
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CTextBox::SetText(const CString &Text)
{
	m_Text = Text;
	m_CursorPosition = m_Text.GetLength();
}
