// ----------------------------------------------------------------
// File: ui_flowlayout.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/ui/ui_stylesheet.h>
#include "ui_flowlayout.h"

F_CLASS_REGISTER(FFlowLayoutVertical);
F_CLASS_REGISTER(FFlowLayoutHorizontal);

// ----------------------------------------------------------------
// Function:	Setup
// Description:	N/A
// ----------------------------------------------------------------
bool FFlowLayout::Setup(const FPropertyMapStringKey& Properties)
{
	if (!LSuperClass::Setup(Properties))
		return false;

	Properties.GetPropertyValue("bLineBreak", m_bLineBreak, true);

	return true;
}

// ----------------------------------------------------------------
// Function:	Arrange
// Description:	N/A
// ----------------------------------------------------------------
void FFlowLayout::Arrange(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor)
{
	F_ASSERT(m_LeftAlignedRects.IsEmpty());
	F_ASSERT(m_RightAlignedRects.IsEmpty());

	const FCanvasRect LayoutRect = m_Arranged.GetLayoutRect(pStyleSheet);
	const ivec2 LayoutSize = LayoutRect.GetDimensions();
	const int nChildren = m_Children.GetNum();
	const int iPrimaryAxis = m_ArrangeDirection;
	const int iSecondaryAxis = 1 - iPrimaryAxis;

	const auto ArrangeSequence = [&](FArray<LChildRectPair>& ChildRectsLeft, FArray<LChildRectPair>& ChildRectsRight, int SequenceSize)
	{
		if (m_ArrangeDirection == DIRECTION_HORIZONTAL)
			ArrangeHorizontalSequence(pStyleSheet, pTextProcessor, LayoutRect, ChildRectsLeft, ChildRectsRight, SequenceSize);
		else
			ArrangeVerticalSequence(pStyleSheet, pTextProcessor, LayoutRect, ChildRectsLeft, ChildRectsRight, SequenceSize);

		ChildRectsLeft.Clear();
		ChildRectsRight.Clear();
	};

	const auto ShouldLineBreak = [this, iPrimaryAxis](const ivec2& LayoutSizeLeft, const ivec2& DesiredSize) -> bool
	{
		return DesiredSize[iPrimaryAxis] > LayoutSizeLeft[iPrimaryAxis] && m_bLineBreak;
	};

	LChildRectPair ChildRectPair;
	ivec2 LayoutSizeLeft = LayoutSize;
	ivec2 Position = LayoutRect.GetTopLeftPosition();
	int RowHeight = 0;

	for (int i = 0; i < nChildren; i++)
	{
		const FWidget* pChild = m_Children[i];
		const FStyle& Style = pChild->GetStyle(pStyleSheet);
		const ivec2 DesiredSize = pChild->GetDesiredSize(pStyleSheet, pTextProcessor, LayoutSizeLeft);

		if (ShouldLineBreak(LayoutSizeLeft, DesiredSize))
		{
			ArrangeSequence(m_LeftAlignedRects, m_RightAlignedRects, RowHeight);

			LayoutSizeLeft[iPrimaryAxis] = LayoutSize[iPrimaryAxis];
			LayoutSizeLeft[iSecondaryAxis] -= RowHeight;
			Position[iSecondaryAxis] += RowHeight;
			RowHeight = 0;
		}

		ChildRectPair.m_Rect = FCanvasRect::SizeConstruct(Position, DesiredSize);
		ChildRectPair.m_iChild = i;

		if (m_ArrangeDirection == DIRECTION_HORIZONTAL)
		{
			if (Style.m_HorizontalAlignment == F_RECT_HALIGN_RIGHT && !ShouldLineBreak(LayoutSizeLeft, DesiredSize))
				m_RightAlignedRects.PushBack(ChildRectPair);
			else
				m_LeftAlignedRects.PushBack(ChildRectPair);
		}
		else
		{
			if (Style.m_VerticalAlignment == F_RECT_VALIGN_BOTTOM && !ShouldLineBreak(LayoutSizeLeft, DesiredSize))
				m_RightAlignedRects.PushBack(ChildRectPair);
			else
				m_LeftAlignedRects.PushBack(ChildRectPair);
		}

		LayoutSizeLeft[iPrimaryAxis] -= DesiredSize[iPrimaryAxis];
		RowHeight = FMax(RowHeight, DesiredSize[iSecondaryAxis]);
	}

	ArrangeSequence(m_LeftAlignedRects, m_RightAlignedRects, RowHeight);
}

