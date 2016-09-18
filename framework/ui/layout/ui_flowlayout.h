// ----------------------------------------------------------------
// File: ui_flowlayout.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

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

	FFlowLayout() : m_bLineBreak(true) { }

	// Construct widget
	virtual bool Construct(const FPropertyMapStringKey&) override;
	// Arrange children
	virtual void OnArrange(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, FArrangedWidget& rArrangedWidget) override;
	// Calculate desired size
	virtual ivec2 CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const override;

private:
	// Arrange a sequence of left-aligned children
	void ArrangeSequenceLeftAlign(const FStyleSheet*, FTextProcessor* pTextProcessor, FArrangedWidget&, const FCanvasRect& LayoutRect, FArrayPOD<LChildRectPair>& ChildRects, int SequenceHeight);
	// Arrange a sequence of right-aligned children
	void ArrangeSequenceRightAlign(const FStyleSheet*, FTextProcessor* pTextProcessor, FArrangedWidget&, const FCanvasRect& LayoutRect, FArrayPOD<LChildRectPair>& ChildRects, int SequenceHeight);
	// Arrange a sequence of top-aligned children
	void ArrangeSequenceTopAlign(const FStyleSheet*, FTextProcessor* pTextProcessor, FArrangedWidget&, const FCanvasRect& LayoutRect, FArrayPOD<LChildRectPair>& ChildRects, int SequenceWidth);
	// Arrange a sequence of bottom-aligned children
	void ArrangeSequenceBottomAlign(const FStyleSheet*, FTextProcessor* pTextProcessor, FArrangedWidget&, const FCanvasRect& LayoutRect, FArrayPOD<LChildRectPair>& ChildRects, int SequenceWidth);

protected:
	// The direction we are arranging along
	LDirection m_ArrangeDirection;
	// No line break
	bool m_bLineBreak;

	// These are stored as a member only to no reallocate every OnArrange
	FArrayPOD<LChildRectPair> m_LeftAlignedRects;
	FArrayPOD<LChildRectPair> m_RightAlignedRects;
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
