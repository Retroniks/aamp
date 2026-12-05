// ----------------------------------------------------------------
// File: ui_textbox.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/system/system.h>
#include <framework/app/cursor.h>
#include <framework/base/container/stringtools.h>
#include <framework/base/text/textencoding.h>
#include <framework/input/inputdrv.h>
#include <framework/graphics/text/textprocessor.h>
#include <framework/ui/ui.h>
#include <framework/ui/ui_commonevents.h>
#include <framework/ui/ui_stylesheet.h>
#include "ui_textbox.h"

F_CLASS_REGISTER(FTextBox);

// ----------------------------------------------------------------
// Function:	FTextBox
// Description:	N/A
// ----------------------------------------------------------------
FTextBox::FTextBox()
{
	m_bDoSelect = false;
	m_bMouseSelecting = false;
	m_bTextClippedLastPaint = false;
	m_CaretBlinkStart = FPlatform::GetMonotonicTime();
	m_CaretPosition = 0;
	m_SelectionStart = 0;
}

// ----------------------------------------------------------------
// Function:	Setup
// Description:	N/A
// ----------------------------------------------------------------
bool FTextBox::Setup(const FPropertyMapStringKey& Properties)
{
	if (!LSuperClass::Setup(Properties))
		return false;

	const char* ppTextBoxFlagStrings[] = { "readonly", "multiline", "compact", nullptr };
	Properties.ParseFlags("TextBoxFlags", ppTextBoxFlagStrings, m_TextBoxFlags);

	m_Text = Properties.ReturnPropertyValue<FString>("Text", "");
	m_Suffix = Properties.ReturnPropertyValue<FString>("Suffix", "");
	m_UsageText = Properties.ReturnPropertyValue<FString>("UsageText", "");
	m_TypeEvent = Properties.ReturnPropertyValue<FString>("TypeEvent", "");
	m_CachedDesiredSize.MarkDirty();

	return true;
}

// ----------------------------------------------------------------
// Function:	Paint
// Description:	N/A
// ----------------------------------------------------------------
void FTextBox::Paint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const
{
	LSuperClass::Paint(pStyleSheet, pCanvas, Rect, PaintFlags);

	const bool bDisabled = GetFlags().IsSet(FLAG_DISABLED);
	const bool bFocused = (PaintFlags & PAINTFLAG_FOCUSED) != 0 && !bDisabled;
	const FFont* pFont = pStyleSheet->GetFont(GetStyle(pStyleSheet));
	const FStyleBrush& BorderBrush = pStyleSheet->FindBrush("TextBox");
	const FColor32 TextColor = bDisabled ? pStyleSheet->GetColor(F_UI_COLOR_TEXT_DISABLED) : GetTextColor(pStyleSheet);
	const FColor32 TextColorDim(TextColor, uint8(TextColor.GetAlphaI8() * 32 / 256));
	const auto TextStyle = GetTextStyle(pStyleSheet);

	// Paint border
	if (!m_TextBoxFlags.IsSet(TEXTBOXFLAG_COMPACT))
	{
		BorderBrush.Paint(pCanvas, Rect);
	}

	// Paint highlight
	if (bFocused && !m_TextBoxFlags.IsSet(TEXTBOXFLAG_READONLY))
		pStyleSheet->PaintBrush(pCanvas, "TextBox.Highlight", Rect);

	// Paint text
	if (m_Text.IsNonEmpty() || (bFocused && !m_TextBoxFlags.IsSet(TEXTBOXFLAG_READONLY)))
	{
		FTextEditParams TextEditParams;
		TextEditParams.m_bPaintCaret = !m_TextBoxFlags.IsSet(TEXTBOXFLAG_READONLY) && bFocused;
		TextEditParams.m_bPaintSelection = m_SelectionStart != m_CaretPosition;
		TextEditParams.m_CaretPosition = m_CaretPosition;
		TextEditParams.m_SelectionColor = pStyleSheet->GetColor(bFocused ? F_UI_COLOR_SELECTION : F_UI_COLOR_SELECTION_INACTIVE);
		TextEditParams.m_SelectionPosition = m_SelectionStart;

		// Caret blink
		if (TextEditParams.m_bPaintCaret)
		{
			TextEditParams.m_bPaintCaret &= (FPlatform::GetMonotonicTime() - m_CaretBlinkStart) % FDuration::FromSecondsF64(1.0) <= FDuration::FromMillisecondsI64(500);
			Repaint();
		}

		FCanvasRect TextRect = GetTextRect(&BorderBrush, Rect);

		pCanvas->PushViewport(TextRect + FCanvasMargin(2));

		// Keep track of text going outside the rectangle
		const ivec2 TextMeasure = pCanvas->PaintText(TextRect, m_Text, pFont, TextColor, TextStyle, &TextEditParams);
		m_bTextClippedLastPaint = TextMeasure.x > TextRect.GetWidth();

		// Paint suffix
		if (m_Suffix.IsNonEmpty() && !m_bTextClippedLastPaint)
		{
			TextRect.TranslateLeft(TextMeasure.x);
			pCanvas->PaintText(TextRect, m_Suffix, pFont, TextColorDim, TextStyle);
		}

		pCanvas->PopViewport();
	}
	else if (m_UsageText.IsNonEmpty())
	{
		// Paint usage text
		const FCanvasRect& TextRect = GetTextRect(&BorderBrush, Rect);
		pCanvas->PaintText(TextRect, m_UsageText, pFont, TextColorDim, TextStyle);
	}
}

