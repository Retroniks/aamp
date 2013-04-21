// ----------------------------------------------------------------
// File: ui_groupbox.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/graphics/text/textprocessor.h>
#include <framework/ui/ui_stylesheet.h>
#include "ui_groupbox.h"

F_CLASS_REGISTER(FGroupBox);

// ----------------------------------------------------------------
// Function:	Construct
// Description: N/A
// ----------------------------------------------------------------
bool FGroupBox::Construct(const FPropertyTreeHashKey& Properties)
{
	if (!LSuperClass::Construct(Properties))
		return false;

	Properties.GetValue("CAPTION", m_Caption);

	return true;
}

// ----------------------------------------------------------------
// Function:	OnPaint
// Description: N/A
// ----------------------------------------------------------------
void FGroupBox::OnPaint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const
{
	const FFont* pFont = pStyleSheet->GetFont(GetStyle(pStyleSheet));

	pCanvas->PaintText(Rect, m_Caption, pFont, pStyleSheet->GetColor(F_UI_COLOR_TEXT));
}

// ----------------------------------------------------------------
// Function:	OnArrange
// Description: N/A
// ----------------------------------------------------------------
void FGroupBox::OnArrange(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, FArrangedWidget& rArrangedWidget)
{
	FSharedPtr<FWidget> Child = GetChild();
	if (Child)
	{
		const FFont* pFont = pStyleSheet->GetFont(GetStyle(pStyleSheet));

		FCanvasRect LayoutRect = rArrangedWidget.GetLayoutRect(pStyleSheet);
		LayoutRect.MoveTopEdge(pFont->GetMetrics().m_Height);
		rArrangedWidget.ArrangeChild(pStyleSheet, pTextProcessor, Child, LayoutRect);
	}
}

// ----------------------------------------------------------------
// Function:	CalculateDesiredSize
// Description: N/A
// ----------------------------------------------------------------
ivec2 FGroupBox::CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const
{
	FSharedPtr<FWidget> Child = GetChild();
	if (Child)
	{
		const FFont* pFont = pStyleSheet->GetFont(GetStyle(pStyleSheet));
		ivec2 CaptionSize = pTextProcessor->Measure(m_Caption, pFont);
		ivec2 DesiredSize = Child->GetDesiredSize(pStyleSheet, pTextProcessor, LayoutSize);
		DesiredSize.x = FMax(DesiredSize.x, CaptionSize.x);
		DesiredSize.y += pFont->GetMetrics().m_Height;
		return DesiredSize;
	}

	return ivec2(0, 0);
}
