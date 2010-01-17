// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guitextbox.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/class.h>
#include <framework/render/canvas.h>
#include "guitextbox.h"

using namespace NFramework;
using namespace NGui;

F_CLASS_REGISTER(CTextBox);

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CTextBox
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CTextBox::CTextBox()
{
	m_bReadOnly = false;
	m_bMultiLine = false;
	m_bEmbeddedMode = false;
	m_bDoSelect = false;
	m_CursorPos = 0;
	m_SelectionPos = 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Initialize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CTextBox::Initialize()
{
	const CRegistry &Container = m_pSkin->GetElementContainer("TextBox");

	ivec4 Coords;
	ivec2 BorderSize;

	Container.GetValue("Coords", Coords);
	Container.GetValue("BorderSize", BorderSize);

	m_SkinPart = CSkinPart(Coords, BorderSize);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetProperties
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CTextBox::SetProperties(const CRegistry &Reg)
{
	CElement::SetProperties(Reg);

	Reg.GetValue("Text", m_Text);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Draw
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CTextBox::Draw()
{
	CFont &Font = m_pSkin->GetFont(FNT_DEFAULT);

	m_pCanvas->PushScissor(ivec2(0, 0), m_Size);

	if (m_bEmbeddedMode)
	{
		int CursorPos = (m_CursorPos + 1) * 8;//Font.GetSpacing();
		int OffsetX = 0;

		if (CursorPos > m_Size.x)
			OffsetX = m_Size.x - CursorPos;

		if (m_SelectionPos != m_CursorPos)
		{
			int x0 = OffsetX + m_CursorPos * 8;//Font.GetSpacing();
			int x1 = OffsetX + m_SelectionPos * 8;//Font.GetSpacing();

			CCanvasAttrib Attrib;
			Attrib.SetTexture(m_pSkin->GetBlackTexture());
			Attrib.SetAddColor(m_pSkin->GetPaletteColor(COLOR_SELECTED));

			m_pCanvas->DrawRect(Attrib, ivec2(x0, 0), ivec2(x1, Font.GetHeight() - 2));
		}

		m_pCanvas->DrawText(Font, ivec2(OffsetX, 0), m_Text);

		if (!m_bReadOnly && HasFocus())
		{
			int Advance = 0;
			int CursorPixelPos;

			Font.GetGlyphMetrics('|', Advance);
			CursorPixelPos = -Advance/ 2;

			for (int i = 0; i < m_CursorPos; i++)
			{
				Font.GetGlyphMetrics(m_Text[i], Advance);
				CursorPixelPos += Advance;
			}

			m_pCanvas->DrawText(Font, ivec2(CursorPixelPos+OffsetX, 0), "|");
		}
	}
	else
	{
		m_pSkin->DrawTiled(m_pCanvas, m_SkinPart, ivec2(0, 0), m_Size);
		m_pCanvas->DrawText(Font, ivec2(4, 4), m_Text);

		//if (!m_bReadOnly && HasFocus())
		//{
		//	ivec2 CursorPixelPos;
		//	CursorPixelPos.x = 4 + m_CursorPos * Font.GetSpacing() - Font.GetSpacing() / 2;
		//	CursorPixelPos.y = 4;

		//	m_pCanvas->DrawText(Font, CursorPixelPos, "|");
		//}
	}

	m_pCanvas->PopScissor();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnKeyEvent
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CTextBox::OnKeyEvent(const CController::SEvent &Event)
{
	if (m_bReadOnly)
		return;

	F_ASSERT(m_CursorPos >= 0 && m_CursorPos <= m_Text.GetLength());

	if (Event.m_Flags & INPUTFLAG_PRESSED)
	{
		switch (Event.m_Key)
		{
			case KEY_RSHIFT:
			case KEY_LSHIFT:
				m_bDoSelect = true;
				break;
			case KEY_DELETE:
			case KEY_BACKSPACE:
			{
				int i0 = Min(m_CursorPos, m_SelectionPos);
				int i1 = Max(m_CursorPos, m_SelectionPos);

				if (i0 == i1)
				{
					if (Event.m_Key == KEY_DELETE)
						i1++;
					else
						i0--;
				}

				i0 = Clamp(i0, 0, m_Text.GetLength());
				i1 = Clamp(i1, 0, m_Text.GetLength());

				for (int i = i0; i < i1; i++)
					m_Text.RemoveAt(i0);

				m_SelectionPos = m_CursorPos = i0;
				break;
			}
			case KEY_ENTER:
				break;
			case KEY_LEFT:
				SetCursorPos(m_CursorPos - 1);
				break;
			case KEY_RIGHT:
				SetCursorPos(m_CursorPos + 1);
				break;
			case KEY_HOME:
				SetCursorPos(0);
				break;
			case KEY_END:
				SetCursorPos(m_Text.GetLength());
				break;
		}

		if (Event.m_Char != -1)
		{
			m_Text.InsertAt(m_CursorPos, Event.m_Char);
			SetCursorPos(m_CursorPos + 1);
		}

		Signal_OnType(CTypeEvent(m_This.Lock(), Event.m_Key, Event.m_Char));
	}

	if (Event.m_Flags & INPUTFLAG_RELEASED)
	{
		switch (Event.m_Key)
		{
			case KEY_RSHIFT:
			case KEY_LSHIFT:
				m_bDoSelect = false;
				break;
		}
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseClick
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CTextBox::OnMouseClick(const CMouse &Mouse, int Button)
{
	CFont &Font = m_pSkin->GetFont(FNT_DEFAULT);

	int TextX = 0;
	int MouseX = GetRelativePosition(Mouse.GetCursorPosition()).x;
	int Advance;

	for (int i = 0; i < m_Text.GetLength(); i++)
	{
		Font.GetGlyphMetrics(m_Text[i], Advance);
		TextX += Advance;

		if (TextX >= MouseX)
		{
			if (Abs(TextX - MouseX) < Abs((TextX - Advance) - MouseX))
				SetCursorPos(i+1);
			else
				SetCursorPos(i);
			break;
		}
	}

	if (MouseX >= TextX)
		SetCursorPos(m_Text.GetLength());

	return false;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseRelease
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CTextBox::OnMouseRelease(const CMouse &, int Button)
{
	return false;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseMove
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CTextBox::OnMouseMove(const CMouse &)
{
	return false;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetText
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CTextBox::SetText(const CString &Text)
{
	m_Text = Text;
	SetCursorPos(m_Text.GetLength());
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetCursorPos
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::NGui::CTextBox::SetCursorPos(int CursorPos)
{
	CursorPos = Clamp(CursorPos, 0, m_Text.GetLength());
	m_CursorPos = CursorPos;

	if (!m_bDoSelect)
		m_SelectionPos = CursorPos;
}
