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

	struct LChildRectPair
	{
		FCanvasRect m_Rect;
		int m_iChild;
	};

public:
	// Arrange children
	virtual void OnArrange(const FStyleSheet* pStyleSheet, FArrangedWidget& rArrangedWidget, FMemoryAllocatorLinear& rAllocator);
	// Calculate desired size
	virtual ivec2 CalculateDesiredSize(const FStyleSheet* pStyleSheet, const ivec2& LayoutSize) const;

private:
	// Arrange a row of children to left
	void ArrangeLeftAlignedRow(const FStyleSheet*, FArrangedWidget&, FMemoryAllocatorLinear&, const FCanvasRect& LayoutRect, FArray<LChildRectPair>& ChildRects, int RowHeight);
	// Arrange a row of children to right
	void ArrangeRightAlignedRow(const FStyleSheet*, FArrangedWidget&, FMemoryAllocatorLinear&, const FCanvasRect& LayoutRect, FArray<LChildRectPair>& ChildRects, int RowHeight);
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
	int RowPosition = LayoutRect.GetTop();
	int RowFreeSpace = LayoutRect.GetWidth();

	LChildRectPair ChildRectPair;
	FArrayInplace<LChildRectPair, 32> LeftAlignedRects;
	FArrayInplace<LChildRectPair, 32> RightAlignedRects;

	for (int i = 0; i < nChildren; i++)
	{
		FWidget* pChild = m_Children[i];
		ivec2 DesiredSize = pChild->GetDesiredSize(pStyleSheet, LayoutRect.GetDimensions());

		if (DesiredSize.x > RowFreeSpace)
		{
			ArrangeLeftAlignedRow(pStyleSheet, rArrangedWidget, rAllocator, LayoutRect, LeftAlignedRects, RowHeight);
			ArrangeRightAlignedRow(pStyleSheet, rArrangedWidget, rAllocator, LayoutRect, RightAlignedRects, RowHeight);

			RightAlignedRects.Clear();
			LeftAlignedRects.Clear();

			RowFreeSpace = LayoutRect.GetWidth();
			RowPosition += RowHeight;
			RowHeight = 0;
		}

		ChildRectPair.m_Rect = FCanvasRect::SizeConstruct(ivec2(0, RowPosition), DesiredSize);
		ChildRectPair.m_iChild = i;

		if (pChild->GetStyle(pStyleSheet).m_HorizontalAlignment == F_RECT_HALIGN_RIGHT)
			RightAlignedRects.PushBack(ChildRectPair);
		else
			LeftAlignedRects.PushBack(ChildRectPair);

		RowFreeSpace -= DesiredSize.x;
		RowHeight = FMax(RowHeight, DesiredSize.y);
	}

	ArrangeLeftAlignedRow(pStyleSheet, rArrangedWidget, rAllocator, LayoutRect, LeftAlignedRects, RowHeight);
	ArrangeRightAlignedRow(pStyleSheet, rArrangedWidget, rAllocator, LayoutRect, RightAlignedRects, RowHeight);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ArrangeLeftAlignedRow
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FFlowLayout::ArrangeLeftAlignedRow(const FStyleSheet* pStyleSheet, FArrangedWidget& rArrangedWidget, FMemoryAllocatorLinear& rAllocator, const FCanvasRect& LayoutRect, FArray<LChildRectPair>& ChildRects, int RowHeight)
{
	int Offset = 0;

	for (int i = 0; i < ChildRects.GetLength(); i++)
	{
		FCanvasRect& rRect = ChildRects[i].m_Rect;
		int iChild = ChildRects[i].m_iChild;
		int Width = rRect.GetWidth();

		rRect.Align(LayoutRect, F_RECT_HALIGN_LEFT, F_RECT_VALIGN_NONE, Offset);
		rRect.SetHeight(RowHeight);

		rArrangedWidget.ArrangeChild(pStyleSheet, rAllocator, m_Children[iChild], rRect);

		Offset += Width;
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ArrangeRightAlignedRow
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FFlowLayout::ArrangeRightAlignedRow(const FStyleSheet* pStyleSheet, FArrangedWidget& rArrangedWidget, FMemoryAllocatorLinear& rAllocator, const FCanvasRect& LayoutRect, FArray<LChildRectPair>& ChildRects, int RowHeight)
{
	int Offset = 0;

	for (int i = ChildRects.GetLength(); i--;)
	{
		FCanvasRect& rRect = ChildRects[i].m_Rect;
		int iChild = ChildRects[i].m_iChild;
		int Width = rRect.GetWidth();

		rRect.Align(LayoutRect, F_RECT_HALIGN_RIGHT, F_RECT_VALIGN_NONE, Offset);
		rRect.SetHeight(RowHeight);

		rArrangedWidget.ArrangeChild(pStyleSheet, rAllocator, m_Children[iChild], rRect);

		Offset -= Width;
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CalculateDesiredSize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
ivec2 FFlowLayout::CalculateDesiredSize(const FStyleSheet* pStyleSheet, const ivec2& LayoutSize) const
{
	int nChildren = m_Children.GetLength();
	ivec2 DesiredSize(0, 0);

	for (int i = 0; i < nChildren; i++)
	{
		FWidget* pChild = m_Children[i];
		ivec2 ChildDesiredSize = pChild->GetDesiredSize(pStyleSheet, LayoutSize);

		DesiredSize.x += ChildDesiredSize.x;
		DesiredSize.y = FMax(DesiredSize.y, ChildDesiredSize.y);
	}

	return DesiredSize;
}
