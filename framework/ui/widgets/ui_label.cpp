// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: ui_label.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/graphics/text/textprocessor.h>
#include <framework/ui/ui_style.h>
#include "ui_label.h"

F_CLASS_REGISTER(FLabel);

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Construct
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FLabel::Construct(const FPropertyTreeHashKey& Properties)
{
	// Set default flags
	m_Flags.Add(FLAG_TEXT_ALIGN_CENTER);

	if (!LSuperClass::Construct(Properties))
		return false;

	m_Text = Properties.GetValue<FString>("TEXT", "<Label>");

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnPaint
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FLabel::OnPaint(FUIStyle* pStyle, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags)
{
	const FFont& Font = pStyle->GetFont(F_UI_TYPEFACE_DEFAULT);
	
	int TextStyle = F_TEXTSTYLE_ALIGN_V_CENTER;

	if (m_Flags.IsSet(FLAG_TEXT_ALIGN_CENTER))
		TextStyle |= F_TEXTSTYLE_ALIGN_H_CENTER;
	else if (m_Flags.IsSet(FLAG_TEXT_ALIGN_RIGHT))
		TextStyle |= F_TEXTSTYLE_ALIGN_H_RIGHT;
	
	pCanvas->PaintText(Rect, m_Text, Font, pStyle->GetColor(F_UI_COLOR_TEXT), TextStyle);
}
#include <framework/base/timer.h>
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetLocalDesiredSize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
ivec2 FLabel::GetLocalDesiredSize(FUIStyle* pStyle, const FCanvasRect& LayoutRect) const
{
	FScopeTimer t("test", 0);

	const FFont& Font = pStyle->GetFont(F_UI_TYPEFACE_DEFAULT);
	ivec2 Measure = FTextProcessor::Measure(m_Text, Font);

	return Measure + ivec2(4, 4);
}
