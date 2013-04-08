// ----------------------------------------------------------------
// File: ui_filllayout.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/ui/ui_stylesheet.h>
#include "ui_filllayout.h"

F_CLASS_REGISTER(FFillLayout);

// ----------------------------------------------------------------
// Function:	OnArrange
// Description: N/A
// ----------------------------------------------------------------
void FFillLayout::OnArrange(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, FArrangedWidget& rArrangedWidget)
{
	if (m_Child)
	{
		FCanvasRect LayoutRect = rArrangedWidget.GetLayoutRect(pStyleSheet);
		rArrangedWidget.ArrangeChild(pStyleSheet, pTextProcessor, m_Child, LayoutRect);
	}
}

// ----------------------------------------------------------------
// Function:	CalculateDesiredSize
// Description: N/A
// ----------------------------------------------------------------
ivec2 FFillLayout::CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const
{
	if (m_Child)
		return m_Child->GetDesiredSize(pStyleSheet, pTextProcessor, LayoutSize);

	return LayoutSize;
}
