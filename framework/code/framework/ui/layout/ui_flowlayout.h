// ----------------------------------------------------------------
// File: ui_flowlayout.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/ui/ui_compoundwidget.h>

// ----------------------------------------------------------------
// Class:		FFlowLayout
// Description:	N/A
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

	// Setup widget
	virtual bool Setup(const FPropertyMapStringKey&) override;
	// Arrange children
	virtual void Arrange(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor) override;
	// Calculate desired size
	virtual ivec2 CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const override;

private:
	// Arrange a sequence of left-aligned children
	void ArrangeHorizontalSequence(const FStyleSheet*, FTextProcessor* pTextProcessor, const FCanvasRect& LayoutRect, FArray<LChildRectPair>& ChildRectsLeft, FArray<LChildRectPair>& ChildRectsRight, int SequenceHeight);
	// Arrange a sequence of top-aligned children
	void ArrangeVerticalSequence(const FStyleSheet*, FTextProcessor* pTextProcessor, const FCanvasRect& LayoutRect, FArray<LChildRectPair>& ChildRectsTop, FArray<LChildRectPair>& ChildRectsBottom, int SequenceWidth);

protected:
	// Stored as a member only to not reallocate on every Arrange
	FArray<LChildRectPair> m_LeftAlignedRects;
	// Stored as a member only to not reallocate on every Arrange
	FArray<LChildRectPair> m_RightAlignedRects;
	// The direction we are arranging along
	LDirection m_ArrangeDirection;
	// No line break
	bool m_bLineBreak = true;
};

// ----------------------------------------------------------------
// Class:		FFlowLayoutVertical
// Description:	N/A
// ----------------------------------------------------------------
class FFlowLayoutVertical : public FFlowLayout
{
	F_CLASS_DECLARE(FFlowLayoutVertical, FFlowLayout);

public:
	FFlowLayoutVertical() { m_ArrangeDirection = DIRECTION_VERTICAL; }
};

// ----------------------------------------------------------------
// Class:		FFlowLayoutHorizontal
// Description:	N/A
// ----------------------------------------------------------------
class FFlowLayoutHorizontal : public FFlowLayout
{
	F_CLASS_DECLARE(FFlowLayoutHorizontal, FFlowLayout);

public:
	FFlowLayoutHorizontal() { m_ArrangeDirection = DIRECTION_HORIZONTAL; }
};