// ----------------------------------------------------------------
// Function:	ArrangeHorizontalSequence
// Description:	N/A
// ----------------------------------------------------------------
void FFlowLayout::ArrangeHorizontalSequence(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const FCanvasRect& LayoutRect, FArray<LChildRectPair>& ChildRectsLeft, FArray<LChildRectPair>& ChildRectsRight, int SequenceHeight)
{
	int LeftOffset = 0;

	for (int i = 0; i < ChildRectsLeft.GetNum(); i++)
	{
		const int iChild = ChildRectsLeft[i].m_iChild;
		FCanvasRect& rRect = ChildRectsLeft[i].m_Rect;

		rRect.Align(LayoutRect, F_RECT_HALIGN_LEFT, F_RECT_VALIGN_NONE, LeftOffset);
		rRect.SetHeight(SequenceHeight);

		m_Arranged.ArrangeChild(pStyleSheet, pTextProcessor, m_Children[iChild], rRect);

		LeftOffset += rRect.GetWidth();
	}

	if (ChildRectsRight.GetNum() > 0)
	{
		int RightAlignedWidth = 0;
		for (int i = 0; i < ChildRectsRight.GetNum(); i++)
			RightAlignedWidth += ChildRectsRight[i].m_Rect.GetWidth();

		LeftOffset = FMax(LeftOffset, LayoutRect.GetWidth() - RightAlignedWidth);

		for (int i = 0; i < ChildRectsRight.GetNum(); i++)
		{
			const int iChild = ChildRectsRight[i].m_iChild;
			FCanvasRect& rRect = ChildRectsRight[i].m_Rect;

			rRect.Align(LayoutRect, F_RECT_HALIGN_LEFT, F_RECT_VALIGN_NONE, LeftOffset, 0);
			rRect.SetHeight(SequenceHeight);

			m_Arranged.ArrangeChild(pStyleSheet, pTextProcessor, m_Children[iChild], rRect);

			LeftOffset += rRect.GetWidth();
		}
	}
}

// ----------------------------------------------------------------
// Function:	ArrangeVerticalSequence
// Description:	N/A
// ----------------------------------------------------------------
void FFlowLayout::ArrangeVerticalSequence(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const FCanvasRect& LayoutRect, FArray<LChildRectPair>& ChildRectsTop, FArray<LChildRectPair>& ChildRectsBottom, int SequenceWidth)
{
	int TopOffset = 0;

	for (int i = 0; i < ChildRectsTop.GetNum(); i++)
	{
		const int iChild = ChildRectsTop[i].m_iChild;
		FCanvasRect& rRect = ChildRectsTop[i].m_Rect;

		rRect.Align(LayoutRect, F_RECT_HALIGN_NONE, F_RECT_VALIGN_TOP, 0, TopOffset);
		rRect.SetWidth(SequenceWidth);

		m_Arranged.ArrangeChild(pStyleSheet, pTextProcessor, m_Children[iChild], rRect);

		TopOffset += rRect.GetHeight();
	}

	if (ChildRectsBottom.GetNum() > 0)
	{
		int BottomAlignedHeight = 0;
		for (int i = 0; i < ChildRectsBottom.GetNum(); i++)
			BottomAlignedHeight += ChildRectsBottom[i].m_Rect.GetHeight();

		TopOffset = FMax(TopOffset, LayoutRect.GetHeight() - BottomAlignedHeight);

		for (int i = 0; i < ChildRectsBottom.GetNum(); i++)
		{
			const int iChild = ChildRectsBottom[i].m_iChild;
			FCanvasRect& rRect = ChildRectsBottom[i].m_Rect;

			rRect.Align(LayoutRect, F_RECT_HALIGN_NONE, F_RECT_VALIGN_TOP, 0, TopOffset);
			rRect.SetWidth(SequenceWidth);

			m_Arranged.ArrangeChild(pStyleSheet, pTextProcessor, m_Children[iChild], rRect);

			TopOffset += rRect.GetHeight();
		}
	}
}

// ----------------------------------------------------------------
// Function:	CalculateDesiredSize
// Description:	N/A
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
		{
			RunningMaxSize[iSecondaryAxis] = FMax(RunningMaxSize[iSecondaryAxis], ChildDesiredSize[iSecondaryAxis]);
		}
	}

	DesiredSize[iPrimaryAxis] = FMax(DesiredSize[iPrimaryAxis], RunningMaxSize[iPrimaryAxis]);
	DesiredSize[iSecondaryAxis] = FMin(DesiredSize[iSecondaryAxis] + RunningMaxSize[iSecondaryAxis], LayoutSize[iSecondaryAxis]);

	return DesiredSize;
}
