// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: ui_textbox.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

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

public:
	// Construct text box
	virtual bool Construct(const FPropertyTreeHashKey&);
	// Paint text box
	virtual void OnPaint(FUIStyle* pStyle, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags);
	//
	virtual bool OnMouseClick(FEventContext&, const FInputState&, int Button);
	//
//	virtual void OnKeyboardScanCode(FEventContext&, const FInputState&, const FInputEvent&, const FInputEventScanCode&);
	// Calculates the desired size
	virtual ivec2 GetDesiredSize(FUIStyle* pStyle, const ivec2& LayoutSize) const;

private:
	FString m_Text;
	FStringHash m_TypeEvent;
};

F_CLASS_REGISTER(FTextBox);

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Construct
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FTextBox::Construct(const FPropertyTreeHashKey& Properties)
{
	if (!LSuperClass::Construct(Properties))
		return false;

	m_Text = Properties.GetValue<FString>("TEXT", "<Button>");
	//m_ClickEvent = Properties.GetValue<FString>("CLICKEVENT", "");

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnPaint
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FTextBox::OnPaint(FUIStyle* pStyle, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags)
{
	pStyle->PaintImage(pCanvas, "TEXTBOX", Rect);

	FFont* pFont = pStyle->GetFont(F_UI_FONT_DEFAULT);
	pCanvas->PaintText(Rect - FCanvasMargin(4), m_Text, pFont, pStyle->GetDefaultFontSize(), F_COLOR_BLACK, F_TEXTSTYLE_WORDWRAP);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseClick
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FTextBox::OnMouseClick(FEventContext& rEventContext, const FInputState&, int Button)
{
	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetDesiredSize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
ivec2 FTextBox::GetDesiredSize(FUIStyle* pStyle, const ivec2& LayoutSize) const
{
	FFont* pFont = pStyle->GetFont(F_UI_FONT_DEFAULT);
	ivec2 Measure = FTextProcessor::Measure(m_Text, pFont, pStyle->GetDefaultFontSize());

	return ivec2(FMax(70, Measure.x + 32), Measure.y * 3);
}