// ----------------------------------------------------------------
// Function:	OnMouseClick
// Description:	N/A
// ----------------------------------------------------------------
bool FTextBox::OnMouseClick(const FInputState& InputState, int Button)
{
	if (!m_TextBoxFlags.IsSet(TEXTBOXFLAG_READONLY) && Button == F_INPUT_MOUSE_0)
	{
		FUserInterface* pUI = GetUserInterface();
		FStyleSheet* pStyleSheet = pUI->GetStyleSheet();
		FTextProcessor* pTextProcessor = pUI->GetTextProcessor();

		const FFont* pFont = pStyleSheet->GetFont(GetStyle(pStyleSheet));
		const FStyleBrush& BorderBrush = pStyleSheet->FindBrush("TextBox");
		const FCanvasRect WidgetRect = GetArranged().GetRect();
		const FCanvasRect TextRect = GetTextRect(&BorderBrush, WidgetRect);
		const ivec2 MousePosition = InputState.GetMousePosition();
		const int NewCaretPosition = pTextProcessor->HitTest(TextRect, m_Text, pFont, GetTextStyle(pStyleSheet), m_CaretPosition, MousePosition);
		const bool bShift = InputState.IsDown(F_INPUT_KEY_LSHIFT) || InputState.IsDown(F_INPUT_KEY_RSHIFT);

		if (!bShift)
			m_SelectionStart = NewCaretPosition;

		m_CaretPosition = NewCaretPosition;
		m_bMouseSelecting = pUI->LockFocus(GetThis());
	}

	m_CaretBlinkStart = FPlatform::GetMonotonicTime();
	Repaint();
	return true;
}

