// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: ui_button.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/render/canvas.h>
#include <framework/gui2/ui_widget.h>
#include <framework/gui2/ui_style.h>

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
	void OnPaint(FUIStyle* pStyle, FCanvas* pCanvas, const FCanvasRect& Rect);
	// Calculates the buttons desired size
	ivec2 GetDesiredSize(FUIStyle* pStyle, const ivec2& LayoutSize) const;

private:
	FString m_Text;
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
	if (!FWidget::Construct(Properties))
		return false;

	m_Text = Properties.GetValue<FString>("TEXT", "Button");

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnPaint
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FButton::OnPaint(FUIStyle* pStyle, FCanvas* pCanvas, const FCanvasRect& Rect)
{
	pStyle->PaintImage(pCanvas, ImageHashButtonUp, Rect);

	FFont* pFont = pStyle->GetFont(F_UI_FONT_DEFAULT);
	pCanvas->PaintText(pFont, Rect, F_COLOR_BLACK, m_Text, pStyle->GetDefaultFontSize(), F_CANVAS_TEXTSTYLE_ALIGN_H_CENTER | F_CANVAS_TEXTSTYLE_ALIGN_V_CENTER);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetDesiredSize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
ivec2 FButton::GetDesiredSize(FUIStyle* pStyle, const ivec2& LayoutSize) const
{
	FFontMetrics FontMetrics;
	FFont* pFont = pStyle->GetFont(F_UI_FONT_DEFAULT);
	pFont->GetMetrics(pStyle->GetDefaultFontSize(), FontMetrics);

	return ivec2(80, FontMetrics.m_Height * 2 - 1);
}
