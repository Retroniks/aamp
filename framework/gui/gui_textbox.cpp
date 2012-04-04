// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: gui_textbox.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/class.h>
#include <framework/render/canvas.h>
#include "gui_textbox.h"

F_CLASS_REGISTER(FGUITextBox);

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FGUITextBox
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FGUITextBox::FGUITextBox()
{
	m_bReadOnly = false;
	m_bMultiLine = false;
	m_bEmbeddedMode = false;
	m_bDoSelect = false;
	m_CursorPos = 0;
	m_SelectionPos = 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnCreate
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUITextBox::OnCreate(FGUIRoot* pRoot)
{
	FGUIElement::OnCreate(pRoot);

	const FPropertyTreeHashKey& Properties = m_pSkin->GetElementProperties("TextBox");

	ivec2 Margin;
	ivec4 Coords;

	Properties.GetValue("Margin", Margin);
	Properties.GetValue("Coords", Coords);

	m_SkinPart = FGUISkinPart(Coords, Margin);
	m_TextSize = GetDefaultFontSize();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnProperties
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUITextBox::OnProperties(const FPropertyTreeHashKey& Properties)
{
	FGUIElement::OnProperties(Properties);

	Properties.GetValue("Text", m_Text);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnPaint
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUITextBox::OnPaint(FCanvas* pCanvas)
{
	FFont* pFont = m_pSkin->GetFont(F_GUI_FONT_DEFAULT);

	pCanvas->PushClipRect(ivec2(0, 0), m_Size);

	if (!m_bEmbeddedMode)
	{
		m_pSkin->PaintTile(pCanvas, m_SkinPart, ivec2(0, 0), m_Size);
		pCanvas->SetTranslation(GetAbsolutePosition() + ivec2(4, 2));
	}

	{
		FCanvasRect Rect = GetRect();

		int OffsetX = 0;
		int CursorPixelPos = pCanvas->MeasureText(pFont, m_TextSize, m_Text, 0, m_CursorPos + 1);

		if (CursorPixelPos > m_Size.x-4)
			OffsetX = m_Size.x-4 - CursorPixelPos;

		if (m_SelectionPos != m_CursorPos)
		{
			int x0 = OffsetX + pCanvas->MeasureText(pFont, m_TextSize, m_Text, 0, m_CursorPos);
			int x1 = OffsetX + pCanvas->MeasureText(pFont, m_TextSize, m_Text, 0, m_SelectionPos);

			FFontMetrics FontMetrics;
			pFont->GetFontMetrics(GetDefaultFontSize(), FontMetrics);

			pCanvas->PaintRect(FCanvasRect(x0, 0, x1, FontMetrics.m_Height), m_pSkin->GetColor(F_GUI_COLOR_HIGHLIGHT));
		}

		pCanvas->PaintText(pFont, Rect, F_COLOR_BLACK, m_Text, m_TextSize, F_CANVAS_TEXTSTYLE_ALIGN_V_CENTER);

		//if (!m_bReadOnly && HasFocus())
		//{
		//	FFontGlyphInfo GlyphInfo;

		//	pFont->GetGlyphInfo('|', m_TextSize, GlyphInfo);
		//	CursorPixelPos = -GlyphInfo.m_AdvanceX/ 2;

		//	for (int i = 0; i < m_CursorPos; i++)
		//	{
		//		pFont->GetGlyphInfo(m_Text[i], m_TextSize, GlyphInfo);
		//		CursorPixelPos += GlyphInfo.m_AdvanceX;
		//	}

		//	pCanvas->PaintText(pFont, ivec2(CursorPixelPos+OffsetX, -2), F_COLOR_BLACK, "|", m_TextSize);
		//}
	}

	pCanvas->PopClipRect();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnKeyboardType
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUITextBox::OnKeyboardType(const FInputState&, const FInputEvent& Event, const FString& Text)
{
	if (m_bReadOnly)
		return;

	F_ASSERT(m_CursorPos >= 0 && m_CursorPos <= m_Text.GetLength());

	m_bDoSelect = false;
	m_Text.InsertAt(m_CursorPos, Text);
	SetCursorPos(m_CursorPos + Text.GetLength());

	m_Signal_OnKeyboardEvent(FGUIInputEvent(m_This.Lock(), Event));
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnKeyboardEvent
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUITextBox::OnKeyboardScanCode(const FInputState&, const FInputEvent& Event, const FInputEventScanCode& ScanCodeEvent)
{
	if (m_bReadOnly)
		return;

	F_ASSERT(m_CursorPos >= 0 && m_CursorPos <= m_Text.GetLength());

	FInputScanCode ScanCode = ScanCodeEvent.GetScanCode();

	if (ScanCodeEvent.IsPress())
	{
		switch (ScanCode)
		{
			case F_INPUT_KEY_RSHIFT:
			case F_INPUT_KEY_LSHIFT:
				m_bDoSelect = true;
				break;
			case F_INPUT_KEY_DELETE:
			case F_INPUT_KEY_BACKSPACE:
			{
				int i0 = FMin(m_CursorPos, m_SelectionPos);
				int i1 = FMax(m_CursorPos, m_SelectionPos);

				if (i0 == i1)
				{
					if (ScanCode == F_INPUT_KEY_DELETE)
						i1++;
					else
						i0--;
				}

				i0 = FClamp(i0, 0, m_Text.GetLength());
				i1 = FClamp(i1, 0, m_Text.GetLength());

				for (int i = i0; i < i1; i++)
					m_Text.RemoveAt(i0);

				m_SelectionPos = m_CursorPos = i0;
				break;
			}
			case F_INPUT_KEY_ENTER:
				break;
			case F_INPUT_KEY_LEFT:
				SetCursorPos(m_CursorPos - 1);
				break;
			case F_INPUT_KEY_RIGHT:
				SetCursorPos(m_CursorPos + 1);
				break;
			case F_INPUT_KEY_HOME:
				SetCursorPos(0);
				break;
			case F_INPUT_KEY_END:
				SetCursorPos(m_Text.GetLength());
				break;
		}

		m_Signal_OnKeyboardEvent(FGUIInputEvent(m_This.Lock(), Event));
	}
	else if (ScanCodeEvent.IsRelease())
	{
		switch (ScanCode)
		{
			case F_INPUT_KEY_RSHIFT:
			case F_INPUT_KEY_LSHIFT:
				m_bDoSelect = false;
				break;
		}
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseClick
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FGUITextBox::OnMouseClick(const FInputState& InputState, int Button)
{
	FFont* pFont = m_pSkin->GetFont(F_GUI_FONT_DEFAULT);
	FFontGlyphInfo GlyphInfo;

	int TextX = 0;
	int MouseX = GetRelativePosition(InputState.GetMousePosition()).x;

	for (int i = 0; i < m_Text.GetLength(); i++)
	{
		pFont->GetGlyphInfo(m_Text[i], m_TextSize, GlyphInfo);
		TextX += GlyphInfo.m_AdvanceX;

		if (TextX >= MouseX)
		{
			if (FAbs(TextX - MouseX) < FAbs((TextX - GlyphInfo.m_AdvanceX) - MouseX))
				SetCursorPos(i + 1);
			else
				SetCursorPos(i);
			break;
		}
	}

//	if (MouseX >= TextX)
//		SetCursorPos(m_Text.GetLength());

	return false;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseRelease
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FGUITextBox::OnMouseRelease(const FInputState&, int Button)
{
	return false;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseMove
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FGUITextBox::OnMouseMove(const FInputState&)
{
	return false;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetText
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUITextBox::SetText(const FString& Text)
{
	m_Text = Text;
	m_bDoSelect = false;

	SetCursorPos(m_Text.GetLength());
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetCursorPos
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUITextBox::SetCursorPos(int Pos)
{
	Pos = FClamp(Pos, 0, m_Text.GetLength());
	m_CursorPos = Pos;

	if (!m_bDoSelect)
		m_SelectionPos = Pos;
}
