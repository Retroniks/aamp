// ----------------------------------------------------------------
// File: ui_label.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/graphics/text/textprocessor.h>
#include <framework/ui/ui_stylesheet.h>
#include "ui_label.h"

F_CLASS_REGISTER(FLabel);

// ----------------------------------------------------------------
// Function:	FLabel
// Description: N/A
// ----------------------------------------------------------------
FLabel::FLabel()
{
}

// ----------------------------------------------------------------
// Function:	Construct
// Description: N/A
// ----------------------------------------------------------------
bool FLabel::Construct(FUserInterface* pUI, const FPropertyMapStringKey& Properties)
{
	if (!LSuperClass::Construct(pUI, Properties))
		return false;

	m_Text = Properties.GetPropertyValue<FString>("TEXT", "<Label>");
	m_CachedDesiredSize.MarkDirty();

	return true;
}

// ----------------------------------------------------------------
// Function:	OnPaint
// Description: N/A
// ----------------------------------------------------------------
void FLabel::OnPaint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const
{
	LSuperClass::OnPaint(pStyleSheet, pCanvas, Rect, PaintFlags);

	const FFont* pFont = pStyleSheet->GetFont(GetStyle(pStyleSheet));

	pCanvas->PaintText(Rect - GetPadding(pStyleSheet), m_Text, pFont, GetTextColor(pStyleSheet), GetTextStyle(pStyleSheet));
}

// ----------------------------------------------------------------
// Function:	SetText
// Description: N/A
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
// Function:	CalculateDesiredSize
// Description: N/A
// ----------------------------------------------------------------
ivec2 FLabel::CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const
{
	const int TextStyle = GetTextStyle(pStyleSheet);

	if (m_CachedDesiredSize.IsDirty(pStyleSheet) || (TextStyle & F_TEXTSTYLE_WORDWRAP))
	{
		const FFont* pFont = pStyleSheet->GetFont(GetStyle(pStyleSheet));
		const ivec2 DesiredSize = pTextProcessor->Measure(m_Text, pFont, TextStyle, &LayoutSize);

		m_CachedDesiredSize.Refresh(pStyleSheet, DesiredSize);
	}

	return m_CachedDesiredSize;
}

// ----------------------------------------------------------------
// Function:	GetTextStyle
// Description: N/A
// ----------------------------------------------------------------
int FLabel::GetTextStyle(const FStyleSheet* pStyleSheet) const
{
	const FStyle& Style = GetStyle(pStyleSheet);

	int TextStyle = F_TEXTSTYLE_ALIGN_V_CENTER;

	if (Style.m_TextStyle.IsSet(FStyle::TEXTSTYLE_WORDWRAP))
		TextStyle |= F_TEXTSTYLE_WORDWRAP;
	if (Style.m_TextStyle.IsSet(FStyle::TEXTSTYLE_ALIGN_CENTER))
		TextStyle |= F_TEXTSTYLE_ALIGN_H_CENTER;
	else if (Style.m_TextStyle.IsSet(FStyle::TEXTSTYLE_ALIGN_RIGHT))
		TextStyle |= F_TEXTSTYLE_ALIGN_H_RIGHT;

	return TextStyle;
}
