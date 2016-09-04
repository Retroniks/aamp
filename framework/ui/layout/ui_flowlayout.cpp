// ----------------------------------------------------------------
// File: ui_flowlayout.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/ui/ui_stylesheet.h>
#include "ui_flowlayout.h"

F_CLASS_REGISTER(FFlowLayoutVertical);
F_CLASS_REGISTER(FFlowLayoutHorizontal);

// ----------------------------------------------------------------
// Function:	Construct
// Description: N/A
// ----------------------------------------------------------------
bool FFlowLayout::Construct(const FPropertyMapStringKey& Properties)
{
	if (!LSuperClass::Construct(Properties))
		return false;

	Properties.GetPropertyValue("BLINEBREAK", m_bLineBreak, true);

	return true;
}

// ----------------------------------------------------------------
// Function:	OnArrange
// Description: N/A
// ----------------------------------------------------------------
void FFlowLayout::OnArrange(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, FArrangedWidget& rArrangedWidget)
{
	const FCanvasRect LayoutRect = rArrangedWidget.GetLayoutRect(pStyleSheet);

	const int nChildren = m_Children.GetNum();
	const int iPrimaryAxis = m_ArrangeDirection;
	const int iSecondaryAxis = 1 - iPrimaryAxis;

	const ivec2 LayoutSize = LayoutRect.GetDimensions();
	ivec2 LayoutSizeLeft = LayoutSize;
	ivec2 Position = LayoutRect.GetTopLeftPosition();
	int RowHeight = 0;

	LChildRectPair ChildRectPair;
	FArrayInplace<LChildRectPair, 32, true> LeftAlignedRects;
	FArrayInplace<LChildRectPair, 32, true> RightAlignedRects;

	for (int i = 0; i < nChildren; i++)
	{
		const FWidget* pChild = m_Children[i];
		const ivec2 DesiredSize = pChild->GetDesiredSize(pStyleSheet, pTextProcessor, LayoutSizeLeft);

		if (m_bLineBreak && DesiredSize[iPrimaryAxis] > LayoutSizeLeft[iPrimaryAxis])
		{
			if (m_ArrangeDirection == DIRECTION_HORIZONTAL)
			{
				ArrangeSequenceLeftAlign(pStyleSheet, pTextProcessor, rArrangedWidget, LayoutRect, LeftAlignedRects, RowHeight);
				ArrangeSequenceRightAlign(pStyleSheet, pTextProcessor, rArrangedWidget, LayoutRect, RightAlignedRects, RowHeight);
			}
			else
			{
				ArrangeSequenceTopAlign(pStyleSheet, pTextProcessor, rArrangedWidget, LayoutRect, LeftAlignedRects, RowHeight);
				ArrangeSequenceBottomAlign(pStyleSheet, pTextProcessor, rArrangedWidget, LayoutRect, RightAlignedRects, RowHeight);
			}

			RightAlignedRects.Clear();
			LeftAlignedRects.Clear();

			LayoutSizeLeft[iPrimaryAxis] = LayoutSize[iPrimaryAxis];
			LayoutSizeLeft[iSecondaryAxis] -= RowHeight;
			Position[iSecondaryAxis] += RowHeight;
			RowHeight = 0;
		}

		ChildRectPair.m_Rect = FCanvasRect::SizeConstruct(Position, DesiredSize);
		ChildRectPair.m_iChild = i;

		const FStyle& Style = pChild->GetStyle(pStyleSheet);

		if (m_ArrangeDirection == DIRECTION_HORIZONTAL)
		{
			if (Style.m_HorizontalAlignment == F_RECT_HALIGN_RIGHT)
				RightAlignedRects.PushBack(ChildRectPair);
			else
				LeftAlignedRects.PushBack(ChildRectPair);
		}
		else
		{
			if (Style.m_VerticalAlignment == F_RECT_VALIGN_BOTTOM)
				RightAlignedRects.PushBack(ChildRectPair);
			else
				LeftAlignedRects.PushBack(ChildRectPair);
		}

		LayoutSizeLeft[iPrimaryAxis] -= DesiredSize[iPrimaryAxis];
		RowHeight = FMax(RowHeight, DesiredSize[iSecondaryAxis]);
	}

	if (m_ArrangeDirection == DIRECTION_HORIZONTAL)
	{
		ArrangeSequenceLeftAlign(pStyleSheet, pTextProcessor, rArrangedWidget, LayoutRect, LeftAlignedRects, RowHeight);
		ArrangeSequenceRightAlign(pStyleSheet, pTextProcessor, rArrangedWidget, LayoutRect, RightAlignedRects, RowHeight);
	}
	else
	{
		ArrangeSequenceTopAlign(pStyleSheet, pTextProcessor, rArrangedWidget, LayoutRect, LeftAlignedRects, RowHeight);
		ArrangeSequenceBottomAlign(pStyleSheet, pTextProcessor, rArrangedWidget, LayoutRect, RightAlignedRects, RowHeight);
	}
}

