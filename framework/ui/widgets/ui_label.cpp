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
// Function:	FLabel
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FLabel::FLabel()
{
	SetMargin(1);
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
void FLabel::OnPaint(const FUIStyle* pStyle, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const
{
	const FSharedPtr<FFont>& Font = pStyle->GetFont(F_UI_TYPEFACE_DEFAULT);
	
	int TextStyle = F_TEXTSTYLE_ALIGN_V_CENTER;

	if (m_Flags.IsSet(FLAG_TEXT_ALIGN_CENTER))
		TextStyle |= F_TEXTSTYLE_ALIGN_H_CENTER;
	else if (m_Flags.IsSet(FLAG_TEXT_ALIGN_RIGHT))
		TextStyle |= F_TEXTSTYLE_ALIGN_H_RIGHT;

	// Background
	if (m_Background != F_HASH32_EMPTY)
		pStyle->PaintBrush(pCanvas, m_Background, Rect);

	// Text
	pCanvas->PaintText(Rect, m_Text, Font, pStyle->GetColor(F_UI_COLOR_TEXT), TextStyle);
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
// Function:	GetLocalDesiredSize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
ivec2 FLabel::GetLocalDesiredSize(const FUIStyle* pStyle, const FCanvasRect& LayoutRect) const
{
	if (m_CachedDesiredSize.IsDirty(pStyle))
	{
		const FSharedPtr<FFont>& Font = pStyle->GetFont(F_UI_TYPEFACE_DEFAULT);
		ivec2 DesiredSize = FTextProcessor::Measure(m_Text, Font);

		m_CachedDesiredSize.Refresh(pStyle, DesiredSize);
	}

	return m_CachedDesiredSize;
}
