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
	const FCanvasRect LayoutRect = rArrangedWidget.GetLayoutRect(pStyleSheet);

	const int Top = LayoutRect.GetTop();
	const int Left = LayoutRect.GetLeft();
	const int RectWidth = LayoutRect.GetWidth();
	const int RectHeight = LayoutRect.GetHeight();

	for (auto It = m_Children.GetIterator(); It; ++It)
	{
		const int GridNumber = It.GetKey();
		const int GridColumn = GridNumber % m_nColumns;
		const int GridRow = GridNumber / m_nColumns;
		const int GridLeft = Left + GridColumn * RectWidth / m_nColumns;
		const int GridTop = Top  + GridRow * RectHeight / m_nRows;
		const int GridRight = Left + (GridColumn + 1) * RectWidth / m_nColumns;
		const int GridBottom = Top + (GridRow + 1) * RectHeight / m_nRows;

		const FCanvasRect ChildRect = FCanvasRect::PositionConstruct(GridLeft, GridTop, GridRight, GridBottom);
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
		const int GridColumn = GridNumber % m_nColumns;
		const int GridRow = GridNumber / m_nColumns;

		const ivec2 ChildDesiredSize = pChild->GetDesiredSize(pStyleSheet, pTextProcessor, LayoutSize);

		RowHeight[GridRow] = FMax(RowHeight[GridRow], ChildDesiredSize.y);
		ColumnWidth[GridColumn] = FMax(ColumnWidth[GridColumn], ChildDesiredSize.x);
	}

	ivec2 DesiredSize(0, 0);

	for (int i = 0; i < m_nColumns; i++)
		DesiredSize[0] += ColumnWidth[i];
	for (int i = 0; i < m_nRows; i++)
		DesiredSize[1] += RowHeight[i];

	return DesiredSize;
}
