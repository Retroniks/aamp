// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: ui_button.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/graphics/text/textprocessor.h>
#include <framework/ui/ui.h>
#include <framework/ui/ui_event_generic.h>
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
	const char* pTypeNames[] = { "standard", "toggle" };

	if (!LSuperClass::Construct(Properties))
		return false;

	m_Type = Properties.ParseEnum<LType>("TYPE", pTypeNames, m_Type);
	m_Text = Properties.GetValue<FString>("TEXT", "<Button>");
	m_Event = Properties.GetValue<FString>("EVENT", "");
	m_CachedDesiredSize.MarkDirty();

	if (m_Type == TYPE_TOGGLE)
		m_Flags.Add(FWidget::FLAG_UPDATE);

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnUpdate
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FButton::OnUpdate(const FArrangedWidget&, const FStepInfo&)
{
	if (m_Type != TYPE_TOGGLE)
	{
		m_Flags.Remove(FWidget::FLAG_UPDATE);
		return;
	}

	// Update status
	if (m_pfnIsTogglePressed)
		m_Status = m_pfnIsTogglePressed() ? STATUS_DOWN : STATUS_UP;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnPaint
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FButton::OnPaint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const
{
	LSuperClass::OnPaint(pStyleSheet, pCanvas, Rect, PaintFlags);

	ivec2 TextOffset;

	if (m_Type == TYPE_STANDARD || m_Type == TYPE_TOGGLE)
	{
		if (m_Status == STATUS_DOWN)
			pStyleSheet->PaintBrush(pCanvas, "BUTTON.DOWN", Rect);
		else
			pStyleSheet->PaintBrush(pCanvas, "BUTTON.UP", Rect);

		if (m_Status == STATUS_DOWN)
			TextOffset = ivec2(1);
	}
	else if (m_Type == TYPE_TAB)
	{
		if (m_Status == STATUS_DOWN)
			pStyleSheet->PaintBrush(pCanvas, "TAB.BUTTON", Rect);
	}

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
	switch (m_Type)
	{
		case TYPE_STANDARD:
			m_Status = STATUS_DOWN;
			break;
		case TYPE_TOGGLE:
			ArrangedWidget.InvokeEvent(m_Event, FNew FWidgetEvent_Click(ArrangedWidget, true));
			break;
		case TYPE_TAB:
			m_Status = STATUS_DOWN;
			ArrangedWidget.InvokeEvent(m_Event, FNew FWidgetEvent_Click(ArrangedWidget, true));
			break;
	}

	ArrangedWidget.InvalidateRect();

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseRelease
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FButton::OnMouseRelease(const FArrangedWidget& ArrangedWidget, const FInputState&, int Button)
{
	switch (m_Type)
	{
	case TYPE_STANDARD:
		if (m_Status == STATUS_DOWN)
		{
			ArrangedWidget.InvokeEvent(m_Event, FNew FWidgetEvent_Click(ArrangedWidget, false));
			m_Status = STATUS_UP;
		}
		break;
	case TYPE_TOGGLE:
		break;
	case TYPE_TAB:
		break;
	}

	ArrangedWidget.InvalidateRect();

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseLeave
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FButton::OnMouseLeave(const FArrangedWidget& ArrangedWidget, const FInputState&)
{
	if (m_Type == TYPE_STANDARD)
	{
		m_Status = STATUS_UP;
		ArrangedWidget.InvalidateRect();
	}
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

		m_CachedDesiredSize.Refresh(pStyleSheet, Measure);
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
