// ----------------------------------------------------------------
// File: ui_checkbox.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/graphics/text/textprocessor.h>
#include <framework/ui/ui_stylesheet.h>
#include "ui_checkbox.h"

F_CLASS_REGISTER(FCheckBox);

const int CHECKBOX_TEXTSPACING = 4;

// ----------------------------------------------------------------
// Function:	Construct
// Description: N/A
// ----------------------------------------------------------------
bool FCheckBox::Construct(FUserInterface* pUI, const FPropertyMapStringKey& Properties)
{
	if (!LSuperClass::Construct(pUI, Properties))
		return false;

	m_Text = Properties.GetPropertyValue<FString>("TEXT", "");
	m_Event = Properties.GetPropertyValue<FString>("EVENT", "");
	m_CachedDesiredSize.MarkDirty();

	return true;
}

// ----------------------------------------------------------------
// Function:	OnPaint
// Description: N/A
// ----------------------------------------------------------------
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
	TextRect.MoveLeftEdge(BrushRect.GetWidth() + CHECKBOX_TEXTSPACING);

	pCanvas->PaintText(TextRect, m_Text, pStyleSheet->GetFont(GetStyle(pStyleSheet)), GetTextColor(pStyleSheet), F_TEXTSTYLE_ALIGN_V_CENTER);
}

// ----------------------------------------------------------------
// Function:	CalculateDesiredSize
// Description: N/A
// ----------------------------------------------------------------
ivec2 FCheckBox::CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const
{
	if (m_CachedDesiredSize.IsDirty(pStyleSheet))
	{
		const FUIBrush& Brush = pStyleSheet->FindBrush("CHECKBOX.CHECKED");
		ivec2 BrushDimensions = Brush.GetDimensions();

		const FFont* pFont = pStyleSheet->GetFont(GetStyle(pStyleSheet));
		ivec2 TextDimensions = pTextProcessor->Measure(m_Text, pFont, 0, &LayoutSize);

		ivec2 DesiredSize = ivec2(BrushDimensions.x + TextDimensions.x + CHECKBOX_TEXTSPACING + 1, FMax(BrushDimensions.y, TextDimensions.y));

		m_CachedDesiredSize.Refresh(pStyleSheet, DesiredSize);
	}

	return m_CachedDesiredSize;
}

// ----------------------------------------------------------------
// Function:	SetStatus
// Description: N/A
// ----------------------------------------------------------------
void FCheckBox::SetStatus(LStatus Status)
{
	if (Status != m_Status)
	{
		m_Status = Status;
		Repaint();
	}
}

// ----------------------------------------------------------------
// Function:	OnMouseClick
// Description: N/A
// ----------------------------------------------------------------
bool FCheckBox::OnMouseClick(const FInputState&, int Button)
{
	if (m_Status == STATUS_CHECKED)
		SetStatus(STATUS_UNCHECKED);
	else
		SetStatus(STATUS_CHECKED);

	InvokeEvent(m_Event, new LEventClass(m_Status));

	return true;
}
