// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: ui_button.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/graphics/text/textprocessor.h>
#include <framework/gui2/ui_widget.h>
#include <framework/gui2/ui_style.h>
#include <framework/gui2/ui_event.h>

#include <framework/gui2/ui_eventdispatcher.h>

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FButton
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FButton : public FWidget
{
	F_CLASS_DECLARE(FButton, FWidget);

public:
	// Construct button
	bool Construct(const FPropertyTreeHashKey&);
	// Paint button
	void OnPaint(FUIStyle* pStyle, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags);
	// Calculates the buttons desired size
	ivec2 GetDesiredSize(FUIStyle* pStyle, const ivec2& LayoutSize) const;

private:
	FString m_Text;
	FStringHash m_ClickEvent;
};

F_CLASS_REGISTER(FButton);

const uint32 ImageHashButtonUp = FHash32("BUTTON.UP");
const uint32 ImageHashButtonDown = FHash32("BUTTON.DOWN");

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Construct
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FButton::Construct(const FPropertyTreeHashKey& Properties)
{
	if (!LSuperClass::Construct(Properties))
		return false;

	m_Text = Properties.GetValue<FString>("TEXT", "<Button>");
	m_ClickEvent = Properties.GetValue<FString>("CLICKEVENT", "");

//	m_EventHandler.Trigger(m_ClickEvent, FUIEventClick(m_This.Lock(), true));

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnPaint
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FButton::OnPaint(FUIStyle* pStyle, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags)
{
	if (PaintFlags & PAINTFLAG_HOVERED)
		pStyle->PaintImage(pCanvas, ImageHashButtonDown, Rect);
	else
		pStyle->PaintImage(pCanvas, ImageHashButtonUp, Rect);

	FFont* pFont = pStyle->GetFont(F_UI_FONT_DEFAULT);
	pCanvas->PaintText(Rect, m_Text, pFont, pStyle->GetDefaultFontSize(), F_COLOR_BLACK, F_TEXTSTYLE_ALIGN_H_CENTER | F_TEXTSTYLE_ALIGN_V_CENTER);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetDesiredSize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
ivec2 FButton::GetDesiredSize(FUIStyle* pStyle, const ivec2& LayoutSize) const
{
	FFont* pFont = pStyle->GetFont(F_UI_FONT_DEFAULT);
	ivec2 Measure = FTextProcessor::Measure(m_Text, pFont, pStyle->GetDefaultFontSize());

	return ivec2(FMax(70, Measure.x + 32), Measure.y * 3);
}
