// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: ui_flowlayout.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/ui/ui_stylesheet.h>
#include "ui_layout.h"

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FFlowLayout
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FFlowLayout : public FLinearLayout
{
	F_CLASS_DECLARE(FFlowLayout, FLinearLayout);

public:
	// Arrange children
	virtual void OnArrange(const FStyleSheet* pStyleSheet, FArrangedWidget& rArrangedWidget, FMemoryAllocatorLinear& rAllocator);
	// Calculate desired size
	ivec2 CalculateDesiredSize(const FStyleSheet* pStyleSheet, const FCanvasRect& LayoutRect) const;

private:
	// Arrange a row of children
	void ArrangeRow(const FStyleSheet*, FArrangedWidget&, FMemoryAllocatorLinear&, FArray<FCanvasRect>& Rects, int iFirstChild, int RowHeight);
};

F_CLASS_REGISTER(FFlowLayout);

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnArrange
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FFlowLayout::OnArrange(const FStyleSheet* pStyleSheet, FArrangedWidget& rArrangedWidget, FMemoryAllocatorLinear& rAllocator)
{
	FCanvasRect LayoutRect = rArrangedWidget.GetLayoutRect(pStyleSheet);

	int nChildren = m_Children.GetLength();
	int RowHeight = 0;
	ivec2 Position = LayoutRect.GetTopLeftPosition();

	FArrayInplace<FCanvasRect, 32> RowRects;

	for (int i = 0; i < nChildren; i++)
	{
		FWidget* pChild = m_Children[i];
		ivec2 DesiredSize = pChild->GetDesiredSize(pStyleSheet, LayoutRect);

		if (Position.x + DesiredSize.x > LayoutRect.GetRight())
		{
			ArrangeRow(pStyleSheet, rArrangedWidget, rAllocator, RowRects, i - RowRects.GetLength(), RowHeight);

			Position.x = LayoutRect.GetLeft();
			Position.y += RowHeight;
			RowHeight = 0;
			RowRects.Clear();
		}

		if (pChild->GetStyle(pStyleSheet).m_HorizontalAlignment == F_RECT_HALIGN_RIGHT)
			Position.x = LayoutRect.GetRight() - DesiredSize.x;

		RowRects.PushBack(FCanvasRect::SizeConstruct(Position, DesiredSize));

		Position.x += DesiredSize.x;
		RowHeight = FMax(RowHeight, DesiredSize.y);
	}

	ArrangeRow(pStyleSheet, rArrangedWidget, rAllocator, RowRects, nChildren - RowRects.GetLength(), RowHeight);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ArrangeRow
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FFlowLayout::ArrangeRow(const FStyleSheet* pStyleSheet, FArrangedWidget& rArrangedWidget, FMemoryAllocatorLinear& rAllocator, FArray<FCanvasRect>& Rects, int iFirstChild, int RowHeight)
{
	for (int i = 0; i < Rects.GetLength(); i++)
	{
		Rects[i].SetHeight(RowHeight);
		rArrangedWidget.ArrangeChild(pStyleSheet, rAllocator, m_Children[iFirstChild + i], Rects[i]);
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CalculateDesiredSize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
ivec2 FFlowLayout::CalculateDesiredSize(const FStyleSheet* pStyleSheet, const FCanvasRect& LayoutRect) const
{
	int nChildren = m_Children.GetLength();
	ivec2 DesiredSize(0, 0);

	for (int i = 0; i < nChildren; i++)
	{
		FWidget* pChild = m_Children[i];
		ivec2 ChildDesiredSize = pChild->GetDesiredSize(pStyleSheet, LayoutRect);

		DesiredSize.x += ChildDesiredSize.x;
		DesiredSize.y = FMax(DesiredSize.y, ChildDesiredSize.y);
	}

	return DesiredSize;
}
