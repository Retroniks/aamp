// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: ui_textbox.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/adt/flagfield.h>
#include <framework/input/inputdrv.h>
#include <framework/graphics/text/textprocessor.h>
#include <framework/ui/ui_display.h>
#include <framework/ui/ui_widget.h>
#include <framework/ui/ui_style.h>
#include <framework/ui/ui_eventimpl.h>
#include <framework/ui/ui_eventcontext.h>

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FTextBox
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FTextBox : public FWidget
{
	F_CLASS_DECLARE(FTextBox, FWidget);

	enum
	{
		FLAG_READONLY	= F_BIT(0),
		FLAG_MULTILINE	= F_BIT(1),
		FLAG_CENTER		= F_BIT(2),
	};

public:
	// Construct text box
	virtual bool Construct(const FPropertyTreeHashKey&);
	// Paint text box
	virtual void OnPaint(FUIStyle* pStyle, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags);
	//
	virtual bool OnMouseClick(FEventContext&, const FInputState&, int Button);
	//
	virtual void OnKeyboardType(FEventContext&, const FInputState&, const FInputEvent& Event, const FString& Text);
	//
	virtual void OnKeyboardScanCode(FEventContext&, const FInputState&, const FInputEvent&, const FInputEventScanCode&);
	// Calculates the desired size
	virtual ivec2 GetDesiredSize(FUIStyle* pStyle, const ivec2& LayoutSize) const;

private:
	void SetCursorPosition(int Pos);
	// Remove all selected characters
	void DeleteSelection();

private:
	FString m_Text;
	FStringHash m_TypeEvent;
	FFlagField32 m_Flags;

	fp64 m_CursorBlinkStart;

	int32 m_CursorPosition;
	int32 m_SelectionStart;

	bool m_bDoSelect;
};

F_CLASS_REGISTER(FTextBox);

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Construct
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FTextBox::Construct(const FPropertyTreeHashKey& Properties)
{
	const char* ppFlagTbl[] = { "readonly", "multiline", "center", 0x0 };

	if (!LSuperClass::Construct(Properties))
		return false;

	m_Text = Properties.GetValue<FString>("TEXT", "");
	//m_ClickEvent = Properties.GetValue<FString>("CLICKEVENT", "");

	m_Flags = Properties.ParseFlags<int>("FLAGS", ppFlagTbl);
	m_CursorBlinkStart = FSystem::GetTime();
	m_CursorPosition = 0;
	m_SelectionStart = 0;
	m_bDoSelect = false;

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnPaint
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FTextBox::OnPaint(FUIStyle* pStyle, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags)
{
	const bint bFocused = PaintFlags & PAINTFLAG_FOCUSED;

	const FFont& Font = pStyle->GetFont(F_UI_TYPEFACE_DEFAULT);
	int TextStyle = m_Flags.IsSet(FLAG_MULTILINE) ? F_TEXTSTYLE_WORDWRAP : F_TEXTSTYLE_ALIGN_V_CENTER;

	if (m_Flags.IsSet(FLAG_CENTER))
		TextStyle |= F_TEXTSTYLE_ALIGN_H_CENTER;

	// Paint box
	const FUIBrush* pBrush = pStyle->FindBrush("TEXTBOX");
	pBrush->Paint(pCanvas, Rect);

	if (bFocused)
		pStyle->PaintImage(pCanvas, "HIGHLIGHT", Rect);

	// Paint text
	FTextEditParams TextEditParams;
	TextEditParams.m_bPaintCursor = !m_Flags.IsSet(FLAG_READONLY) && (PaintFlags & PAINTFLAG_FOCUSED);
	TextEditParams.m_bPaintSelection = m_SelectionStart != m_CursorPosition;
	TextEditParams.m_CursorPosition = m_CursorPosition;
	TextEditParams.m_SelectionPosition = m_SelectionStart;
	TextEditParams.m_SelectionColor = pStyle->GetColor(bFocused ? F_UI_COLOR_HIGHLIGHT : F_UI_COLOR_HIGHLIGHT_INACTIVE);

	// Cursor blink
	if (TextEditParams.m_bPaintCursor)
		TextEditParams.m_bPaintCursor &= FModulo(FSystem::GetTime() - m_CursorBlinkStart, 1.0) <= 0.5;

	FCanvasRect TextRect = Rect - pBrush->m_TextureMargin;

	pCanvas->PushViewport(TextRect + FCanvasMargin(2));
	pCanvas->PaintText(TextRect, m_Text, Font, pStyle->GetColor(F_UI_COLOR_TEXT), TextStyle, &TextEditParams);
	pCanvas->PopViewport();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseClick
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FTextBox::OnMouseClick(FEventContext& rEventContext, const FInputState&, int Button)
{
	m_CursorBlinkStart = FSystem::GetTime();
	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnKeyboardType
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FTextBox::OnKeyboardType(FEventContext&, const FInputState&, const FInputEvent& Event, const FString& Text)
{
	if (m_Flags.IsSet(FLAG_READONLY))
		return;

	F_ASSERT(m_CursorPosition >= 0 && m_CursorPosition <= m_Text.GetLength());

	DeleteSelection();
	m_Text.InsertAt(m_CursorPosition, Text);
	SetCursorPosition(m_CursorPosition + Text.GetLength());

//	m_Signal_OnKeyboardEvent(FGUIInputEvent(m_This.Lock(), Event));

	m_CursorBlinkStart = FSystem::GetTime();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnKeyboardEvent
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FTextBox::OnKeyboardScanCode(FEventContext&, const FInputState&, const FInputEvent& Event, const FInputEventScanCode& ScanCodeEvent)
{
	if (m_Flags.IsSet(FLAG_READONLY))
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
			DeleteSelection();
			m_Text.InsertAt(m_CursorPosition, '\n');
			SetCursorPosition(m_CursorPosition + 1);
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

	m_CursorBlinkStart = FSystem::GetTime();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetDesiredSize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
ivec2 FTextBox::GetDesiredSize(FUIStyle* pStyle, const ivec2& LayoutSize) const
{
	const FFont& Font = pStyle->GetFont(F_UI_TYPEFACE_DEFAULT);
	ivec2 Measure = FTextProcessor::Measure(m_Text, Font);

	return ivec2(FMax(70, Measure.x + 32), Measure.y * 3);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetCursorPosition
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FTextBox::SetCursorPosition(int Pos)
{
	m_CursorPosition = FClamp(Pos, 0, m_Text.GetLength());

	if (!m_bDoSelect)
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