// ----------------------------------------------------------------
// Function:	OnMouseRelease
// Description:	N/A
// ----------------------------------------------------------------
bool FTextBox::OnMouseRelease(const FInputState& /*InputState*/, int /*Button*/)
{
	if (m_bMouseSelecting)
	{
		m_bMouseSelecting = false;
		GetUserInterface()->UnlockFocus(GetThis());
		return true;
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	OnMouseMove
// Description:	N/A
// ----------------------------------------------------------------
bool FTextBox::OnMouseMove(const FInputState& InputState)
{
	if (!m_TextBoxFlags.IsSet(TEXTBOXFLAG_READONLY))
		GetUserInterface()->RequestCursor(FSystemCursor::TEXT);

	if (m_bMouseSelecting)
	{
		FUserInterface* pUI = GetUserInterface();
		FStyleSheet* pStyleSheet = pUI->GetStyleSheet();
		FTextProcessor* pTextProcessor = pUI->GetTextProcessor();

		const FFont* pFont = pStyleSheet->GetFont(GetStyle(pStyleSheet));
		const FStyleBrush& BorderBrush = pStyleSheet->FindBrush("TextBox");
		const FCanvasRect WidgetRect = GetArranged().GetRect();
		const FCanvasRect TextRect = GetTextRect(&BorderBrush, WidgetRect);
		const ivec2 MousePosition = InputState.GetMousePosition();

		m_CaretPosition = pTextProcessor->HitTest(TextRect, m_Text, pFont, GetTextStyle(pStyleSheet), m_CaretPosition, MousePosition);

		Repaint();
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	OnKeyboardType
// Description:	N/A
// ----------------------------------------------------------------
bool FTextBox::OnKeyboardType(const FInputState&, const FInputEvent& Event, const FString& Text)
{
	if (m_TextBoxFlags.IsSet(TEXTBOXFLAG_READONLY))
		return false;

	F_ASSERT(m_CaretPosition >= 0 && m_CaretPosition <= m_Text.GetLength());

	// Insert text at caret
	InsertText(Text);

	// Invoke event
	InvokeEvent(m_TypeEvent, new FWidgetEvent_Input(Event));

	m_CaretBlinkStart = FPlatform::GetMonotonicTime();

	return true;
}

// ----------------------------------------------------------------
// Function:	OnKeyboardEvent
// Description:	N/A
// ----------------------------------------------------------------
bool FTextBox::OnKeyboardScanCode(const FInputState& InputState, const FInputEvent& Event, const FInputEventScanCode& ScanCodeEvent)
{
	if (m_TextBoxFlags.IsSet(TEXTBOXFLAG_READONLY))
		return false;

	F_ASSERT(m_CaretPosition >= 0 && m_CaretPosition <= m_Text.GetLength());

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
				int i0 = FMin(m_CaretPosition, m_SelectionStart);
				int i1 = FMax(m_CaretPosition, m_SelectionStart);

				if (i0 == i1)
				{
					if (ScanCode == F_INPUT_KEY_DELETE)
					{
						if (i1 < m_Text.GetLength())
						{
							F_UNUSED uint32 Codepoint;
							if (InputState.IsDown(F_INPUT_KEY_LCTRL) || InputState.IsDown(F_INPUT_KEY_RCTRL))
								i1 = FindWordBoundaryRight(i1);
							else
								i1 += FTextEncoding::DecodeUtf8Codepoint(m_Text.GetPtr() + i1, Codepoint);
						}
					}
					else
					{
						if (i0 > 0)
						{
							if (InputState.IsDown(F_INPUT_KEY_LCTRL) || InputState.IsDown(F_INPUT_KEY_RCTRL))
								i0 = FindWordBoundaryLeft(i0);
							else
								i0 -= FTextEncoding::GetUtf8PrevCodepointSize(m_Text.GetPtr(), i0);
						}
					}
				}

				i0 = FClamp(i0, 0, m_Text.GetLength());
				i1 = FClamp(i1, 0, m_Text.GetLength());

				m_Text.RemoveRange(i0, i1);
				m_CachedDesiredSize.MarkDirty();

				m_SelectionStart = m_CaretPosition = i0;
				break;
			}
			case F_INPUT_KEY_RETURN:
				if (m_TextBoxFlags.IsSet(TEXTBOXFLAG_MULTILINE))
				{
					InsertText("\n");
				}
				break;
			case F_INPUT_KEY_LEFT:
				if (InputState.IsDown(F_INPUT_KEY_LCTRL) || InputState.IsDown(F_INPUT_KEY_RCTRL))
					SetCaretPosition(FindWordBoundaryLeft(m_CaretPosition));
				else if (m_CaretPosition > 0)
					SetCaretPosition(m_CaretPosition - FTextEncoding::GetUtf8PrevCodepointSize(m_Text.GetPtr(), m_CaretPosition));
				break;
			case F_INPUT_KEY_RIGHT:
				F_UNUSED uint32 Codepoint;
				if (InputState.IsDown(F_INPUT_KEY_LCTRL) || InputState.IsDown(F_INPUT_KEY_RCTRL))
					SetCaretPosition(FindWordBoundaryRight(m_CaretPosition));
				else if (m_CaretPosition < m_Text.GetLength())
					SetCaretPosition(m_CaretPosition + FTextEncoding::DecodeUtf8Codepoint(m_Text.GetPtr() + m_CaretPosition, Codepoint));
				break;
			case F_INPUT_KEY_HOME:
				SetCaretPosition(0);
				break;
			case F_INPUT_KEY_END:
				SetCaretPosition(m_Text.GetLength());
				break;
			case F_INPUT_KEY_C:
				if (InputState.IsDown(F_INPUT_KEY_LCTRL) || InputState.IsDown(F_INPUT_KEY_RCTRL))
				{
					FPlatform::SetClipboardText(GetSelectedText());
				}
				break;
			case F_INPUT_KEY_X:
				if (InputState.IsDown(F_INPUT_KEY_LCTRL) || InputState.IsDown(F_INPUT_KEY_RCTRL))
				{
					FPlatform::SetClipboardText(GetSelectedText());
					EraseSelection();
				}
				break;
			case F_INPUT_KEY_V:
				if (InputState.IsDown(F_INPUT_KEY_LCTRL) || InputState.IsDown(F_INPUT_KEY_RCTRL))
				{
					FString Text = FPlatform::GetClipboardText();

					// Convert to single line if needed
					if (!m_TextBoxFlags.IsSet(TEXTBOXFLAG_MULTILINE))
					{
						Text.Replace("\r\n", " ");
						Text.Replace('\r', ' ');
						Text.Replace('\n', ' ');
					}

					InsertText(Text);
				}
				break;
			default:
				break;
		}

		//m_Signal_OnKeyboardEvent(FGUIInputEvent(GetThisSP(), Event));
	}
	else if (ScanCodeEvent.IsRelease())
	{
		switch (ScanCode)
		{
			case F_INPUT_KEY_RSHIFT:
			case F_INPUT_KEY_LSHIFT:
				m_bDoSelect = false;
				break;
			default:
				break;
			}
	}

	// Invoke event
	InvokeEvent(m_TypeEvent, new FWidgetEvent_Input(Event));

	// Repaint
	Repaint();

	m_CaretBlinkStart = FPlatform::GetMonotonicTime();

	return true;
}

// ----------------------------------------------------------------
// Function:	CalculateDesiredSize
// Description:	N/A
// ----------------------------------------------------------------
ivec2 FTextBox::CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const
{
	const auto TextStyle = GetTextStyle(pStyleSheet);

	if (m_CachedDesiredSize.IsDirty(pStyleSheet) || (TextStyle & F_TEXTSTYLE_WORDWRAP))
	{
		const FFont* pFont = pStyleSheet->GetFont(GetStyle(pStyleSheet));
		const FStyleBrush& BorderBrush = pStyleSheet->FindBrush("TextBox");
		const FCanvasRect LayoutRect = FCanvasRect::SizeConstruct(LayoutSize);
		const FCanvasRect TextRect = GetTextRect(&BorderBrush, LayoutRect);
		const ivec2 TextRectDimensions = TextRect.GetDimensions();

		ivec2 Measure = pTextProcessor->Measure(m_Text.IsEmpty() ? m_UsageText : m_Text, pFont, TextStyle, &TextRectDimensions);

		if (!m_TextBoxFlags.IsSet(TEXTBOXFLAG_COMPACT))
			Measure += BorderBrush.m_TextureMargin;

		const int MinWidth = 48;
		m_CachedDesiredSize.Refresh(pStyleSheet, ivec2(FMax(MinWidth, Measure.x), Measure.y));
	}

	return m_CachedDesiredSize;
}

// ----------------------------------------------------------------
// Function:	SetCaretPosition
// Description:	N/A
// ----------------------------------------------------------------
void FTextBox::SetCaretPosition(int Position)
{
	m_CaretPosition = FClamp(Position, 0, m_Text.GetLength());

	if (!m_bDoSelect)
		m_SelectionStart = m_CaretPosition;

	Repaint();
}

// ----------------------------------------------------------------
// Function:	RemoveSelection
// Description:	N/A
// ----------------------------------------------------------------
void FTextBox::RemoveSelection()
{
	m_bDoSelect = false;
	m_SelectionStart = m_CaretPosition;

	Rearrange();
}

// ----------------------------------------------------------------
// Function:	EraseSelection
// Description:	N/A
// ----------------------------------------------------------------
void FTextBox::EraseSelection()
{
	int i0 = FMin(m_CaretPosition, m_SelectionStart);
	int i1 = FMax(m_CaretPosition, m_SelectionStart);

	i0 = FClamp(i0, 0, m_Text.GetLength());
	i1 = FClamp(i1, 0, m_Text.GetLength());

	m_Text.RemoveRange(i0, i1);
	m_CachedDesiredSize.MarkDirty();
	m_bDoSelect = false;

	SetCaretPosition(i0);
}

// ----------------------------------------------------------------
// Function:	SetText
// Description:	N/A
// ----------------------------------------------------------------
void FTextBox::SetText(const FString& Text)
{
	if (Text != m_Text)
	{
		m_Text = Text;
		m_CachedDesiredSize.MarkDirty();

		RemoveSelection();
		SetCaretPosition(m_Text.GetLength());
		Rearrange();
	}
}

// ----------------------------------------------------------------
// Function:	SetSuffix
// Description:	N/A
// ----------------------------------------------------------------
void FTextBox::SetSuffix(const FString& Suffix)
{
	if (Suffix != m_Suffix)
	{
		m_Suffix = Suffix;

		Repaint();
	}
}

// ----------------------------------------------------------------
// Function:	SetUsageText
// Description:	N/A
// ----------------------------------------------------------------
void FTextBox::SetUsageText(const FString& Text)
{
	if (Text != m_UsageText)
	{
		m_UsageText = Text;
		m_CachedDesiredSize.MarkDirty();

		Rearrange();
	}
}

// ----------------------------------------------------------------
// Function:	InsertText
// Description:	N/A
// ----------------------------------------------------------------
void FTextBox::InsertText(const FString& Text)
{
	EraseSelection();
	m_Text.InsertAt(m_CaretPosition, Text);
	m_CachedDesiredSize.MarkDirty();
	SetCaretPosition(m_CaretPosition + Text.GetLength());

	Rearrange();
}

// ----------------------------------------------------------------
// Function:	GetSelectedText
// Description:	N/A
// ----------------------------------------------------------------
FString FTextBox::GetSelectedText() const
{
	int i0 = FMin(m_CaretPosition, m_SelectionStart);
	int i1 = FMax(m_CaretPosition, m_SelectionStart);
	return m_Text.GetSubstring(i0, i1);
}

// ----------------------------------------------------------------
// Function:	GetTextRect
// Description:	N/A
// ----------------------------------------------------------------
FCanvasRect FTextBox::GetTextRect(const FStyleBrush* pBorderBrush, const FCanvasRect& Rect) const
{
	FCanvasRect TextRect = Rect;

	if (!m_TextBoxFlags.IsSet(TEXTBOXFLAG_COMPACT))
		TextRect -= pBorderBrush->m_TextureMargin;
	else
		TextRect -= FCanvasMargin(pBorderBrush->m_TextureMargin.GetLeft(), 0, pBorderBrush->m_TextureMargin.GetRight(), 0);

	return TextRect;
}

// ----------------------------------------------------------------
// Function:	GetTextStyle
// Description:	N/A
// ----------------------------------------------------------------
int FTextBox::GetTextStyle(const FStyleSheet* pStyleSheet) const
{
	const FStyle& Style = GetStyle(pStyleSheet);

	int TextStyle = Style.GetTextStyle();

	if (m_TextBoxFlags.IsSet(TEXTBOXFLAG_MULTILINE))
		TextStyle |= Style.m_TextStyle.IsSet(FStyle::TEXTSTYLE_WORDWRAP) ? F_TEXTSTYLE_WORDWRAP : 0;
	else
		TextStyle |= F_TEXTSTYLE_ALIGN_V_CENTER;

	if (Style.m_TextStyle.IsSet(FStyle::TEXTSTYLE_ALIGN_CENTER))
		TextStyle |= F_TEXTSTYLE_ALIGN_H_CENTER;
	else if (Style.m_TextStyle.IsSet(FStyle::TEXTSTYLE_ALIGN_RIGHT))
		TextStyle |= F_TEXTSTYLE_ALIGN_H_RIGHT;

	return TextStyle;
}

// ----------------------------------------------------------------
// Function:	FindWordBoundaryLeft
// Description:	Returns the byte position of the word boundary to the left of iPosition
// ----------------------------------------------------------------
int FTextBox::FindWordBoundaryLeft(int iPosition) const
{
	const char* pStr = m_Text.GetPtr();

	auto IsWordChar = [](uint32 Codepoint) -> bool
	{
		if (Codepoint > 127)
			return true;
		const char c = char(Codepoint);
		return FStringTools::IsAlphanumeric(c) || c == '_';
	};

	// Skip back over whitespace
	while (iPosition > 0)
	{
		const int PrevSize = FTextEncoding::GetUtf8PrevCodepointSize(pStr, iPosition);
		uint32 Codepoint;
		FTextEncoding::DecodeUtf8Codepoint(pStr + iPosition - PrevSize, Codepoint);
		if (Codepoint <= 127 && FStringTools::IsSpace(char(Codepoint)))
			iPosition -= PrevSize;
		else
			break;
	}

	if (iPosition == 0)
		return 0;

	// Determine the category of the character just before iPosition
	{
		const int PrevSize = FTextEncoding::GetUtf8PrevCodepointSize(pStr, iPosition);
		uint32 Codepoint;
		FTextEncoding::DecodeUtf8Codepoint(pStr + iPosition - PrevSize, Codepoint);
		const bool bWord = IsWordChar(Codepoint);

		// Skip back over characters of the same category
		while (iPosition > 0)
		{
			const int Size = FTextEncoding::GetUtf8PrevCodepointSize(pStr, iPosition);
			uint32 PrevCodepoint;
			FTextEncoding::DecodeUtf8Codepoint(pStr + iPosition - Size, PrevCodepoint);
			if (IsWordChar(PrevCodepoint) == bWord && !(PrevCodepoint <= 127 && FStringTools::IsSpace(char(PrevCodepoint))))
				iPosition -= Size;
			else
				break;
		}
	}

	return iPosition;
}

// ----------------------------------------------------------------
// Function:	FindWordBoundaryRight
// Description:	Returns the byte position of the word boundary to the right of iPosition
// ----------------------------------------------------------------
int FTextBox::FindWordBoundaryRight(int iPosition) const
{
	const char* pStr = m_Text.GetPtr();
	const int TextLen = m_Text.GetLength();

	auto IsWordChar = [](uint32 Codepoint) -> bool
	{
		if (Codepoint > 127)
			return true;

		const char c = char(Codepoint);
		return FStringTools::IsAlphanumeric(c) || c == '_';
	};

	if (iPosition >= TextLen)
		return TextLen;

	// Determine the category of the character at iPosition
	{
		uint32 Codepoint;
		FTextEncoding::DecodeUtf8Codepoint(pStr + iPosition, Codepoint);
		const bool bWord = IsWordChar(Codepoint);
		const bool bSpace = Codepoint <= 127 && FStringTools::IsSpace(char(Codepoint));

		if (!bSpace)
		{
			// Skip forward over characters of the same category
			while (iPosition < TextLen)
			{
				uint32 NextCodepoint;
				const int Size = FTextEncoding::DecodeUtf8Codepoint(pStr + iPosition, NextCodepoint);
				const bool bNextSpace = NextCodepoint <= 127 && FStringTools::IsSpace(char(NextCodepoint));
				if (!bNextSpace && IsWordChar(NextCodepoint) == bWord)
					iPosition += Size;
				else
					break;
			}
		}
	}

	// Skip forward over whitespace
	while (iPosition < TextLen)
	{
		uint32 Codepoint;
		const int Size = FTextEncoding::DecodeUtf8Codepoint(pStr + iPosition, Codepoint);
		if (Codepoint <= 127 && FStringTools::IsSpace(char(Codepoint)))
			iPosition += Size;
		else
			break;
	}

	return iPosition;
}
