// ----------------------------------------------------------------
// File: ui_checkbox.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/graphics/text/textprocessor.h>
#include <framework/ui/ui_stylesheet.h>
#include <framework/ui/ui.h>
#include "ui_checkbox.h"

F_CLASS_REGISTER(FCheckBox);

static constexpr int CHECKBOX_TEXTSPACING = 4;

// ----------------------------------------------------------------
// Function:	Setup
// Description:	N/A
// ----------------------------------------------------------------
bool FCheckBox::Setup(const FPropertyMapStringKey& Properties)
{
	if (!LSuperClass::Setup(Properties))
		return false;

	m_Text = Properties.ReturnPropertyValue<FString>("Text", "");
	m_Event = Properties.ReturnPropertyValue<FString>("Event", "");
	m_Status = Properties.ReturnPropertyValue<bool>("bChecked", false) ? STATUS_CHECKED : STATUS_UNCHECKED;
	m_CachedDesiredSize.MarkDirty();

	return true;
}

// ----------------------------------------------------------------
// Function:	SaveUserSettings
// Description:	N/A
// ----------------------------------------------------------------
void FCheckBox::SaveUserSettings(FPropertyMapStringKey& rSettings) const
{
	rSettings.SetPropertyValue("bChecked", m_Status == STATUS_CHECKED);
}

// ----------------------------------------------------------------
// Function:	Paint
// Description:	N/A
// ----------------------------------------------------------------
void FCheckBox::Paint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const
{
	LSuperClass::Paint(pStyleSheet, pCanvas, Rect, PaintFlags);

	const bool bDisabled = GetFlags().IsSet(FLAG_DISABLED);
	const FStyleBrush* pBrush;

	if (m_Status == STATUS_CHECKED && bDisabled)
		pBrush = &pStyleSheet->FindBrush("CheckBox.Checked.Disabled");
	else if (m_Status == STATUS_CHECKED)
		pBrush = &pStyleSheet->FindBrush("CheckBox.Checked");
	else if (bDisabled)
		pBrush = &pStyleSheet->FindBrush("CheckBox.Unchecked.Disabled");
	else
		pBrush = &pStyleSheet->FindBrush("CheckBox.Unchecked");

	FCanvasRect BrushRect = FCanvasRect::SizeConstruct(pBrush->GetDimensions());
	BrushRect.Align(Rect, F_RECT_HALIGN_LEFT, F_RECT_VALIGN_CENTER);
	pBrush->Paint(pCanvas, BrushRect);

	if (m_Text.IsNonEmpty())
	{
		FCanvasRect TextRect = Rect;
		TextRect.TranslateLeft(BrushRect.GetWidth() + GetUserInterface()->ScaleToDisplay(CHECKBOX_TEXTSPACING));
		const FColor32& TextColor = bDisabled ? pStyleSheet->GetColor(F_UI_COLOR_TEXT_DISABLED) : GetTextColor(pStyleSheet);
		const FStyle& Style = GetStyle(pStyleSheet);
		pCanvas->PaintText(TextRect, m_Text, pStyleSheet->GetFont(Style), TextColor, F_TEXTSTYLE_ALIGN_V_CENTER | Style.GetTextStyle());
	}
}

// ----------------------------------------------------------------
// Function:	CalculateDesiredSize
// Description:	N/A
// ----------------------------------------------------------------
ivec2 FCheckBox::CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const
{
	if (m_CachedDesiredSize.IsDirty(pStyleSheet))
	{
		const FStyleBrush& Brush = pStyleSheet->FindBrush("CheckBox.Checked");
		const ivec2 BrushDimensions = Brush.GetDimensions();

		ivec2 TextDimensions(0, 0);
		if (m_Text.IsNonEmpty())
		{
			const FFont* pFont = pStyleSheet->GetFont(GetStyle(pStyleSheet));
			TextDimensions = pTextProcessor->Measure(m_Text, pFont, 0, &LayoutSize);
			TextDimensions.x += GetUserInterface()->ScaleToDisplay(CHECKBOX_TEXTSPACING);
		}

		const ivec2 DesiredSize = ivec2(BrushDimensions.x + TextDimensions.x, FMax(BrushDimensions.y, TextDimensions.y));
		m_CachedDesiredSize.Refresh(pStyleSheet, DesiredSize);
	}

	return m_CachedDesiredSize;
}

// ----------------------------------------------------------------
// Function:	SetStatus
// Description:	N/A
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
// Description:	N/A
// ----------------------------------------------------------------
bool FCheckBox::OnMouseClick(const FInputState&, int /*Button*/)
{
	if (GetFlags().IsSet(FLAG_DISABLED))
		return false;

	if (m_Status == STATUS_CHECKED)
		SetStatus(STATUS_UNCHECKED);
	else
		SetStatus(STATUS_CHECKED);

	InvokeEvent(m_Event, new LEventClass(m_Status));

	return true;
}
