// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: ui_button.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/graphics/text/textprocessor.h>
#include <framework/ui/ui_display.h>
#include <framework/ui/ui_widget.h>
#include <framework/ui/ui_style.h>
#include <framework/ui/ui_eventimpl.h>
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

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnPaint
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FButton::OnPaint(FUIStyle* pStyle, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags)
{
	if (m_Type == TYPE_STANDARD)
	{
		if (m_Status == STATUS_DOWN)
			pStyle->PaintImage(pCanvas, "BUTTON.DOWN", Rect);
		else
			pStyle->PaintImage(pCanvas, "BUTTON.UP", Rect);
	}
	else if (m_Type == TYPE_TAB)
	{
		if (m_Status == STATUS_DOWN)
		{
			pStyle->PaintImage(pCanvas, "TABBUTTON.DOWN", Rect);
			//pStyle->PaintImage(pCanvas, "HIGHLIGHT", Rect);
		}
		else
			pStyle->PaintImage(pCanvas, "TABBUTTON.UP", Rect);
	}

	//if (PaintFlags & PAINTFLAG_HOVERED)
	//	pStyle->PaintImage(pCanvas, "HIGHLIGHT", Rect);

	FFont Font = pStyle->GetFont(F_UI_TYPEFACE_DEFAULT);
	const FColor32& TextColor = pStyle->GetColor(F_UI_COLOR_TEXT);

	if (m_Status == STATUS_DOWN)
		pCanvas->PaintText(Rect + ivec2(1), m_Text, Font, TextColor, F_TEXTSTYLE_ALIGN_H_CENTER | F_TEXTSTYLE_ALIGN_V_CENTER);
	else
		pCanvas->PaintText(Rect, m_Text, Font, TextColor, F_TEXTSTYLE_ALIGN_H_CENTER | F_TEXTSTYLE_ALIGN_V_CENTER);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseClick
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FButton::OnMouseClick(const FArrangedWidget& ArrangedWidget, const FInputState&, int Button)
{
	m_Status = STATUS_DOWN;

	if (m_Type == TYPE_TAB)
		ArrangedWidget.InvokeEvent(m_ClickEvent, FNew FUIClickEvent(m_This, true));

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
		ArrangedWidget.InvokeEvent(m_ClickEvent, FNew FUIClickEvent(m_This, true));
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
// Function:	GetLocalDesiredSize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
ivec2 FButton::GetLocalDesiredSize(FUIStyle* pStyle, const FCanvasRect& LayoutRect) const
{
	const FFont& Font = pStyle->GetFont(F_UI_TYPEFACE_DEFAULT);
	ivec2 Measure = FTextProcessor::Measure(m_Text, Font);

	return ivec2(FMax(70, Measure.x + 32), Measure.y * 3);
}
