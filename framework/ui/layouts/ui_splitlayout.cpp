// ----------------------------------------------------------------
// File: ui_splitlayout.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/ui/ui_stylesheet.h>
#include "ui_layout.h"

// ----------------------------------------------------------------
// Class:		FSplitLayout
// Description: N/A
// ----------------------------------------------------------------
class FSplitLayout : public FLinearLayout
{
	F_CLASS_DECLARE(FSplitLayout, FLinearLayout);

public:
	// Construct
	virtual bool Construct(const FPropertyTreeHashKey&);
	// Calculate desired size
	virtual ivec2 CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const { return LayoutSize; }

protected:
	fp32 m_SplitPercentage;
};

// ----------------------------------------------------------------
// Function:	Construct
// Description: N/A
// ----------------------------------------------------------------
bool FSplitLayout::Construct(const FPropertyTreeHashKey& Properties)
{
	if (!LSuperClass::Construct(Properties))
		return false;

	m_SplitPercentage = FClamp01( Properties.GetValue<fp32>("SPLITPERCENTAGE") / 100.0f );

	return true;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Class:		FVerticalSplitLayout
// Description: N/A
// ----------------------------------------------------------------
class FVerticalSplitLayout : public FSplitLayout
{
	F_CLASS_DECLARE(FVerticalSplitLayout, FSplitLayout);

public:
	// Arrange children
	virtual void OnArrange(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, FArrangedWidget& rArrangedWidget);
};

F_CLASS_REGISTER(FVerticalSplitLayout);

// ----------------------------------------------------------------
// Function:	OnArrange
// Description: N/A
// ----------------------------------------------------------------
void FVerticalSplitLayout::OnArrange(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, FArrangedWidget& rArrangedWidget)
{
	const int nChildren = GetNumChildren();
	F_ASSERT2(nChildren <= 2, "A split layout cannot have more than two children");

	FCanvasRect LayoutRect = rArrangedWidget.GetLayoutRect(pStyleSheet);
	FCanvasRect Rect0 = LayoutRect;
	FCanvasRect Rect1 = LayoutRect;

	int Offset = FMath::RoundInt(m_SplitPercentage * LayoutRect.GetHeight());

	Rect0.MoveBottomEdge(-(LayoutRect.GetHeight() - Offset));
	Rect1.MoveTopEdge(Offset);

	if (nChildren > 0)
		rArrangedWidget.ArrangeChild(pStyleSheet, pTextProcessor, GetChild(0), Rect0);
	if (nChildren > 1)
		rArrangedWidget.ArrangeChild(pStyleSheet, pTextProcessor, GetChild(1), Rect1);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Class:		FHorizontalSplitLayout
// Description: N/A
// ----------------------------------------------------------------
class FHorizontalSplitLayout : public FSplitLayout
{
	F_CLASS_DECLARE(FHorizontalSplitLayout, FSplitLayout);

public:
	// Arrange children
	virtual void OnArrange(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, FArrangedWidget& rArrangedWidget);
};

F_CLASS_REGISTER(FHorizontalSplitLayout);

// ----------------------------------------------------------------
// Function:	OnArrange
// Description: N/A
// ----------------------------------------------------------------
void FHorizontalSplitLayout::OnArrange(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, FArrangedWidget& rArrangedWidget)
{
	const int nChildren = GetNumChildren();
	F_ASSERT2(nChildren <= 2, "A split layout cannot have more than two children");

	FCanvasRect LayoutRect = rArrangedWidget.GetLayoutRect(pStyleSheet);
	FCanvasRect Rect0 = LayoutRect;
	FCanvasRect Rect1 = LayoutRect;

	int Offset = FMath::RoundInt(m_SplitPercentage * LayoutRect.GetWidth());

	Rect0.MoveRightEdge(-(LayoutRect.GetWidth() - Offset));
	Rect1.MoveLeftEdge(Offset);

	if (nChildren > 0)
		rArrangedWidget.ArrangeChild(pStyleSheet, pTextProcessor, GetChild(0), Rect0);
	if (nChildren > 1)
		rArrangedWidget.ArrangeChild(pStyleSheet, pTextProcessor, GetChild(1), Rect1);
}
