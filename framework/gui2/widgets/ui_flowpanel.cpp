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
	virtual void OnPaint(FUIStyle*, FCanvas*, const FCanvasRect&);
};

F_CLASS_REGISTER(FFlowPanel);

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnPaint
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FFlowPanel::OnPaint(FUIStyle* pStyle, FCanvas* pCanvas, const FCanvasRect& Rect)
{
	FCanvasRect PaddedRect = Rect;
	PaddedRect -= GetPadding();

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

		pCanvas->PaintFrame(ChildRect, FColor32(255, 0, 0));

		ChildRect -= pChild->GetMargin();
		ChildRect = pChild->Align(pStyle, ChildRect);

		pChild->OnPaint(pStyle, pCanvas, ChildRect);
	}
}