// ----------------------------------------------------------------
// Function:	ArrangeSequenceLeftAlign
// Description: N/A
// ----------------------------------------------------------------
void FFlowLayout::ArrangeSequenceLeftAlign(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, FArrangedWidget& rArrangedWidget, const FCanvasRect& LayoutRect, FArray<LChildRectPair>& ChildRects, int SequenceHeight)
{
	int Offset = 0;
	for (int i = 0; i < ChildRects.GetNum(); i++)
	{
		FCanvasRect& rRect = ChildRects[i].m_Rect;
		int iChild = ChildRects[i].m_iChild;

		rRect.Align(LayoutRect, F_RECT_HALIGN_LEFT, F_RECT_VALIGN_NONE, Offset);
		rRect.SetHeight(SequenceHeight);

		rArrangedWidget.ArrangeChild(pStyleSheet, pTextProcessor, m_Children[iChild], rRect);

		Offset += rRect.GetWidth();
	}
}

// ----------------------------------------------------------------
// Function:	ArrangeSequenceRightAlign
// Description: N/A
// ----------------------------------------------------------------
void FFlowLayout::ArrangeSequenceRightAlign(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, FArrangedWidget& rArrangedWidget, const FCanvasRect& LayoutRect, FArray<LChildRectPair>& ChildRects, int SequenceHeight)
{
	int Offset = 0;
	for (int i = ChildRects.GetNum(); i--;)
	{
		FCanvasRect& rRect = ChildRects[i].m_Rect;
		int iChild = ChildRects[i].m_iChild;

		rRect.Align(LayoutRect, F_RECT_HALIGN_RIGHT, F_RECT_VALIGN_NONE, Offset, 0);
		rRect.SetHeight(SequenceHeight);

		rArrangedWidget.ArrangeChild(pStyleSheet, pTextProcessor, m_Children[iChild], rRect);

		Offset -= rRect.GetWidth();
	}
}

// ----------------------------------------------------------------
// Function:	ArrangeSequenceTopAlign
// Description: N/A
// ----------------------------------------------------------------
void FFlowLayout::ArrangeSequenceTopAlign(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, FArrangedWidget& rArrangedWidget, const FCanvasRect& LayoutRect, FArray<LChildRectPair>& ChildRects, int SequenceWidth)
{
	int Offset = 0;
	for (int i = 0; i < ChildRects.GetNum(); i++)
	{
		FCanvasRect& rRect = ChildRects[i].m_Rect;
		int iChild = ChildRects[i].m_iChild;

		rRect.Align(LayoutRect, F_RECT_HALIGN_NONE, F_RECT_VALIGN_TOP, 0, Offset);
		rRect.SetWidth(SequenceWidth);

		rArrangedWidget.ArrangeChild(pStyleSheet, pTextProcessor, m_Children[iChild], rRect);

		Offset += rRect.GetHeight();
	}
}

// ----------------------------------------------------------------
// Function:	ArrangeSequenceBottomAlign
// Description: N/A
// ----------------------------------------------------------------
void FFlowLayout::ArrangeSequenceBottomAlign(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, FArrangedWidget& rArrangedWidget, const FCanvasRect& LayoutRect, FArray<LChildRectPair>& ChildRects, int SequenceWidth)
{
	int Offset = 0;
	for (int i = ChildRects.GetNum(); i--;)
	{
		FCanvasRect& rRect = ChildRects[i].m_Rect;
		int iChild = ChildRects[i].m_iChild;

		rRect.Align(LayoutRect, F_RECT_HALIGN_NONE, F_RECT_VALIGN_BOTTOM, Offset, 0);
		rRect.SetWidth(SequenceWidth);

		rArrangedWidget.ArrangeChild(pStyleSheet, pTextProcessor, m_Children[iChild], rRect);

		Offset -= rRect.GetHeight();
	}
}

// ----------------------------------------------------------------
// Function:	CalculateDesiredSize
// Description: N/A
// ----------------------------------------------------------------
ivec2 FFlowLayout::CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const
{
	const int nChildren = m_Children.GetNum();
	const int iPrimaryAxis = m_ArrangeDirection;
	const int iSecondaryAxis = 1 - iPrimaryAxis;

	ivec2 DesiredSize(0, 0);
	ivec2 RunningMaxSize(0, 0);

	for (int i = 0; i < nChildren; i++)
	{
		const FWidget* pChild = m_Children[i];
		const ivec2 ChildDesiredSize = pChild->GetDesiredSize(pStyleSheet, pTextProcessor, LayoutSize);

		RunningMaxSize[iPrimaryAxis] += ChildDesiredSize[iPrimaryAxis];

		if (m_bLineBreak && RunningMaxSize[iPrimaryAxis] > LayoutSize[iPrimaryAxis])
		{
			// We went past the layout size	so line break
			DesiredSize[iPrimaryAxis] = LayoutSize[iPrimaryAxis];
			DesiredSize[iSecondaryAxis] += RunningMaxSize[iSecondaryAxis];
			RunningMaxSize = ChildDesiredSize;
		}
		else
			RunningMaxSize[iSecondaryAxis] = FMax(RunningMaxSize[iSecondaryAxis], ChildDesiredSize[iSecondaryAxis]);
	}

	DesiredSize[iPrimaryAxis] = FMax(DesiredSize[iPrimaryAxis], RunningMaxSize[iPrimaryAxis]);
	DesiredSize[iSecondaryAxis] = FMin(DesiredSize[iSecondaryAxis] + RunningMaxSize[iSecondaryAxis], LayoutSize[iSecondaryAxis]);

	return DesiredSize;
}
