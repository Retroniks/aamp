// ----------------------------------------------------------------
// File: ui_listwidgets.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/graphics/text/textprocessor.h>
#include <framework/ui/ui_stylesheet.h>
#include <framework/ui/ui.h>
#include "ui_listwidgets.h"

F_CLASS_REGISTER(FIconStringListWidget);

// ----------------------------------------------------------------
// Function:	FIconStringListWidget
// Description:	N/A
// ----------------------------------------------------------------
FIconStringListWidget::FIconStringListWidget()
{
	// Optimize for rendering speed
	GetFlagsRef().Add(FLAG_NO_CLIP);
	GetFlagsRef().Add(FLAG_NO_NEW_LAYER);
}

// ----------------------------------------------------------------
// Function:	Paint
// Description:	N/A
// ----------------------------------------------------------------
void FIconStringListWidget::Paint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const
{
	LSuperClass::Paint(pStyleSheet, pCanvas, Rect, PaintFlags);

	const FStyle& Style = GetStyle(pStyleSheet);
	const FFont* pFont = pStyleSheet->GetFont(Style);
	const FCanvasRect ContentRect = GetContentRect(pStyleSheet, Rect);
	if (ContentRect.GetWidth() <= 0 || ContentRect.GetHeight() <= 0)
		return;

	// Paint selection
	PaintSelection(pStyleSheet, pCanvas, ContentRect, PaintFlags);

	// Create new layer if needed
	if (Style.HasBrush() || IsSelected())
		pCanvas->NewLayer();

	// Paint icon and text
	FCanvasRect TextRect = ContentRect;

	if (m_IconName.IsValidKey())
	{
		const FStyleBrush& Brush = pStyleSheet->FindBrush(m_IconName);
		if (Brush.GetWidth() > 0)
		{
			FCanvasRect IconRect = ContentRect;
			IconRect.SetRight(IconRect.GetLeft() + Brush.GetWidth());
			Brush.Paint(pCanvas, IconRect);

			TextRect.TranslateLeft(Brush.GetWidth() + GetUserInterface()->ScaleToDisplay(4));
		}
	}

	pCanvas->PaintText(TextRect, m_Text, pFont, GetTextColor(pStyleSheet), F_TEXTSTYLE_ALIGN_V_CENTER | Style.GetTextStyle());
}

// ----------------------------------------------------------------
// Function:	CalculateDesiredSize
// Description:	N/A
// ----------------------------------------------------------------
ivec2 FIconStringListWidget::CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& /*LayoutSize*/) const
{
	if (m_CachedDesiredSize.IsDirty(pStyleSheet))
	{
		const FFont* pFont = pStyleSheet->GetFont(GetStyle(pStyleSheet));
		ivec2 DesiredSize = pTextProcessor->Measure(m_Text, pFont, 0);

		if (m_IconName.IsValidKey())
		{
			const FStyleBrush& Brush = pStyleSheet->FindBrush(m_IconName);
			if (Brush.GetWidth() > 0)
			{
				DesiredSize.x += Brush.GetWidth() + GetUserInterface()->ScaleToDisplay(4);
				DesiredSize.y = FMax(DesiredSize.y, Brush.GetHeight());
			}
		}

		m_CachedDesiredSize.Refresh(pStyleSheet, DesiredSize);
	}

	return m_CachedDesiredSize;
}
