// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: ui_stackpanel.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/ui/widgets/ui_scrollbar.h>
#include "ui_stackpanel.h"

F_CLASS_REGISTER(FStackPanel);

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnArrange
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FStackPanel::OnArrange(FUIStyle* pStyle, FArrangedWidget& rArrangedWidget)
{
	const int nChildren = m_Children.GetLength();
	FCanvasRect LayoutRect = rArrangedWidget.GetLayoutRect();

	int StackLength = 0;

	for (int i = 0; i < nChildren; i++)
	{
		FWidget* pChild = m_Children[i];
		ivec2 DesiredSize = pChild->GetDesiredSize(pStyle, LayoutRect);

		int PositionOffset = StackLength;
		StackLength += DesiredSize.y;

		FCanvasRect ChildRect = FCanvasRect::SizeConstruct(ivec2(LayoutRect.GetWidth(), DesiredSize.y));

		ChildRect.Align(LayoutRect, F_RECT_HALIGN_RIGHT, F_RECT_VALIGN_TOP, 0, m_PositionOffset + PositionOffset);
		ChildRect = pChild->Align(pStyle, ChildRect);

		rArrangedWidget.ArrangeChild(pStyle, pChild, ChildRect);
	}

	// Update scrollbar
	if (m_ScrollBar)
		m_ScrollBar->SetHeights(LayoutRect.GetHeight(), StackLength);
}
