// ----------------------------------------------------------------
// File: ui_filllayout.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/ui/ui_stylesheet.h>
#include "ui_filllayout.h"

F_CLASS_REGISTER(FFillLayout);

// ----------------------------------------------------------------
// Function:	Arrange
// Description:	N/A
// ----------------------------------------------------------------
void FFillLayout::Arrange(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor)
{
	if (m_Child)
	{
		const FCanvasRect LayoutRect = m_Arranged.GetLayoutRect(pStyleSheet);
		m_Arranged.ArrangeChild(pStyleSheet, pTextProcessor, m_Child, LayoutRect);
	}
}

// ----------------------------------------------------------------
// Function:	CalculateDesiredSize
// Description:	N/A
// ----------------------------------------------------------------
ivec2 FFillLayout::CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const
{
	if (m_Child)
		return m_Child->GetDesiredSize(pStyleSheet, pTextProcessor, LayoutSize);

	return LayoutSize;
}
