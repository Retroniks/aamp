// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: ui_label.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/graphics/text/textprocessor.h>
#include <framework/ui/ui_stylesheet.h>
#include "ui_label.h"

F_CLASS_REGISTER(FLabel);

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FLabel
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FLabel::FLabel()
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Construct
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FLabel::Construct(const FPropertyTreeHashKey& Properties)
{
	if (!LSuperClass::Construct(Properties))
		return false;

	m_Text = Properties.GetValue<FString>("TEXT", "<Label>");
	m_CachedDesiredSize.MarkDirty();

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnPaint
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FLabel::OnPaint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const
{
	LSuperClass::OnPaint(pStyleSheet, pCanvas, Rect, PaintFlags);

	const FSharedPtr<FFont>& Font = pStyleSheet->GetFont(F_UI_TYPEFACE_DEFAULT);
	
	int TextStyle = F_TEXTSTYLE_ALIGN_V_CENTER;

	if (m_Flags.IsSet(FLAG_TEXT_ALIGN_CENTER))
		TextStyle |= F_TEXTSTYLE_ALIGN_H_CENTER;
	else if (m_Flags.IsSet(FLAG_TEXT_ALIGN_RIGHT))
		TextStyle |= F_TEXTSTYLE_ALIGN_H_RIGHT;

	// Text
	pCanvas->PaintText(Rect - GetPadding(pStyleSheet), m_Text, Font, pStyleSheet->GetColor(F_UI_COLOR_TEXT), TextStyle);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetText
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FLabel::SetText(const FString& Text)
{
	m_Text = Text;
	m_CachedDesiredSize.MarkDirty();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CalculateDesiredSize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
ivec2 FLabel::CalculateDesiredSize(const FStyleSheet* pStyleSheet, const FCanvasRect& LayoutRect) const
{
	if (m_CachedDesiredSize.IsDirty(pStyleSheet))
	{
		const FSharedPtr<FFont>& Font = pStyleSheet->GetFont(F_UI_TYPEFACE_DEFAULT);
		ivec2 DesiredSize = FTextProcessor::Measure(m_Text, Font);

		m_CachedDesiredSize.Refresh(pStyleSheet, DesiredSize);
	}

	return m_CachedDesiredSize;
}
