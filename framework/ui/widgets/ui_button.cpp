// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: ui_button.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/graphics/text/textprocessor.h>
#include <framework/ui/ui_event_generic.h>
#include <framework/ui/ui_display.h>
#include <framework/ui/ui_widget.h>
#include <framework/ui/ui_stylesheet.h>
#include "ui_button.h"

F_CLASS_REGISTER(FButton);

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Construct
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FButton::Construct(const FPropertyTreeHashKey& Properties)
{
	if (!LSuperClass::Construct(Properties))
		return false;

	m_Text = Properties.GetValue<FString>("TEXT", "<Button>");
	m_ClickEvent = Properties.GetValue<FString>("CLICKEVENT", "");
	m_CachedDesiredSize.MarkDirty();

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnPaint
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FButton::OnPaint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const
{
	LSuperClass::OnPaint(pStyleSheet, pCanvas, Rect, PaintFlags);

	ivec2 TextOffset;

	if (m_Status == STATUS_DOWN)
		TextOffset = ivec2(1);

	if (m_Type == TYPE_STANDARD)
	{
		if (m_Status == STATUS_DOWN)
			pStyleSheet->PaintBrush(pCanvas, "BUTTON.DOWN", Rect);
		else
			pStyleSheet->PaintBrush(pCanvas, "BUTTON.UP", Rect);
	}
	else if (m_Type == TYPE_TAB)
	{
		if (m_Status == STATUS_DOWN)
			pStyleSheet->PaintBrush(pCanvas, "TABBUTTON.DOWN", Rect);
		else
			pStyleSheet->PaintBrush(pCanvas, "TABBUTTON.UP", Rect);
	}

	//if (PaintFlags & PAINTFLAG_HOVERED)
	//	pStyleSheet->PaintBrush(pCanvas, "HIGHLIGHT", Rect);

	const FSharedPtr<FFont>& Font = pStyleSheet->GetFont(F_UI_TYPEFACE_DEFAULT);
	const FColor32& TextColor = pStyleSheet->GetColor(F_UI_COLOR_TEXT);

	pCanvas->PaintText(Rect + TextOffset, m_Text, Font, TextColor, F_TEXTSTYLE_ALIGN_H_CENTER | F_TEXTSTYLE_ALIGN_V_CENTER);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseClick
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FButton::OnMouseClick(const FArrangedWidget& ArrangedWidget, const FInputState&, int Button)
{
	m_Status = STATUS_DOWN;

	if (m_Type == TYPE_TAB)
		ArrangedWidget.InvokeEvent(m_ClickEvent, FNew FWidgetEvent_Click(GetThis(), true));

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseRelease
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FButton::OnMouseRelease(const FArrangedWidget& ArrangedWidget, const FInputState&, int Button)
{
	if (m_Type == TYPE_STANDARD && m_Status == STATUS_DOWN)
	{
		ArrangedWidget.InvokeEvent(m_ClickEvent, FNew FWidgetEvent_Click(GetThis(), false));
		m_Status = STATUS_UP;
	}

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseLeave
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FButton::OnMouseLeave(const FArrangedWidget&, const FInputState&)
{
	if (m_Type == TYPE_STANDARD)
		m_Status = STATUS_UP;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CalculateDesiredSize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
ivec2 FButton::CalculateDesiredSize(const FStyleSheet* pStyleSheet, const FCanvasRect& LayoutRect) const
{
	if (m_CachedDesiredSize.IsDirty(pStyleSheet))
	{
		const FSharedPtr<FFont>& Font = pStyleSheet->GetFont(F_UI_TYPEFACE_DEFAULT);
		ivec2 Measure = FTextProcessor::Measure(m_Text, Font);

		m_CachedDesiredSize.Refresh(pStyleSheet, ivec2(FMax(70, Measure.x + 32), Measure.y * 3));
	}

	return m_CachedDesiredSize;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetText
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FButton::SetText(const FString& Text)
{
	m_Text = Text;
	m_CachedDesiredSize.MarkDirty();
}
