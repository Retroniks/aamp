// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: gui_gridpanel.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include "gui_panel.h"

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
	int MarginH = m_ChildMargin.m_Left + m_ChildMargin.m_Right;
	int MarginV = m_ChildMargin.m_Top + m_ChildMargin.m_Bottom;

	int RectWidth = Rect.GetWidth();
	int RectHeight = Rect.GetHeight();
	int GridWidth = (RectWidth - MarginH * m_GridCountH) / m_GridCountH;
	int GridHeight = (RectHeight - MarginV * m_GridCountV) / m_GridCountV;
	int GridCountH = m_GridCountH;
	int GridCountV = m_GridCountV;
	int GridSpacingHHalf = MarginH / 2;
	int GridSpacingVHalf = MarginV / 2;

	pCanvas->PaintRect(Rect, FColor32(32, 32, 32));

	for (LChildrenMap::LIterator It = m_Children.GetIterator(); It; ++It)
	{
		int iGrid = It.GetKey();
		int GridX = RectWidth * (iGrid % GridCountH) / GridCountH + GridSpacingHHalf;
		int GridY = RectHeight * (iGrid / GridCountH) / GridCountV + GridSpacingVHalf;

		FCanvasRect ChildRect = FCanvasRect::SizeConstruct(GridX, GridY, GridWidth, GridHeight);

		(*It)->OnPaint(pDisplay, pCanvas, ChildRect);
	}
}
