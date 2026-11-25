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
// Function:	FButton
// Description:	N/A
// ----------------------------------------------------------------
FButton::FButton()
{
	UpdateBrushes();
}

// ----------------------------------------------------------------
// Function:	Setup
// Description:	N/A
// ----------------------------------------------------------------
bool FButton::Setup(const FPropertyMapStringKey& Properties)
{
	const char* pTypeNames[] = { "standard", "toggle", nullptr };

	if (!LSuperClass::Setup(Properties))
		return false;

	m_Type = Properties.ParseEnum<LType>("Type", pTypeNames, m_Type);
	m_Text = Properties.ReturnPropertyValue<FString>("Text", "");
	m_Event = Properties.ReturnPropertyValue<FString>("Event", "");
	m_CachedDesiredSize.MarkDirty();

	if (m_Type == LType::TOGGLE)
		m_Flags.Add(FWidget::FLAG_UPDATE);

	UpdateBrushes();

	return true;
}

// ----------------------------------------------------------------
// Function:	Update
// Description:	N/A
// ----------------------------------------------------------------
void FButton::Update(const FStepInfo&)
{
	if (m_Type != LType::TOGGLE)
	{
		m_Flags.Remove(FWidget::FLAG_UPDATE);
		return;
	}

	// Update status
	if (m_IsTogglePressed.IsValid())
		SetStatus(m_IsTogglePressed() ? LStatus::DOWN : LStatus::UP);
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

	if (m_Type == LType::STANDARD || m_Type == LType::TOGGLE)
	{
		if (bDisabled)
			pStyleSheet->PaintBrush(pCanvas, m_BrushDisabled, Rect);
		else if (m_Status == LStatus::DOWN)
			pStyleSheet->PaintBrush(pCanvas, m_BrushDown, Rect);
		else
			pStyleSheet->PaintBrush(pCanvas, m_BrushUp, Rect);

		if (m_Status == LStatus::DOWN)
		{
			const ivec2 Offset = GetWidgetProperties(pStyleSheet).ReturnPropertyValue<ivec2>("PressedContentOffset", ivec2(1, 1));
			ContentOffset = ivec2(GetUserInterface()->ScaleToDisplay(float32(Offset.x)), GetUserInterface()->ScaleToDisplay(float32(Offset.y)));
		}
	}
	else if (m_Type == LType::TAB)
	{
		if (m_Status == LStatus::DOWN)
			pStyleSheet->PaintBrush(pCanvas, m_BrushDown, Rect);
		else
			pStyleSheet->PaintBrush(pCanvas, m_BrushUp, Rect);
	}

	// Hint flash
	if (bDisabled == false)
	{
		const FDuration HintFlashTime = FDuration::FromSecondsF64(0.5f);
		const FDuration FlashTime = FPlatform::GetMonotonicTime() - m_FlashStartTime;

		if (FlashTime < HintFlashTime)
		{
			const float32 NormalizedTime = float32(FlashTime.ToSecondsF64() / HintFlashTime.ToSecondsF64());
			const float32 HintAlpha = 1.0f - FMath::Sqrt(NormalizedTime);
			const FColor32 Color(1.0f, 1.0f, 1.0f, HintAlpha);

			pStyleSheet->PaintBrush(pCanvas, "Button.Hint", Rect, Color);

			Repaint();
		}
	}

	if (m_Text.IsNonEmpty())
	{
		const FFont* pFont = pStyleSheet->GetFont(Style);
		const FColor32& TextColor = bDisabled ? pStyleSheet->GetColor(F_UI_COLOR_TEXT_DISABLED) : GetTextColor(pStyleSheet);

		pCanvas->PaintText(Rect.GetTranslated(ContentOffset), m_Text, pFont, TextColor, F_TEXTSTYLE_ALIGN_H_CENTER | F_TEXTSTYLE_ALIGN_V_CENTER | Style.GetTextStyle());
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
		case LType::STANDARD:
			if (Button == F_INPUT_MOUSE_0)
			{
				SetStatus(LStatus::DOWN);

				if (m_PressEvent.IsSet())
					InvokeEvent(m_PressEvent, new FWidgetEvent_Click(true, Button));
			}
			break;
		case LType::TOGGLE:
			InvokeEvent(m_Event, new FWidgetEvent_Click(true, Button));
			break;
		case LType::TAB:
			if (Button == F_INPUT_MOUSE_0)
				SetStatus(LStatus::DOWN);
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
		case LType::STANDARD:
			if (Button == F_INPUT_MOUSE_0 && m_Status == LStatus::DOWN)
			{
				InvokeEvent(m_Event, new FWidgetEvent_Click(false, Button));
				SetStatus(LStatus::UP);
			}
			break;
		case LType::TOGGLE:
			break;
		case LType::TAB:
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
	if (m_Type == LType::STANDARD)
		SetStatus(LStatus::UP);
}

// ----------------------------------------------------------------
// Function:	Flash
// Description:	Start hint flash animation
// ----------------------------------------------------------------
void FButton::Flash()
{
	m_FlashStartTime = FPlatform::GetMonotonicTime();

	Repaint();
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
// Function:	SetType
// Description:	N/A
// ----------------------------------------------------------------
void FButton::SetType(LType Type)
{
	m_Type = Type;

	UpdateBrushes();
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
// Function:	SetBrushes
// Description:	N/A
// ----------------------------------------------------------------
void FButton::SetBrushes(const FHashKey& BrushUp, const FHashKey& BrushDown, const FHashKey& BrushDisabled)
{
	m_BrushUp = BrushUp;
	m_BrushDown = BrushDown;
	m_BrushDisabled = BrushDisabled;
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
// Function:	UpdateBrushes
// Description:	N/A
// ----------------------------------------------------------------
void FButton::UpdateBrushes()
{
	if (m_Type == LType::STANDARD || m_Type == LType::TOGGLE)
	{
		m_BrushUp = "Button.Up";
		m_BrushDown = "Button.Down";
		m_BrushDisabled = "Button.Disabled";
	}
	else if (m_Type == LType::TAB)
	{
		m_BrushUp = "Tab.Button.Inactive";
		m_BrushDown = "Tab.Button";
		m_BrushDisabled = "";
	}
}
