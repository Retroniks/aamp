// ----------------------------------------------------------------
// File: ui_splitlayout.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/ui/ui_stylesheet.h>
#include <framework/ui/ui_compoundwidget.h>

// ----------------------------------------------------------------
// Class:		FSplitLayout
// Description:	N/A
// ----------------------------------------------------------------
class FSplitLayout : public FCompoundWidgetLinear
{
	F_CLASS_DECLARE(FSplitLayout, FCompoundWidgetLinear);

public:
	enum LSplitPosition
	{
		SPLIT_FIXED,
		SPLIT_FIRST_DECIDES,
		SPLIT_SECOND_DECIDES,
	};

	// Setup
	virtual bool Setup(const FPropertyMapStringKey&) override;

protected:
	LSplitPosition m_SplitPosition;
	fp32 m_FixedPercentage;
};

// ----------------------------------------------------------------
// Function:	Setup
// Description:	N/A
// ----------------------------------------------------------------
bool FSplitLayout::Setup(const FPropertyMapStringKey& Properties)
{
	if (!LSuperClass::Setup(Properties))
		return false;

	const char* ppSplitPositionTable[] = { "fixed", "first", "second" };

	m_SplitPosition = Properties.ParseEnum("SPLITPOSITION", ppSplitPositionTable, SPLIT_FIXED);
	m_FixedPercentage = FClamp01( Properties.ReturnPropertyValue<fp32>("SPLITPERCENTAGE", 50.0f) / 100.0f );

	return true;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Class:		FSplitLayoutVertical
// Description:	N/A
// ----------------------------------------------------------------
class FSplitLayoutVertical : public FSplitLayout
{
	F_CLASS_DECLARE(FSplitLayoutVertical, FSplitLayout);

public:
	// Arrange children
	virtual void Arrange(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor) override;
	// Calculate desired size
	virtual ivec2 CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const override;
};

F_CLASS_REGISTER(FSplitLayoutVertical);

// ----------------------------------------------------------------
// Function:	Arrange
// Description:	N/A
// ----------------------------------------------------------------
void FSplitLayoutVertical::Arrange(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor)
{
	const int nChildren = GetNumChildren();
	F_ASSERT_MSG(nChildren <= 2, "A split layout cannot have more than two children");

	FCanvasRect LayoutRect = m_Arranged.GetLayoutRect(pStyleSheet);
	FCanvasRect Rect0 = LayoutRect;
	FCanvasRect Rect1 = LayoutRect;

	int DividerPosition = 0;

	if (m_SplitPosition == FSplitLayout::SPLIT_FIXED)
		DividerPosition = FMath::RoundToInt32(m_FixedPercentage * LayoutRect.GetHeight());
	else if (m_SplitPosition == FSplitLayout::SPLIT_FIRST_DECIDES)
		DividerPosition = GetChild(0)->GetDesiredSize(pStyleSheet, pTextProcessor, LayoutRect.GetDimensions(), false, true).y;
	else if (m_SplitPosition == FSplitLayout::SPLIT_SECOND_DECIDES)
		DividerPosition = LayoutRect.GetHeight() - GetChild(1)->GetDesiredSize(pStyleSheet, pTextProcessor, LayoutRect.GetDimensions(), false, true).y;

	Rect0.TranslateBottom(-(LayoutRect.GetHeight() - DividerPosition));
	Rect1.TranslateTop(DividerPosition);

	if (nChildren > 0)
		m_Arranged.ArrangeChild(pStyleSheet, pTextProcessor, GetChild(0), Rect0);
	if (nChildren > 1)
		m_Arranged.ArrangeChild(pStyleSheet, pTextProcessor, GetChild(1), Rect1);
}

// ----------------------------------------------------------------
// Function:	CalculateDesiredSize
// Description:	N/A
// ----------------------------------------------------------------
ivec2 FSplitLayoutVertical::CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const
{
	const int nChildren = GetNumChildren();
	ivec2 DesiredSize(0, 0);

	if (nChildren > 0)
		DesiredSize += GetChild(0)->GetDesiredSize(pStyleSheet, pTextProcessor, LayoutSize);

	if (nChildren > 1)
	{
		ivec2 ChildDesiredSize = GetChild(1)->GetDesiredSize(pStyleSheet, pTextProcessor, LayoutSize);
		DesiredSize.x = FMax(DesiredSize.x, ChildDesiredSize.x);
		DesiredSize.y += ChildDesiredSize.y;
	}

	return DesiredSize;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Class:		FSplitLayoutHorizontal
// Description:	N/A
// ----------------------------------------------------------------
class FSplitLayoutHorizontal : public FSplitLayout
{
	F_CLASS_DECLARE(FSplitLayoutHorizontal, FSplitLayout);

public:
	// Arrange children
	virtual void Arrange(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor) override;
	// Calculate desired size
	virtual ivec2 CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const override;
};

F_CLASS_REGISTER(FSplitLayoutHorizontal);

// ----------------------------------------------------------------
// Function:	Arrange
// Description:	N/A
// ----------------------------------------------------------------
void FSplitLayoutHorizontal::Arrange(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor)
{
	const int nChildren = GetNumChildren();
	F_ASSERT_MSG(nChildren <= 2, "A split layout cannot have more than two children");

	FCanvasRect LayoutRect = m_Arranged.GetLayoutRect(pStyleSheet);
	FCanvasRect Rect0 = LayoutRect;
	FCanvasRect Rect1 = LayoutRect;

	int DividerPosition = 0;

	if (m_SplitPosition == FSplitLayout::SPLIT_FIXED)
		DividerPosition = FMath::RoundToInt32(m_FixedPercentage * LayoutRect.GetWidth());
	else if (m_SplitPosition == FSplitLayout::SPLIT_FIRST_DECIDES)
		DividerPosition = GetChild(0)->GetDesiredSize(pStyleSheet, pTextProcessor, LayoutRect.GetDimensions(), true, false).x;
	else if (m_SplitPosition == FSplitLayout::SPLIT_SECOND_DECIDES)
		DividerPosition = LayoutRect.GetWidth() - GetChild(1)->GetDesiredSize(pStyleSheet, pTextProcessor, LayoutRect.GetDimensions(), true, false).x;

	Rect0.TranslateRight(-(LayoutRect.GetWidth() - DividerPosition));
	Rect1.TranslateLeft(DividerPosition);

	if (nChildren > 0)
		m_Arranged.ArrangeChild(pStyleSheet, pTextProcessor, GetChild(0), Rect0);
	if (nChildren > 1)
		m_Arranged.ArrangeChild(pStyleSheet, pTextProcessor, GetChild(1), Rect1);
}

// ----------------------------------------------------------------
// Function:	CalculateDesiredSize
// Description:	N/A
// ----------------------------------------------------------------
ivec2 FSplitLayoutHorizontal::CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const
{
	const int nChildren = GetNumChildren();
	ivec2 DesiredSize(0, 0);

	if (nChildren > 0)
		DesiredSize += GetChild(0)->GetDesiredSize(pStyleSheet, pTextProcessor, LayoutSize);

	if (nChildren > 1)
	{
		ivec2 ChildDesiredSize = GetChild(1)->GetDesiredSize(pStyleSheet, pTextProcessor, LayoutSize);
		DesiredSize.x += ChildDesiredSize.x;
		DesiredSize.y = FMax(DesiredSize.y, ChildDesiredSize.y);
	}

	return DesiredSize;
}
