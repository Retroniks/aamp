// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: ui_checkbox.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/graphics/text/textprocessor.h>
#include <framework/ui/ui_stylesheet.h>
#include "ui_checkbox.h"

F_CLASS_REGISTER(FCheckBox);

const int CHECKBOX_TEXTSPACING = 4;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Construct
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FCheckBox::Construct(const FPropertyTreeHashKey& Properties)
{
	if (!LSuperClass::Construct(Properties))
		return false;

	m_Text = Properties.GetValue<FString>("TEXT", "");
	m_Event = Properties.GetValue<FString>("EVENT", "");
	m_CachedDesiredSize.MarkDirty();

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnPaint
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FCheckBox::OnPaint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const
{
	LSuperClass::OnPaint(pStyleSheet, pCanvas, Rect, PaintFlags);

	const FUIBrush* pBrush;

	if (m_Status == STATUS_CHECKED)
		pBrush = &pStyleSheet->FindBrush("CHECKBOX.CHECKED");
	else
		pBrush = &pStyleSheet->FindBrush("CHECKBOX.UNCHECKED");

	FCanvasRect BrushRect = FCanvasRect::SizeConstruct(pBrush->GetDimensions());
	BrushRect.Align(Rect, F_RECT_HALIGN_LEFT, F_RECT_VALIGN_CENTER);
	pBrush->Paint(pCanvas, BrushRect);

	FCanvasRect TextRect = Rect;
	TextRect.MoveLeft(BrushRect.GetWidth() + CHECKBOX_TEXTSPACING);

	pCanvas->PaintText(TextRect, m_Text, pStyleSheet->GetFont(), pStyleSheet->GetColor(F_UI_COLOR_TEXT), F_TEXTSTYLE_ALIGN_V_CENTER);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CalculateDesiredSize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
ivec2 FCheckBox::CalculateDesiredSize(const FStyleSheet* pStyleSheet, const FCanvasRect& LayoutRect) const
{
	if (m_CachedDesiredSize.IsDirty(pStyleSheet))
	{
		const FUIBrush& Brush = pStyleSheet->FindBrush("CHECKBOX.CHECKED");
		ivec2 BrushDimensions = Brush.GetDimensions();

		const FSharedPtr<FFont>& Font = pStyleSheet->GetFont(F_UI_TYPEFACE_DEFAULT);
		ivec2 TextDimensions = FTextProcessor::Measure(m_Text, Font);

		ivec2 DesiredSize = ivec2(BrushDimensions.x + TextDimensions.x, FMax(BrushDimensions.y, TextDimensions.y));
		DesiredSize.x += CHECKBOX_TEXTSPACING;

		m_CachedDesiredSize.Refresh(pStyleSheet, DesiredSize);
	}

	return m_CachedDesiredSize;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseClick
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FCheckBox::OnMouseClick(const FArrangedWidget& ArrangedWidget, const FInputState&, int Button)
{
	if (m_Status == STATUS_CHECKED)
		m_Status = STATUS_UNCHECKED;
	else
		m_Status = STATUS_CHECKED;

	ArrangedWidget.InvokeEvent(m_Event, FNew FWidgetEvent_CheckBox(ArrangedWidget, m_Status));

	return true;
}
