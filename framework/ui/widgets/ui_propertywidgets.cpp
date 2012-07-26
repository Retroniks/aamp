// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: ui_propertywidgets.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include "ui_propertywidgets.h"

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FPropertyWidget
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FPropertyWidget::FPropertyWidget()
{
	m_Label = FClassFactory::Create<FLabel>();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnArrange
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FPropertyWidget::OnArrange(const FUIStyle* pStyle, FArrangedWidget& rArrangedWidget, FMemoryAllocatorLinear& rAllocator)
{
	FCanvasRect LayoutRect = rArrangedWidget.GetLayoutRect();
	FCanvasRect KeyRect = LayoutRect;
	FCanvasRect ValueRect = LayoutRect;

	KeyRect.MoveRight(-LayoutRect.GetWidth() / 2);
	ValueRect.MoveLeft(LayoutRect.GetWidth() / 2);

	rArrangedWidget.ArrangeChild(pStyle, rAllocator, m_Label, KeyRect);
	rArrangedWidget.ArrangeChild(pStyle, rAllocator, GetValueWidget(), ValueRect);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnPaint
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FPropertyWidget::OnPaint(const FUIStyle* pStyle, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const
{
	//FCanvasRect KeyRect = Rect;
	//FCanvasRect ValueRect = Rect;

	//KeyRect.MoveRight(-Rect.GetWidth() / 2);
	//ValueRect.MoveLeft(Rect.GetWidth() / 2);

	//pCanvas->PaintInnerMargin(Rect, 1, FColor32(0, 0, 0, 128));
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetLocalDesiredSize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
ivec2 FPropertyWidget::GetLocalDesiredSize(const FUIStyle* pStyle, const FCanvasRect& LayoutRect) const
{
	ivec2 NameDesiredSize = m_Label->GetDesiredSize(pStyle, LayoutRect);
	ivec2 ValueDesiredSize = GetValueWidget()->GetDesiredSize(pStyle, LayoutRect);;

	return ivec2(NameDesiredSize.x + ValueDesiredSize.x, FMax(NameDesiredSize.y, ValueDesiredSize.y));
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

F_CLASS_REGISTER(FPropertyWidgetTextBox);

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FPropertyWidgetTextBox
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FPropertyWidgetTextBox::FPropertyWidgetTextBox()
{
	m_TextBox = FClassFactory::Create<FTextBox>();

	//m_TextBox->SetText("TextBox");
	m_Label->SetText("Label");
}
