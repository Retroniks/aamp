// ----------------------------------------------------------------
// File: ui_gridlayout.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/ui/ui_compoundwidget.h>

// ----------------------------------------------------------------
// Class:		FGridLayout
// Description: N/A
// ----------------------------------------------------------------
class FGridLayout : public FCompoundWidgetMapped
{
	F_CLASS_DECLARE(FGridLayout, FCompoundWidgetMapped);

public:
	FGridLayout() : m_nRows(1), m_nColumns(1) { }

	// Construct grid layout
	virtual bool Construct(const FPropertyTreeHashKey&);
	// Arrange children
	virtual void OnArrange(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, FArrangedWidget& rArrangedWidget);

protected:
	// Calculates the desired size of all childs
	virtual ivec2 CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const;

private:
	int m_nRows;
	int m_nColumns;
};

F_CLASS_REGISTER(FGridLayout);

// ----------------------------------------------------------------
// Function:	Construct
// Description: N/A
// ----------------------------------------------------------------
bool FGridLayout::Construct(const FPropertyTreeHashKey& Properties)
{
	if (!LSuperClass::Construct(Properties))
		return false;

	Properties.GetValue("LAYOUTROWS", m_nRows);
	Properties.GetValue("LAYOUTCOLUMNS", m_nColumns);

	return true;
}

// ----------------------------------------------------------------
// Function:	OnArrange
// Description: N/A
// ----------------------------------------------------------------
void FGridLayout::OnArrange(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, FArrangedWidget& rArrangedWidget)
{
	FCanvasRect LayoutRect = rArrangedWidget.GetLayoutRect(pStyleSheet);

	int RectWidth = LayoutRect.GetWidth();
	int RectHeight = LayoutRect.GetHeight();
	int GridWidth = RectWidth / m_nColumns;
	int GridHeight = RectHeight / m_nRows;

	for (auto It = m_Children.GetIterator(); It; ++It)
	{
		const int GridIndex = It.GetKey();
		const int GridX = (GridIndex % m_nColumns) * GridWidth + LayoutRect.GetLeft();
		const int GridY = (GridIndex / m_nColumns) * GridHeight + LayoutRect.GetTop();

		const FCanvasRect ChildRect = FCanvasRect::SizeConstruct(GridX, GridY, GridWidth, GridHeight);
		rArrangedWidget.ArrangeChild(pStyleSheet, pTextProcessor, *It, ChildRect);
	}
}

// ----------------------------------------------------------------
// Function:	CalculateDesiredSize
// Description: N/A
// ----------------------------------------------------------------
ivec2 FGridLayout::CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const
{
	FArrayInplacePOD<int, 32, true> RowHeight;
	FArrayInplacePOD<int, 32, true> ColumnWidth;

	RowHeight.SetLength(m_nRows);
	ColumnWidth.SetLength(m_nColumns);

	for (auto It = m_Children.GetIterator(); It; ++It)
	{
		const FWidget* pChild = *It;

		const int GridIndex = It.GetKey();
		const int iRow = (GridIndex / m_nColumns);
		const int iColumn = (GridIndex % m_nColumns);

		const ivec2 ChildDesiredSize = pChild->GetDesiredSize(pStyleSheet, pTextProcessor, LayoutSize);
	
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
