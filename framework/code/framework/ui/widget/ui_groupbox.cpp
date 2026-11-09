// ----------------------------------------------------------------
// File: ui_groupbox.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/graphics/text/textprocessor.h>
#include <framework/ui/ui_stylesheet.h>
#include "ui_groupbox.h"

F_CLASS_REGISTER(FGroupBox);

// ----------------------------------------------------------------
// Function:	Setup
// Description:	N/A
// ----------------------------------------------------------------
bool FGroupBox::Setup(const FPropertyMapStringKey& Properties)
{
	if (!LSuperClass::Setup(Properties))
		return false;

	Properties.GetPropertyValue("CAPTION", m_Caption);

	return true;
}

// ----------------------------------------------------------------
// Function:	Paint
// Description:	N/A
// ----------------------------------------------------------------
void FGroupBox::Paint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int /*PaintFlags*/) const
{
	const FStyle& Style = GetStyle(pStyleSheet);
	const FFont* pFont = pStyleSheet->GetFont(Style);

	pCanvas->PaintText(Rect, m_Caption, pFont, GetTextColor(pStyleSheet), Style.GetTextStyle());
}

// ----------------------------------------------------------------
// Function:	Arrange
// Description:	N/A
// ----------------------------------------------------------------
void FGroupBox::Arrange(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor)
{
	FSharedPtr<FWidget> Child = GetChild();
	if (Child)
	{
		const FFont* pFont = pStyleSheet->GetFont(GetStyle(pStyleSheet));

		FCanvasRect LayoutRect = m_Arranged.GetLayoutRect(pStyleSheet);
		LayoutRect.TranslateTop(pFont->GetMetrics().m_Height);
		m_Arranged.ArrangeChild(pStyleSheet, pTextProcessor, Child, LayoutRect);
	}
}

// ----------------------------------------------------------------
// Function:	CalculateDesiredSize
// Description:	N/A
// ----------------------------------------------------------------
ivec2 FGroupBox::CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const
{
	FSharedPtr<FWidget> Child = GetChild();
	if (Child)
	{
		const FFont* pFont = pStyleSheet->GetFont(GetStyle(pStyleSheet));
		ivec2 CaptionSize = pTextProcessor->Measure(m_Caption, pFont, 0);
		ivec2 DesiredSize = Child->GetDesiredSize(pStyleSheet, pTextProcessor, LayoutSize);
		DesiredSize.x = FMax(DesiredSize.x, CaptionSize.x);
		DesiredSize.y += pFont->GetMetrics().m_Height;
		return DesiredSize;
	}

	return ivec2(0, 0);
}
