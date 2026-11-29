// ----------------------------------------------------------------
// File: ui_label.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/graphics/text/textprocessor.h>
#include <framework/ui/ui_stylesheet.h>
#include "ui_label.h"

F_CLASS_REGISTER(FLabel);

// ----------------------------------------------------------------
// Function:	Setup
// Description:	N/A
// ----------------------------------------------------------------
bool FLabel::Setup(const FPropertyMapStringKey& Properties)
{
	if (!LSuperClass::Setup(Properties))
		return false;

	m_Text = Properties.ReturnPropertyValue<FString>("Text", "<Label>");
	m_UsageText = Properties.ReturnPropertyValue<FString>("UsageText", "");
	m_CachedDesiredSize.MarkDirty();

	return true;
}

// ----------------------------------------------------------------
// Function:	Paint
// Description:	N/A
// ----------------------------------------------------------------
void FLabel::Paint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const
{
	LSuperClass::Paint(pStyleSheet, pCanvas, Rect, PaintFlags);

	const FFont* pFont = pStyleSheet->GetFont(GetStyle(pStyleSheet));

	if (m_Text.IsNonEmpty())
	{
		pCanvas->PaintText(GetContentRect(pStyleSheet, Rect), m_Text, pFont, GetTextColor(pStyleSheet), GetTextStyle(pStyleSheet));
	}
	else if (m_UsageText.IsNonEmpty())
	{
		FColor32 TextColor = GetTextColor(pStyleSheet);
		TextColor.SetAlphaI8(uint8(TextColor.GetAlphaI8() * 32 / 256));

		pCanvas->PaintText(GetContentRect(pStyleSheet, Rect), m_UsageText, pFont, TextColor, GetTextStyle(pStyleSheet));
	}
}

// ----------------------------------------------------------------
// Function:	SetText
// Description:	N/A
// ----------------------------------------------------------------
void FLabel::SetText(const FString& Text)
{
	if (Text != m_Text)
	{
		m_Text = Text;
		m_CachedDesiredSize.MarkDirty();

		Rearrange();
	}
}

// ----------------------------------------------------------------
// Function:	SetUsageText
// Description:	N/A
// ----------------------------------------------------------------
void FLabel::SetUsageText(const FString& Text)
{
	if (Text != m_UsageText)
	{
		m_UsageText = Text;
		m_CachedDesiredSize.MarkDirty();

		Rearrange();
	}
}

// ----------------------------------------------------------------
// Function:	CalculateDesiredSize
// Description:	N/A
// ----------------------------------------------------------------
ivec2 FLabel::CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const
{
	const int TextStyle = GetTextStyle(pStyleSheet);

	if (m_CachedDesiredSize.IsDirty(pStyleSheet) || (TextStyle & F_TEXTSTYLE_WORDWRAP))
	{
		const FFont* pFont = pStyleSheet->GetFont(GetStyle(pStyleSheet));
		const ivec2 DesiredSize = pTextProcessor->Measure(m_Text.IsEmpty() ? m_UsageText : m_Text, pFont, TextStyle, &LayoutSize);

		m_CachedDesiredSize.Refresh(pStyleSheet, DesiredSize);
	}

	return m_CachedDesiredSize;
}

// ----------------------------------------------------------------
// Function:	GetTextStyle
// Description:	N/A
// ----------------------------------------------------------------
int FLabel::GetTextStyle(const FStyleSheet* pStyleSheet) const
{
	const FStyle& Style = GetStyle(pStyleSheet);

	int TextStyle = F_TEXTSTYLE_ALIGN_V_CENTER | Style.GetTextStyle();

	if (Style.m_TextStyle.IsSet(FStyle::TEXTSTYLE_WORDWRAP))
		TextStyle |= F_TEXTSTYLE_WORDWRAP;
	if (Style.m_TextStyle.IsSet(FStyle::TEXTSTYLE_ALIGN_CENTER))
		TextStyle |= F_TEXTSTYLE_ALIGN_H_CENTER;
	else if (Style.m_TextStyle.IsSet(FStyle::TEXTSTYLE_ALIGN_RIGHT))
		TextStyle |= F_TEXTSTYLE_ALIGN_H_RIGHT;

	return TextStyle;
}
