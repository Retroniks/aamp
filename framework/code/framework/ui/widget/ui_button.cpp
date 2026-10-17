// ----------------------------------------------------------------
// File: ui_button.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/graphics/text/textprocessor.h>
#include <framework/base/system/system.h>
#include <framework/ui/ui.h>
#include <framework/ui/ui_commonevents.h>
#include <framework/ui/ui_widget.h>
#include <framework/ui/ui_stylesheet.h>
#include <framework/input/inputdrv.h>
#include "ui_button.h"

F_CLASS_REGISTER(FButton);

// ----------------------------------------------------------------
// Function:	Setup
// Description:	N/A
// ----------------------------------------------------------------
bool FButton::Setup(const FPropertyMapStringKey& Properties)
{
	const char* pTypeNames[] = { "standard", "toggle", nullptr };

	if (!LSuperClass::Setup(Properties))
		return false;

	m_Type = Properties.ParseEnum<LType>("TYPE", pTypeNames, m_Type);
	m_Text = Properties.ReturnPropertyValue<FString>("TEXT", "");
	m_Event = Properties.ReturnPropertyValue<FString>("EVENT", "");
	m_CachedDesiredSize.MarkDirty();

	if (m_Type == TYPE_TOGGLE)
		m_Flags.Add(FWidget::FLAG_UPDATE);

	return true;
}

// ----------------------------------------------------------------
// Function:	Update
// Description:	N/A
// ----------------------------------------------------------------
void FButton::Update(const FStepInfo&)
{
	if (m_Type != TYPE_TOGGLE)
	{
		m_Flags.Remove(FWidget::FLAG_UPDATE);
		return;
	}

	// Update status
	if (m_IsTogglePressed.IsValid())
		SetStatus(m_IsTogglePressed() ? STATUS_DOWN : STATUS_UP);
}

// ----------------------------------------------------------------
// Function:	Paint
// Description:	N/A
// ----------------------------------------------------------------
void FButton::Paint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int /*PaintFlags*/) const
{
	const FStyle& Style = GetStyle(pStyleSheet);
	const bool bDisabled = GetFlags().IsSet(FLAG_DISABLED);

	ivec2 ContentOffset(0, 0);

	if (m_Type == TYPE_STANDARD || m_Type == TYPE_TOGGLE)
	{
		if (bDisabled)
			pStyleSheet->PaintBrush(pCanvas, "BUTTON.DISABLED", Rect);
		else if (m_Status == STATUS_DOWN)
			pStyleSheet->PaintBrush(pCanvas, "BUTTON.DOWN", Rect);
		else
			pStyleSheet->PaintBrush(pCanvas, "BUTTON.UP", Rect);

		if (m_Status == STATUS_DOWN)
			ContentOffset = ivec2(1, 1);
	}
	else if (m_Type == TYPE_TAB)
	{
		if (bDisabled && m_Status == STATUS_DOWN)
			pStyleSheet->PaintBrush(pCanvas, "BUTTON.DISABLED", Rect);
		else if (m_Status == STATUS_DOWN)
			pStyleSheet->PaintBrush(pCanvas, "TAB.BUTTON", Rect);
	}

	// Hint flash
	if (bDisabled == false)
	{
		const float32 HintFlashTime = 0.5f;
		const FDuration FlashTime = FPlatform::GetMonotonicTime() - m_FlashStartTime;

		if (FlashTime < FDuration::FromSecondsF64(HintFlashTime))
		{
			const float32 NormalizedTime = float32(FlashTime.ToSecondsF64()) / HintFlashTime;
			const float32 HintAlpha = 1.0f - FMath::Sqrt(NormalizedTime);
			const FColor32 Color(1.0f, 1.0f, 1.0f, HintAlpha);

			pStyleSheet->PaintBrush(pCanvas, "BUTTON.HINT", Rect, Color);

			Repaint();
		}
	}

	if (m_Text.IsNonEmpty())
	{
		const FFont* pFont = pStyleSheet->GetFont(Style);
		const FColor32& TextColor = bDisabled ? pStyleSheet->GetColor(F_UI_COLOR_DISABLEDTEXT) : GetTextColor(pStyleSheet);

		pCanvas->PaintText(Rect.GetTranslated(ContentOffset), m_Text, pFont, TextColor, F_TEXTSTYLE_ALIGN_H_CENTER | F_TEXTSTYLE_ALIGN_V_CENTER);
	}

	if (Style.m_BrushName.IsValidKey())
		pStyleSheet->PaintBrush(pCanvas, Style.m_BrushName, Rect.GetTranslated(ContentOffset));
}

// ----------------------------------------------------------------
// Function:	OnMouseClick
// Description:	N/A
// ----------------------------------------------------------------
bool FButton::OnMouseClick(const FInputState&, int Button)
{
	if (GetFlags().IsSet(FLAG_DISABLED))
		return false;

	switch (m_Type)
	{
		case TYPE_STANDARD:
			if (Button == F_INPUT_MOUSE_0)
				SetStatus(STATUS_DOWN);
			break;
		case TYPE_TOGGLE:
			InvokeEvent(m_Event, new FWidgetEvent_Click(true, Button));
			break;
		case TYPE_TAB:
			if (Button == F_INPUT_MOUSE_0)
				SetStatus(STATUS_DOWN);
			InvokeEvent(m_Event, new FWidgetEvent_Click(true, Button));
			break;
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	OnMouseRelease
// Description:	N/A
// ----------------------------------------------------------------
bool FButton::OnMouseRelease(const FInputState&, int Button)
{
	if (GetFlags().IsSet(FLAG_DISABLED))
		return false;

	switch (m_Type)
	{
	case TYPE_STANDARD:
		if (m_Status == STATUS_DOWN)
		{
			InvokeEvent(m_Event, new FWidgetEvent_Click(false, Button));
			SetStatus(STATUS_UP);
		}
		break;
	case TYPE_TOGGLE:
		break;
	case TYPE_TAB:
		break;
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	OnMouseLeave
// Description:	N/A
// ----------------------------------------------------------------
void FButton::OnMouseLeave(const FInputState&)
{
	if (m_Type == TYPE_STANDARD)
		SetStatus(STATUS_UP);
}

// ----------------------------------------------------------------
// Function:	CalculateDesiredSize
// Description:	N/A
// ----------------------------------------------------------------
ivec2 FButton::CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& /*LayoutSize*/) const
{
	if (m_CachedDesiredSize.IsDirty(pStyleSheet))
	{
		const FFont* pFont = pStyleSheet->GetFont(GetStyle(pStyleSheet));
		const ivec2 Measure = pTextProcessor->Measure(m_Text, pFont, 0);

		m_CachedDesiredSize.Refresh(pStyleSheet, Measure);
	}

	return m_CachedDesiredSize;
}

// ----------------------------------------------------------------
// Function:	SetText
// Description:	N/A
// ----------------------------------------------------------------
void FButton::SetText(const FString& Text)
{
	m_Text = Text;
	m_CachedDesiredSize.MarkDirty();

	Repaint();
}

// ----------------------------------------------------------------
// Function:	SetStatus
// Description:	N/A
// ----------------------------------------------------------------
void FButton::SetStatus(LStatus Status)
{
	if (Status != m_Status)
	{
		m_Status = Status;

		Repaint();
	}
}

// ----------------------------------------------------------------
// Function:	BeginHintFlash
// Description:	N/A
// ----------------------------------------------------------------
void FButton::BeginHintFlash()
{
	m_FlashStartTime = FPlatform::GetMonotonicTime();

	Repaint();
}
