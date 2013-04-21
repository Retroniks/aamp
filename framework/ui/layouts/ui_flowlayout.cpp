// ----------------------------------------------------------------
// File: ui_flowlayout.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/ui/ui_stylesheet.h>
#include <framework/ui/ui_compoundwidget.h>

// ----------------------------------------------------------------
// Class:		FFlowLayout
// Description: N/A
// ----------------------------------------------------------------
class FFlowLayout : public FCompoundWidgetLinear
{
	F_CLASS_DECLARE(FFlowLayout, FCompoundWidgetLinear);

	struct LChildRectPair
	{
		FCanvasRect m_Rect;
		int m_iChild;
	};

public:
	// Arrange children
	virtual void OnArrange(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, FArrangedWidget& rArrangedWidget);
	// Calculate desired size
	virtual ivec2 CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const;

private:
	// Arrange a row of children to left
	void ArrangeLeftAlignedRow(const FStyleSheet*, FTextProcessor* pTextProcessor, FArrangedWidget&, const FCanvasRect& LayoutRect, FArray<LChildRectPair>& ChildRects, int RowHeight);
	// Arrange a row of children to right
	void ArrangeRightAlignedRow(const FStyleSheet*, FTextProcessor* pTextProcessor, FArrangedWidget&, const FCanvasRect& LayoutRect, FArray<LChildRectPair>& ChildRects, int RowHeight);
};

F_CLASS_REGISTER(FFlowLayout);

// ----------------------------------------------------------------
// Function:	OnArrange
// Description: N/A
// ----------------------------------------------------------------
void FFlowLayout::OnArrange(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, FArrangedWidget& rArrangedWidget)
{
	FCanvasRect LayoutRect = rArrangedWidget.GetLayoutRect(pStyleSheet);

	int nChildren = m_Children.GetLength();
	int RowHeight = 0;
	int RowPosition = LayoutRect.GetTop();
	int RowWidthLeft = LayoutRect.GetWidth();
	int HeightLeft = LayoutRect.GetHeight();

	LChildRectPair ChildRectPair;
	FArrayInplace<LChildRectPair, 32> LeftAlignedRects(true);
	FArrayInplace<LChildRectPair, 32> RightAlignedRects(true);

	for (int i = 0; i < nChildren; i++)
	{
		FWidget* pChild = m_Children[i];
		ivec2 DesiredSize = pChild->GetDesiredSize(pStyleSheet, pTextProcessor, ivec2(RowWidthLeft, HeightLeft));

		if (DesiredSize.x > RowWidthLeft)
		{
			ArrangeLeftAlignedRow(pStyleSheet, pTextProcessor, rArrangedWidget, LayoutRect, LeftAlignedRects, RowHeight);
			ArrangeRightAlignedRow(pStyleSheet, pTextProcessor, rArrangedWidget, LayoutRect, RightAlignedRects, RowHeight);

			RightAlignedRects.Clear();
			LeftAlignedRects.Clear();

			RowWidthLeft = LayoutRect.GetWidth();
			RowPosition += RowHeight;
			HeightLeft -= RowHeight;
			RowHeight = 0;
		}

		ChildRectPair.m_Rect = FCanvasRect::SizeConstruct(ivec2(0, RowPosition), DesiredSize);
		ChildRectPair.m_iChild = i;

		if (pChild->GetStyle(pStyleSheet).m_HorizontalAlignment == F_RECT_HALIGN_RIGHT)
			RightAlignedRects.PushBack(ChildRectPair);
		else
			LeftAlignedRects.PushBack(ChildRectPair);

		RowWidthLeft -= DesiredSize.x;
		RowHeight = FMax(RowHeight, DesiredSize.y);
	}

	ArrangeLeftAlignedRow(pStyleSheet, pTextProcessor, rArrangedWidget, LayoutRect, LeftAlignedRects, RowHeight);
	ArrangeRightAlignedRow(pStyleSheet, pTextProcessor, rArrangedWidget, LayoutRect, RightAlignedRects, RowHeight);
}

// ----------------------------------------------------------------
// Function:	ArrangeLeftAlignedRow
// Description: N/A
// ----------------------------------------------------------------
void FFlowLayout::ArrangeLeftAlignedRow(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, FArrangedWidget& rArrangedWidget, const FCanvasRect& LayoutRect, FArray<LChildRectPair>& ChildRects, int RowHeight)
{
	int Offset = 0;

	for (int i = 0; i < ChildRects.GetLength(); i++)
	{
		FCanvasRect& rRect = ChildRects[i].m_Rect;
		int iChild = ChildRects[i].m_iChild;
		int Width = rRect.GetWidth();

		rRect.Align(LayoutRect, F_RECT_HALIGN_LEFT, F_RECT_VALIGN_NONE, Offset);
		rRect.SetHeight(RowHeight);

		rArrangedWidget.ArrangeChild(pStyleSheet, pTextProcessor, m_Children[iChild], rRect);

		Offset += Width;
	}
}

// ----------------------------------------------------------------
// Function:	ArrangeRightAlignedRow
// Description: N/A
// ----------------------------------------------------------------
void FFlowLayout::ArrangeRightAlignedRow(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, FArrangedWidget& rArrangedWidget, const FCanvasRect& LayoutRect, FArray<LChildRectPair>& ChildRects, int RowHeight)
{
	int Offset = 0;

	for (int i = ChildRects.GetLength(); i--;)
	{
		FCanvasRect& rRect = ChildRects[i].m_Rect;
		int iChild = ChildRects[i].m_iChild;
		int Width = rRect.GetWidth();

		rRect.Align(LayoutRect, F_RECT_HALIGN_RIGHT, F_RECT_VALIGN_NONE, Offset);
		rRect.SetHeight(RowHeight);

		rArrangedWidget.ArrangeChild(pStyleSheet, pTextProcessor, m_Children[iChild], rRect);

		Offset -= Width;
	}
}

// ----------------------------------------------------------------
// Function:	CalculateDesiredSize
// Description: N/A
// ----------------------------------------------------------------
ivec2 FFlowLayout::CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const
{
	int nChildren = m_Children.GetLength();
	ivec2 DesiredSize(0, 0);

	// TODO: Handle if we go past LayoutSize.x
	for (int i = 0; i < nChildren; i++)
	{
		FWidget* pChild = m_Children[i];
		ivec2 ChildDesiredSize = pChild->GetDesiredSize(pStyleSheet, pTextProcessor, LayoutSize);

		DesiredSize.x += ChildDesiredSize.x;
		DesiredSize.y = FMax(DesiredSize.y, ChildDesiredSize.y);
	}

	return DesiredSize;
}
