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
	virtual void OnArrange(const FUIStyle* pStyle, FArrangedWidget& rArrangedWidget, FMemoryAllocatorLinear& rAllocator);

protected:
	// Calculates the desired size of all childs
	virtual ivec2 GetLocalDesiredSize(const FUIStyle* pStyle, const FCanvasRect& LayoutRect) const;

private:
	int m_nRows;
	int m_nColumns;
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

	bSuccess &= Properties.GetValue("LAYOUTROWS", m_nRows);
	bSuccess &= Properties.GetValue("LAYOUTCOLUMNS", m_nColumns);

	return bSuccess;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnArrange
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGridPanel::OnArrange(const FUIStyle* pStyle, FArrangedWidget& rArrangedWidget, FMemoryAllocatorLinear& rAllocator)
{
	FCanvasRect LayoutRect = rArrangedWidget.GetLayoutRect();

	int RectWidth = LayoutRect.GetWidth();
	int RectHeight = LayoutRect.GetHeight();
	int GridWidth = RectWidth / m_nColumns;
	int GridHeight = RectHeight / m_nRows;

	for (LChildrenMap::LIterator It = m_Children.GetIterator(); It; ++It)
	{
		FWidget* pChild = *It;

		int GridIndex = It.GetKey();
		int GridX = (GridIndex % m_nColumns) * GridWidth + LayoutRect.GetLeft();
		int GridY = (GridIndex / m_nColumns) * GridHeight + LayoutRect.GetTop();

		FCanvasRect ChildRect = FCanvasRect::SizeConstruct(GridX, GridY, GridWidth, GridHeight);
		ChildRect = pChild->Align(pStyle, ChildRect);

		rArrangedWidget.ArrangeChild(pStyle, rAllocator, pChild, ChildRect);
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetLocalDesiredSize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
ivec2 FGridPanel::GetLocalDesiredSize(const FUIStyle* pStyle, const FCanvasRect& LayoutRect) const
{
	FArrayInplacePOD<int, 32> RowHeight;
	FArrayInplacePOD<int, 32> ColumnWidth;

	RowHeight.SetLength(m_nRows);
	ColumnWidth.SetLength(m_nColumns);

	for (LChildrenMap::LConstIterator It = m_Children.GetIterator(); It; ++It)
	{
		const FWidget* pChild = *It;

		int GridIndex = It.GetKey();
		int iRow = (GridIndex / m_nColumns);
		int iColumn = (GridIndex % m_nColumns);

		ivec2 ChildDesiredSize = pChild->GetDesiredSize(pStyle, LayoutRect);
	
		RowHeight[iRow] = FMax(RowHeight[iRow], ChildDesiredSize.y);
		ColumnWidth[iColumn] = FMax(ColumnWidth[iColumn], ChildDesiredSize.x);
	}

	ivec2 DesiredSize(0, 0);

	for (int i = 0; i < m_nColumns; i++)
		DesiredSize[0] += ColumnWidth[i];	
	for (int i = 0; i < m_nRows; i++)
		DesiredSize[1] += RowHeight[i];	

	return DesiredSize;
}
