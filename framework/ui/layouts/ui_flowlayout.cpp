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
	enum LDirection
	{
		DIRECTION_HORIZONTAL,
		DIRECTION_VERTICAL,
	};

	// Arrange children
	virtual void OnArrange(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, FArrangedWidget& rArrangedWidget);
	// Calculate desired size
	virtual ivec2 CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const;

private:
	// Arrange a sequence of left-aligned children
	void ArrangeSequenceLeftAlign(const FStyleSheet*, FTextProcessor* pTextProcessor, FArrangedWidget&, const FCanvasRect& LayoutRect, FArray<LChildRectPair>& ChildRects, int SequenceHeight);
	// Arrange a sequence of right-aligned children
	void ArrangeSequenceRightAlign(const FStyleSheet*, FTextProcessor* pTextProcessor, FArrangedWidget&, const FCanvasRect& LayoutRect, FArray<LChildRectPair>& ChildRects, int SequenceHeight);
	// Arrange a sequence of top-aligned children
	void ArrangeSequenceTopAlign(const FStyleSheet*, FTextProcessor* pTextProcessor, FArrangedWidget&, const FCanvasRect& LayoutRect, FArray<LChildRectPair>& ChildRects, int SequenceWidth);
	// Arrange a sequence of bottom-aligned children
	void ArrangeSequenceBottomAlign(const FStyleSheet*, FTextProcessor* pTextProcessor, FArrangedWidget&, const FCanvasRect& LayoutRect, FArray<LChildRectPair>& ChildRects, int SequenceWidth);

protected:
	// The direction we are arranging along
	LDirection m_ArrangeDirection;
};

// ----------------------------------------------------------------
// Class:		FFlowLayoutVertical
// Description: N/A
// ----------------------------------------------------------------
class FFlowLayoutVertical : public FFlowLayout
{
	F_CLASS_DECLARE(FFlowLayoutVertical, FFlowLayout);

public:
	FFlowLayoutVertical() { m_ArrangeDirection = DIRECTION_VERTICAL; }
};
F_CLASS_REGISTER(FFlowLayoutVertical);

// ----------------------------------------------------------------
// Class:		FFlowLayoutHorizontal
// Description: N/A
// ----------------------------------------------------------------
class FFlowLayoutHorizontal : public FFlowLayout
{
	F_CLASS_DECLARE(FFlowLayoutHorizontal, FFlowLayout);

public:
	FFlowLayoutHorizontal() { m_ArrangeDirection = DIRECTION_HORIZONTAL; }
};
F_CLASS_REGISTER(FFlowLayoutHorizontal);

// ----------------------------------------------------------------
// Function:	OnArrange
// Description: N/A
// ----------------------------------------------------------------
void FFlowLayout::OnArrange(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, FArrangedWidget& rArrangedWidget)
{
	const FCanvasRect LayoutRect = rArrangedWidget.GetLayoutRect(pStyleSheet);

	const int nChildren = m_Children.GetLength();
	const int iPrimaryAxis = m_ArrangeDirection;
	const int iSecondaryAxis = 1 - iPrimaryAxis;

	int RowHeight = 0;
	ivec2 Position = LayoutRect.GetTopLeftPosition();
	ivec2 LayoutSize = LayoutRect.GetDimensions();
	ivec2 LayoutSizeLeft = LayoutSize;

	LChildRectPair ChildRectPair;
	FArrayInplace<LChildRectPair, 32, true> LeftAlignedRects;
	FArrayInplace<LChildRectPair, 32, true> RightAlignedRects;

	for (int i = 0; i < nChildren; i++)
	{
		FWidget* pChild = m_Children[i];
		ivec2 DesiredSize = pChild->GetDesiredSize(pStyleSheet, pTextProcessor, LayoutSizeLeft);

		if (DesiredSize[iPrimaryAxis] > LayoutSizeLeft[iPrimaryAxis])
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
	for (int i = 0; i < ChildRects.GetLength(); i++)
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
	for (int i = ChildRects.GetLength(); i--;)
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
	for (int i = 0; i < ChildRects.GetLength(); i++)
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
	for (int i = ChildRects.GetLength(); i--;)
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
	const int nChildren = m_Children.GetLength();
	const int iPrimaryAxis = m_ArrangeDirection;
	const int iSecondaryAxis = 1 - iPrimaryAxis;

	ivec2 DesiredSize(0, 0);
	ivec2 RunningMaxSize(0, 0);

	for (int i = 0; i < nChildren; i++)
	{
		FWidget* pChild = m_Children[i];
		ivec2 ChildDesiredSize = pChild->GetDesiredSize(pStyleSheet, pTextProcessor, LayoutSize);

		RunningMaxSize[iPrimaryAxis] += ChildDesiredSize[iPrimaryAxis];

		if (RunningMaxSize[iPrimaryAxis] > LayoutSize[iPrimaryAxis])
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
