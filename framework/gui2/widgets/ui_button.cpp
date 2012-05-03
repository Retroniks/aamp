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

private:
	FString m_Text;
};

F_CLASS_REGISTER(FButton);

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
	FFont* pFont = pStyle->GetFont(F_UI_FONT_DEFAULT);

	pCanvas->PaintRect(Rect, FColor32(0, 255, 0));
	pCanvas->PaintText(pFont, Rect, F_COLOR_BLACK, m_Text, pStyle->GetDefaultFontSize(), F_CANVAS_TEXTSTYLE_ALIGN_H_CENTER | F_CANVAS_TEXTSTYLE_ALIGN_V_CENTER);
}
