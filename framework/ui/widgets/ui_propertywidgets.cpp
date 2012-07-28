// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: ui_propertywidgets.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/ui/ui_style.h>
#include "ui_propertywidgets.h"

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FPropertyWidget
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FPropertyWidget::FPropertyWidget()
{
	m_Label = FClassFactory::Create<FLabel>();
	m_Label->GetFlagsRef().Add(FWidget::FLAG_TEXT_ALIGN_RIGHT);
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

	const FUIBrush* pBorderBrush = pStyle->FindBrush("PROPERTYWIDGET.BORDER");
	KeyRect -= pBorderBrush->m_TextureMargin;
	ValueRect -= pBorderBrush->m_TextureMargin;

	rArrangedWidget.ArrangeChild(pStyle, rAllocator, m_Label, KeyRect);
	rArrangedWidget.ArrangeChild(pStyle, rAllocator, GetValueWidget(), ValueRect);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnPaint
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FPropertyWidget::OnPaint(const FUIStyle* pStyle, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const
{
	FCanvasRect KeyRect = Rect;
	FCanvasRect ValueRect = Rect;

	KeyRect.MoveRight(-Rect.GetWidth() / 2);
	ValueRect.MoveLeft(Rect.GetWidth() / 2);

	//pStyle->PaintBrush(pCanvas, "PROPERTYWIDGET.BORDER", KeyRect);
	pStyle->PaintBrush(pCanvas, "PROPERTYWIDGET.BORDER", ValueRect);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetLocalDesiredSize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
ivec2 FPropertyWidget::GetLocalDesiredSize(const FUIStyle* pStyle, const FCanvasRect& LayoutRect) const
{
	ivec2 NameDesiredSize = m_Label->GetDesiredSize(pStyle, LayoutRect);
	ivec2 ValueDesiredSize = GetValueWidget()->GetDesiredSize(pStyle, LayoutRect);

	const FUIBrush* pBorderBrush = pStyle->FindBrush("PROPERTYWIDGET.BORDER");
	ivec2 BorderSize = pBorderBrush->m_TextureMargin.GetSidesCombined();

	return ivec2(LayoutRect.GetWidth(), FMax(NameDesiredSize.y * 2, ValueDesiredSize.y + BorderSize.y));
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

	m_Label->SetText("Label");
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

F_CLASS_REGISTER(FPropertyWidgetCheckBox);

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FPropertyWidgetCheckBox
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FPropertyWidgetCheckBox::FPropertyWidgetCheckBox()
{
	m_CheckBox = FClassFactory::Create<FCheckBox>();
	m_CheckBox->SetText("False");

	m_Label->SetText("Label");
}
