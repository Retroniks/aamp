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
	virtual bool Construct(const FPropertyMapStringKey&) override;
	// Arrange children
	virtual void OnArrange(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, FArrangedWidget& rArrangedWidget) override;

protected:
	// Calculates the desired size of all childs
	virtual ivec2 CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const override;

private:
	int m_nRows;
	int m_nColumns;
};

F_CLASS_REGISTER(FGridLayout);

// ----------------------------------------------------------------
// Function:	Construct
// Description: N/A
// ----------------------------------------------------------------
bool FGridLayout::Construct(const FPropertyMapStringKey& Properties)
{
	if (!LSuperClass::Construct(Properties))
		return false;

	Properties.GetPropertyValue("LAYOUTROWS", m_nRows);
	Properties.GetPropertyValue("LAYOUTCOLUMNS", m_nColumns);

	return true;
}

// ----------------------------------------------------------------
// Function:	OnArrange
// Description: N/A
// ----------------------------------------------------------------
void FGridLayout::OnArrange(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, FArrangedWidget& rArrangedWidget)
{
	FCanvasRect LayoutRect = rArrangedWidget.GetLayoutRect(pStyleSheet);

	const int RectWidth = LayoutRect.GetWidth();
	const int RectHeight = LayoutRect.GetHeight();
	const int GridWidth = RectWidth / m_nColumns;
	const int GridHeight = RectHeight / m_nRows;

	for (auto It = m_Children.GetIterator(); It; ++It)
	{
		const int GridNumber = It.GetKey();
		const int GridX = (GridNumber % m_nColumns) * GridWidth + LayoutRect.GetLeft();
		const int GridY = (GridNumber / m_nColumns) * GridHeight + LayoutRect.GetTop();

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

	RowHeight.SetNum(m_nRows);
	ColumnWidth.SetNum(m_nColumns);

	for (auto It = m_Children.GetIterator(); It; ++It)
	{
		const FWidget* pChild = *It;

		const int GridNumber = It.GetKey();
		const int iRow = (GridNumber / m_nColumns);
		const int iColumn = (GridNumber % m_nColumns);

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
