// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: ui_flowlayout.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/graphics/util/atlaspacker.h>
#include "ui_layout.h"

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FFlowLayout
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FFlowLayout : public FLinearLayout
{
	F_CLASS_DECLARE(FFlowLayout, FLinearLayout);

public:
	// Arrange children
	virtual void OnArrange(const FStyleSheet* pStyleSheet, FArrangedWidget& rArrangedWidget, FMemoryAllocatorLinear& rAllocator);
};

F_CLASS_REGISTER(FFlowLayout);

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnArrange
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FFlowLayout::OnArrange(const FStyleSheet* pStyleSheet, FArrangedWidget& rArrangedWidget, FMemoryAllocatorLinear& rAllocator)
{
	FCanvasRect LayoutRect = rArrangedWidget.GetLayoutRect(pStyleSheet);
	FAtlasPacker Packer(LayoutRect.GetTopLeftPosition(), LayoutRect.GetDimensions());

	int nChildren = m_Children.GetLength();

	for (int i = 0; i < nChildren; i++)
	{
		FWidget* pChild = m_Children[i];

		ivec2 RectPos;
		ivec2 RectSize;

		RectSize = pChild->GetDesiredSize(pStyleSheet, LayoutRect);

		if (!Packer.Pack(RectSize, RectPos))
			continue;

		FCanvasRect ChildRect = FCanvasRect::SizeConstruct(RectPos, RectSize);
		rArrangedWidget.ArrangeChild(pStyleSheet, rAllocator, pChild, ChildRect);
	}
}
