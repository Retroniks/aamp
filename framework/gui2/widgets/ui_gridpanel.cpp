// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: ui_gridpanel.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include "ui_panel.h"

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGridPanel
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGridPanel : public FPanel
{
	F_CLASS_DECLARE(FGridPanel, FPanel);

public:
	// Construct grid panel
	virtual bool Construct(const FPropertyTreeHashKey&);

	virtual void OnPaint(FWidgetDisplay*, FCanvas*, const FCanvasRect&);

private:
	int m_GridCountH;
	int m_GridCountV;
};

F_CLASS_REGISTER(FGridPanel);

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Construct
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FGridPanel::Construct(const FPropertyTreeHashKey& Properties)
{
	if (!FPanel::Construct(Properties))
		return false;

	bool bSuccess = true;

	bSuccess &= Properties.GetValue("LayoutGridCountH", m_GridCountH);
	bSuccess &= Properties.GetValue("LayoutGridCountV", m_GridCountV);

	return bSuccess;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnPaint
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGridPanel::OnPaint(FWidgetDisplay* pDisplay, FCanvas* pCanvas, const FCanvasRect& Rect)
{
	FCanvasRect PaddedRect = Rect;
	PaddedRect -= m_Padding;

	int RectWidth = PaddedRect.GetWidth();
	int RectHeight = PaddedRect.GetHeight();
	int GridCountH = m_GridCountH;
	int GridCountV = m_GridCountV;
	int GridWidth = RectWidth / GridCountH;
	int GridHeight = RectHeight / GridCountV;

	for (LChildrenMap::LIterator It = m_Children.GetIterator(); It; ++It)
	{
		int iGrid = It.GetKey();
		int GridX = (iGrid % GridCountH) * GridWidth + PaddedRect.GetLeft();
		int GridY = (iGrid / GridCountH) * GridHeight + PaddedRect.GetTop();

		FCanvasRect ChildRect = FCanvasRect::SizeConstruct(GridX, GridY, GridWidth, GridHeight);

		ChildRect -= m_ChildMargin;
		ChildRect = (*It)->Align(ChildRect);

		(*It)->OnPaint(pDisplay, pCanvas, ChildRect);
	}
}
