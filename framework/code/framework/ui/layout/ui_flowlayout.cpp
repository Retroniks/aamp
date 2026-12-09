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

	const int nChildren = m_Children.GetNum();
	const int iPrimaryAxis = m_ArrangeDirection;
	const int iSecondaryAxis = 1 - iPrimaryAxis;

	const ivec2 LayoutSize = LayoutRect.GetDimensions();
	ivec2 LayoutSizeLeft = LayoutSize;
	ivec2 Position = LayoutRect.GetTopLeftPosition();
	int RowHeight = 0;

	LChildRectPair ChildRectPair;

	for (int i = 0; i < nChildren; i++)
	{
		const FWidget* pChild = m_Children[i];
		const ivec2 DesiredSize = pChild->GetDesiredSize(pStyleSheet, pTextProcessor, LayoutSizeLeft);
		const bool bFitsOnRow = DesiredSize[iPrimaryAxis] <= LayoutSizeLeft[iPrimaryAxis];

		if (!bFitsOnRow && m_bLineBreak)
		{
			if (m_ArrangeDirection == DIRECTION_HORIZONTAL)
				ArrangeHorizontalSequence(pStyleSheet, pTextProcessor, LayoutRect, m_LeftAlignedRects, m_RightAlignedRects, RowHeight);
			else
				ArrangeVerticalSequence(pStyleSheet, pTextProcessor, LayoutRect, m_LeftAlignedRects, m_RightAlignedRects, RowHeight);

			m_RightAlignedRects.Clear();
			m_LeftAlignedRects.Clear();

			LayoutSizeLeft[iPrimaryAxis] = LayoutSize[iPrimaryAxis];
			LayoutSizeLeft[iSecondaryAxis] -= RowHeight;
			Position[iSecondaryAxis] += RowHeight;
			RowHeight = 0;
		}

		ChildRectPair.m_Rect = FCanvasRect::SizeConstruct(Position, DesiredSize);
		ChildRectPair.m_iChild = i;

		const FStyle& Style = pChild->GetStyle(pStyleSheet);
		const bool bCanAlignAtEnd = bFitsOnRow || !m_bLineBreak;

		if (m_ArrangeDirection == DIRECTION_HORIZONTAL)
		{
			if (Style.m_HorizontalAlignment == F_RECT_HALIGN_RIGHT && bCanAlignAtEnd)
				m_RightAlignedRects.PushBack(ChildRectPair);
			else
				m_LeftAlignedRects.PushBack(ChildRectPair);
		}
		else
		{
			if (Style.m_VerticalAlignment == F_RECT_VALIGN_BOTTOM && bCanAlignAtEnd)
				m_RightAlignedRects.PushBack(ChildRectPair);
			else
				m_LeftAlignedRects.PushBack(ChildRectPair);
		}

		LayoutSizeLeft[iPrimaryAxis] -= DesiredSize[iPrimaryAxis];
		RowHeight = FMax(RowHeight, DesiredSize[iSecondaryAxis]);
	}

	if (m_ArrangeDirection == DIRECTION_HORIZONTAL)
		ArrangeHorizontalSequence(pStyleSheet, pTextProcessor, LayoutRect, m_LeftAlignedRects, m_RightAlignedRects, RowHeight);
	else
		ArrangeVerticalSequence(pStyleSheet, pTextProcessor, LayoutRect, m_LeftAlignedRects, m_RightAlignedRects, RowHeight);

	m_LeftAlignedRects.Clear();
	m_RightAlignedRects.Clear();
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

	for (int Offset = 0, i = ChildRectsRight.GetNum(); i--;)
	{
		const int iChild = ChildRectsRight[i].m_iChild;
		FCanvasRect& rRect = ChildRectsRight[i].m_Rect;

		if (!m_bLineBreak)
		{
			const int AvailableWidth = LayoutRect.GetWidth() + Offset - LeftOffset;
			if (AvailableWidth <= 0)
				break;

			rRect.SetWidth(FMin(rRect.GetWidth(), AvailableWidth));
		}

		rRect.Align(LayoutRect, F_RECT_HALIGN_RIGHT, F_RECT_VALIGN_NONE, Offset, 0);
		rRect.SetHeight(SequenceHeight);

		m_Arranged.ArrangeChild(pStyleSheet, pTextProcessor, m_Children[iChild], rRect);

		Offset -= rRect.GetWidth();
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

	for (int Offset = 0, i = ChildRectsBottom.GetNum(); i--;)
	{
		const int iChild = ChildRectsBottom[i].m_iChild;
		FCanvasRect& rRect = ChildRectsBottom[i].m_Rect;

		if (!m_bLineBreak)
		{
			const int AvailableHeight = LayoutRect.GetHeight() + Offset - TopOffset;
			if (AvailableHeight <= 0)
				break;

			rRect.SetHeight(FMin(rRect.GetHeight(), AvailableHeight));
		}

		rRect.Align(LayoutRect, F_RECT_HALIGN_NONE, F_RECT_VALIGN_BOTTOM, 0, Offset);
		rRect.SetWidth(SequenceWidth);

		m_Arranged.ArrangeChild(pStyleSheet, pTextProcessor, m_Children[iChild], rRect);

		Offset -= rRect.GetHeight();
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
			RunningMaxSize[iSecondaryAxis] = FMax(RunningMaxSize[iSecondaryAxis], ChildDesiredSize[iSecondaryAxis]);
	}

	DesiredSize[iPrimaryAxis] = FMax(DesiredSize[iPrimaryAxis], RunningMaxSize[iPrimaryAxis]);
	DesiredSize[iSecondaryAxis] = FMin(DesiredSize[iSecondaryAxis] + RunningMaxSize[iSecondaryAxis], LayoutSize[iSecondaryAxis]);

	return DesiredSize;
}
