// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: ui_flowpanel.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/graphics/util/atlaspacker.h>
#include "ui_panel.h"

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FFlowPanel
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FFlowPanel : public FLinearPanel
{
	F_CLASS_DECLARE(FFlowPanel, FLinearPanel);

public:
	// Arrange children
	virtual void OnArrange(FUIStyle*, FArrangedWidget&);
};

F_CLASS_REGISTER(FFlowPanel);

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnArrange
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FFlowPanel::OnArrange(FUIStyle* pStyle, FArrangedWidget& rArrangedWidget)
{
	const FCanvasRect& Rect = rArrangedWidget.GetRect();

	FCanvasRect PaddedRect = Rect - GetPadding();
	FAtlasPacker Packer(Rect.GetTopLeftPosition(), Rect.GetDimensions());

	int nChildren = m_Children.GetLength();

	for (int i = 0; i < nChildren; i++)
	{
		FWidget* pChild = m_Children[i];

		ivec2 RectPos;
		ivec2 RectSize = Rect.GetDimensions();

		RectSize = pChild->GetDesiredSize(pStyle, RectSize) + pChild->GetMargin().GetSidesCombined();

		if (!Packer.Pack(RectSize, RectPos))
			continue;

		FCanvasRect ChildRect = FCanvasRect::SizeConstruct(RectPos, RectSize);

		ChildRect -= pChild->GetMargin();
		ChildRect = pChild->Align(pStyle, ChildRect);

		rArrangedWidget.ArrangeChild(pStyle, pChild, ChildRect);
	}
}
