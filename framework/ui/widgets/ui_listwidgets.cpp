// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: ui_listwidgets.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/graphics/text/textprocessor.h>
#include <framework/ui/ui_stylesheet.h>
#include "ui_listwidgets.h"

F_CLASS_REGISTER(FIconStringListWidget);

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnPaint
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FIconStringListWidget::OnPaint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const
{
	LSuperClass::OnPaint(pStyleSheet, pCanvas, Rect, PaintFlags);

	const FUIBrush& Brush = pStyleSheet->FindBrush(m_IconName);
	const FSharedPtr<FFont>& Font = pStyleSheet->GetFont(F_UI_TYPEFACE_DEFAULT);

	FCanvasRect ContentRect = Rect - GetPadding(pStyleSheet);

	FCanvasRect IconRect = ContentRect;
	IconRect.SetRight(IconRect.GetLeft() + Brush.GetWidth());
	Brush.Paint(pCanvas, IconRect);

	FCanvasRect TextRect = ContentRect;
	TextRect.MoveLeft(Brush.GetWidth() + 4);
	pCanvas->PaintText(TextRect, m_Text, Font, pStyleSheet->GetColor(F_UI_COLOR_TEXT), F_TEXTSTYLE_ALIGN_V_CENTER);

	if (IsSelected())
	{
		pStyleSheet->PaintBrush(pCanvas, "HIGHLIGHT", ContentRect);
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CalculateDesiredSize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
ivec2 FIconStringListWidget::CalculateDesiredSize(const FStyleSheet* pStyleSheet, const FCanvasRect& LayoutRect) const
{
	if (m_CachedDesiredSize.IsDirty(pStyleSheet))
	{
		const FSharedPtr<FFont>& Font = pStyleSheet->GetFont(F_UI_TYPEFACE_DEFAULT);
		ivec2 DesiredSize = FTextProcessor::Measure(m_Text, Font);

		const FUIBrush& Brush = pStyleSheet->FindBrush(m_IconName);
		DesiredSize.x += Brush.GetWidth() + 4;
		DesiredSize.y = FMax(DesiredSize.y, Brush.GetHeight());

		m_CachedDesiredSize.Refresh(pStyleSheet, DesiredSize);
	}

	return m_CachedDesiredSize;
}
