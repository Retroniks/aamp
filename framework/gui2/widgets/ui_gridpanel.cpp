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
class FGridPanel : public FMapPanel
{
	F_CLASS_DECLARE(FGridPanel, FMapPanel);

public:
	// Construct grid panel
	virtual bool Construct(const FPropertyTreeHashKey&);
	// Arrange children
	virtual void OnArrange(FUIStyle*, FArrangedWidget&);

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
	if (!LSuperClass::Construct(Properties))
		return false;

	bool bSuccess = true;

	bSuccess &= Properties.GetValue("LAYOUTGRIDCOUNTH", m_GridCountH);
	bSuccess &= Properties.GetValue("LAYOUTGRIDCOUNTV", m_GridCountV);

	return bSuccess;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnArrange
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGridPanel::OnArrange(FUIStyle* pStyle, FArrangedWidget& rArrangedWidget)
{
	const FCanvasRect& Rect = rArrangedWidget.GetRect();

	FCanvasRect PaddedRect = Rect - GetPadding();

	int RectWidth = PaddedRect.GetWidth();
	int RectHeight = PaddedRect.GetHeight();
	int GridCountH = m_GridCountH;
	int GridCountV = m_GridCountV;
	int GridWidth = RectWidth / GridCountH;
	int GridHeight = RectHeight / GridCountV;

	for (LChildrenMap::LIterator It = m_Children.GetIterator(); It; ++It)
	{
		FWidget* pChild = *It;

		int iGrid = It.GetKey();
		int GridX = (iGrid % GridCountH) * GridWidth + PaddedRect.GetLeft();
		int GridY = (iGrid / GridCountH) * GridHeight + PaddedRect.GetTop();

		FCanvasRect ChildRect = FCanvasRect::SizeConstruct(GridX, GridY, GridWidth, GridHeight);

		ChildRect -= pChild->GetMargin();
		ChildRect = pChild->Align(pStyle, ChildRect);

		rArrangedWidget.ArrangeChild(pStyle, pChild, ChildRect);
	}
}
