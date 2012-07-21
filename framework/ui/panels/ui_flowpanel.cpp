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
	virtual void OnArrange(const FUIStyle* pStyle, FArrangedWidget& rArrangedWidget, FMemoryAllocatorLinear& rAllocator);
};

F_CLASS_REGISTER(FFlowPanel);

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnArrange
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FFlowPanel::OnArrange(const FUIStyle* pStyle, FArrangedWidget& rArrangedWidget, FMemoryAllocatorLinear& rAllocator)
{
	FCanvasRect LayoutRect = rArrangedWidget.GetLayoutRect();
	FAtlasPacker Packer(LayoutRect.GetTopLeftPosition(), LayoutRect.GetDimensions());

	int nChildren = m_Children.GetLength();

	for (int i = 0; i < nChildren; i++)
	{
		FWidget* pChild = m_Children[i];

		ivec2 RectPos;
		ivec2 RectSize;

		RectSize = pChild->GetDesiredSize(pStyle, LayoutRect) + pChild->GetMargin().GetSidesCombined();

		if (!Packer.Pack(RectSize, RectPos))
			continue;

		FCanvasRect ChildRect = FCanvasRect::SizeConstruct(RectPos, RectSize);
		ChildRect = pChild->Align(pStyle, ChildRect);

		rArrangedWidget.ArrangeChild(pStyle, rAllocator, pChild, ChildRect);
	}
}
