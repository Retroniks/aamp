// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: ui_textbox.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/input/inputdrv.h>
#include <framework/graphics/text/textprocessor.h>
#include <framework/ui/ui_event_generic.h>
#include <framework/ui/ui_display.h>
#include <framework/ui/ui_style.h>
#include "ui_textbox.h"

F_CLASS_REGISTER(FTextBox);

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FTextBox
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FTextBox::FTextBox()
{
	m_bDoSelect = false;
	m_CursorBlinkStart = FSystem::GetTime();
	m_CursorPosition = 0;
	m_SelectionStart = 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Construct
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FTextBox::Construct(const FPropertyTreeHashKey& Properties)
{
	const char* ppFlagTbl[] = { "readonly", "multiline", "compact", 0x0 };

	if (!LSuperClass::Construct(Properties))
		return false;

	Properties.ParseFlags("TEXTBOXFLAGS", ppFlagTbl, m_TextBoxFlags);

	m_Text = Properties.GetValue<FString>("TEXT", "");
	m_TypeEvent = Properties.GetValue<FString>("TYPEEVENT", "");

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnPaint
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FTextBox::OnPaint(const FUIStyle* pStyle, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const
{
	const bint bFocused = PaintFlags & PAINTFLAG_FOCUSED;
	const FFont* pFont = pStyle->GetFont(F_UI_TYPEFACE_DEFAULT);
	const FUIBrush* pBrush = pStyle->FindBrush("TEXTBOX");

	int TextStyle = m_TextBoxFlags.IsSet(TEXTBOXFLAG_MULTILINE) ? F_TEXTSTYLE_WORDWRAP : F_TEXTSTYLE_ALIGN_V_CENTER;

	if (m_Flags.IsSet(FLAG_TEXT_ALIGN_CENTER))
		TextStyle |= F_TEXTSTYLE_ALIGN_H_CENTER;
	else if (m_Flags.IsSet(FLAG_TEXT_ALIGN_RIGHT))
		TextStyle |= F_TEXTSTYLE_ALIGN_H_RIGHT;

	FCanvasRect TextRect = Rect;

	// Paint box
	if (!m_TextBoxFlags.IsSet(TEXTBOXFLAG_COMPACT))
	{
		pBrush->Paint(pCanvas, Rect);
		TextRect -= pBrush->m_TextureMargin;
	}
	else
		TextRect -= FCanvasMargin(pBrush->m_TextureMargin.m_Left, 0, pBrush->m_TextureMargin.m_Right, 0);

	// Paint highlight
	if (bFocused)
		pStyle->PaintBrush(pCanvas, "HIGHLIGHT", Rect);

	// Paint text
	if (m_Text.GetLength() > 0 || (PaintFlags & PAINTFLAG_FOCUSED))
	{
		FTextEditParams TextEditParams;
		TextEditParams.m_bPaintCursor = !m_TextBoxFlags.IsSet(TEXTBOXFLAG_READONLY) && (PaintFlags & PAINTFLAG_FOCUSED);
		TextEditParams.m_bPaintSelection = m_SelectionStart != m_CursorPosition;
		TextEditParams.m_CursorPosition = m_CursorPosition;
		TextEditParams.m_SelectionPosition = m_SelectionStart;
		TextEditParams.m_SelectionColor = pStyle->GetColor(bFocused ? F_UI_COLOR_SELECTION : F_UI_COLOR_SELECTION_INACTIVE);

		// Cursor blink
		if (TextEditParams.m_bPaintCursor)
			TextEditParams.m_bPaintCursor &= FModulo(FSystem::GetTime() - m_CursorBlinkStart, 1.0) <= 0.5;

		pCanvas->PushViewport(TextRect + FCanvasMargin(2));
		pCanvas->PaintText(TextRect, m_Text, pFont, pStyle->GetColor(F_UI_COLOR_TEXT), TextStyle, &TextEditParams);
		pCanvas->PopViewport();
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseClick
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FTextBox::OnMouseClick(const FArrangedWidget& ArrangedWidget, const FInputState&, int Button)
{
	m_CursorBlinkStart = FSystem::GetTime();
	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnKeyboardType
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FTextBox::OnKeyboardType(const FArrangedWidget& ArrangedWidget, const FInputState&, const FInputEvent& Event, const FString& Text)
{
	if (m_TextBoxFlags.IsSet(TEXTBOXFLAG_READONLY))
		return;

	F_ASSERT(m_CursorPosition >= 0 && m_CursorPosition <= m_Text.GetLength());

	// Delete any selected characters first
	DeleteSelection();

	// Insert text at cursor
	m_Text.InsertAt(m_CursorPosition, Text);

	// Move cursor
	SetCursorPosition(m_CursorPosition + Text.GetLength());

	// Invoke event
	ArrangedWidget.InvokeEvent(m_TypeEvent, FNew FWidgetEvent_Input(m_This, Event));

	m_CursorBlinkStart = FSystem::GetTime();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnKeyboardEvent
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FTextBox::OnKeyboardScanCode(const FArrangedWidget& ArrangedWidget, const FInputState&, const FInputEvent& Event, const FInputEventScanCode& ScanCodeEvent)
{
	if (m_TextBoxFlags.IsSet(TEXTBOXFLAG_READONLY))
		return;

	F_ASSERT(m_CursorPosition >= 0 && m_CursorPosition <= m_Text.GetLength());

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
				int i0 = FMin(m_CursorPosition, m_SelectionStart);
				int i1 = FMax(m_CursorPosition, m_SelectionStart);

				if (i0 == i1)
				{
					if (ScanCode == F_INPUT_KEY_DELETE)
						i1++;
					else
						i0--;
				}

				i0 = FClamp(i0, 0, m_Text.GetLength());
				i1 = FClamp(i1, 0, m_Text.GetLength());

				m_Text.RemoveRange(i0, i1);

				m_SelectionStart = m_CursorPosition = i0;
				break;
			}
		case F_INPUT_KEY_ENTER:
			if (m_TextBoxFlags.IsSet(TEXTBOXFLAG_MULTILINE))
			{
				DeleteSelection();
				m_Text.InsertAt(m_CursorPosition, '\n');
				SetCursorPosition(m_CursorPosition + 1);
			}
			break;
		case F_INPUT_KEY_LEFT:
			SetCursorPosition(m_CursorPosition - 1);
			break;
		case F_INPUT_KEY_RIGHT:
			SetCursorPosition(m_CursorPosition + 1);
			break;
		case F_INPUT_KEY_HOME:
			SetCursorPosition(0);
			break;
		case F_INPUT_KEY_END:
			SetCursorPosition(m_Text.GetLength());
			break;
		}

		//m_Signal_OnKeyboardEvent(FGUIInputEvent(m_This.Lock(), Event));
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

	// Invoke event
	ArrangedWidget.InvokeEvent(m_TypeEvent, FNew FWidgetEvent_Input(m_This, Event));

	m_CursorBlinkStart = FSystem::GetTime();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetLocalDesiredSize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
ivec2 FTextBox::GetLocalDesiredSize(const FUIStyle* pStyle, const FCanvasRect& LayoutRect) const
{
	const int MinWidth = 70;

	const FSharedPtr<FFont>& Font = pStyle->GetFont(F_UI_TYPEFACE_DEFAULT);
	ivec2 Measure = FTextProcessor::Measure(m_Text, Font);

	if (!m_TextBoxFlags.IsSet(TEXTBOXFLAG_COMPACT))
	{
		const FUIBrush* pBrush = pStyle->FindBrush("TEXTBOX");
		const FCanvasMargin& BrushMargin = pBrush->m_TextureMargin;
		ivec2 BrushMarginSides = BrushMargin.GetSidesCombined();

		return ivec2(FMax(MinWidth, Measure.x + BrushMarginSides.x), Measure.y + BrushMarginSides.y);
	}
	else
		return ivec2(FMax(MinWidth, Measure.x), Measure.y);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetCursorPosition
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FTextBox::SetCursorPosition(int Position)
{
	m_CursorPosition = FClamp(Position, 0, m_Text.GetLength());

	if (!m_bDoSelect)
		m_SelectionStart = m_CursorPosition;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ClearSelection
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FTextBox::ClearSelection()
{
	m_bDoSelect = false;
	m_SelectionStart = m_CursorPosition;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	DeleteSelection
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FTextBox::DeleteSelection()
{
	int i0 = FMin(m_CursorPosition, m_SelectionStart);
	int i1 = FMax(m_CursorPosition, m_SelectionStart);

	i0 = FClamp(i0, 0, m_Text.GetLength());
	i1 = FClamp(i1, 0, m_Text.GetLength());

	m_Text.RemoveRange(i0, i1);
	m_bDoSelect = false;

	SetCursorPosition(i0);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetText
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FTextBox::SetText(const FString& Text)
{
	m_Text = Text;

	ClearSelection();
	SetCursorPosition(m_Text.GetLength());
}
