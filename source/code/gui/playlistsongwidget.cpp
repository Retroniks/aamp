// ----------------------------------------------------------------
// File: playlistsongwidget.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/input/inputdrv.h>
#include <framework/graphics/text/textprocessor.h>
#include <framework/ui/ui_stylesheet.h>
#include "playlistsongwidget.h"

F_CLASS_REGISTER(APlaylistSongWidget);

// ----------------------------------------------------------------
// Function:	APlaylistSongWidget
// Description:	N/A
// ----------------------------------------------------------------
APlaylistSongWidget::APlaylistSongWidget()
{
	// Optimize for rendering speed
	GetFlagsRef().Add(FLAG_NO_CLIP);
	GetFlagsRef().Add(FLAG_NO_NEW_LAYER);
}

// ----------------------------------------------------------------
// Function:	OnMouseDoubleClick
// Description:	N/A
// ----------------------------------------------------------------
bool APlaylistSongWidget::OnMouseDoubleClick(const FInputState& /*InputState*/, int Button)
{
	if (Button == F_INPUT_MOUSE_0)
		InvokeEvent("MainFrame:Play", new FWidgetEvent);

	return true;
}

// ----------------------------------------------------------------
// Function:	OnKeyboardScanCode
// Description:	N/A
// ----------------------------------------------------------------
bool APlaylistSongWidget::OnKeyboardScanCode(const FInputState& State, const FInputEvent& Event, const FInputEventScanCode& ScanCode)
{
	if (ScanCode.IsPress())
	{
		if (ScanCode.GetScanCode() == F_INPUT_KEY_RETURN)
		{
			InvokeEvent("MainFrame:Play", new FWidgetEvent);
			return true;
		}
		else if (ScanCode.GetScanCode() == F_INPUT_KEY_ESC)
		{
			InvokeEvent("MainFrame.PlaylistFilter:Clear", new FWidgetEvent);
			return true;
		}
	}

	return LSuperClass::OnKeyboardScanCode(State, Event, ScanCode);
}

// ----------------------------------------------------------------
// Function:	Paint
// Description:	N/A
// ----------------------------------------------------------------
void APlaylistSongWidget::Paint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const
{
	LSuperClass::Paint(pStyleSheet, pCanvas, Rect, PaintFlags);

	const FStyle& Style = GetStyle(pStyleSheet);
	const FFont* pFont = pStyleSheet->GetFont(Style);
	const FCanvasRect ContentRect = Rect - GetPadding(pStyleSheet);

	FCanvasRect TextRect = ContentRect;

	for (int i = 0; i < F_ARRAY_LENGTH(m_aPrefixIcons); i++)
	{
		if (m_aPrefixIcons[i].IsValidKey())
		{
			const FStyleBrush& Brush = pStyleSheet->FindBrush(m_aPrefixIcons[i]);
			Brush.Paint(pCanvas, TextRect);
			TextRect.TranslateLeft(Brush.GetWidth() + 2);
		}
	}

	const ivec2 MeasuredSize = pCanvas->PaintText(TextRect, m_Text, pFont, GetTextColor(pStyleSheet), F_TEXTSTYLE_ALIGN_V_CENTER | Style.GetTextStyle());
	TextRect.TranslateLeft(MeasuredSize.x + 2);

	for (int i = 0; i < F_ARRAY_LENGTH(m_aPostfixIcons); i++)
	{
		if (m_aPostfixIcons[i].IsValidKey())
		{
			const FStyleBrush& Brush = pStyleSheet->FindBrush(m_aPostfixIcons[i]);
			Brush.Paint(pCanvas, TextRect);
			TextRect.TranslateLeft(Brush.GetWidth() + 2);
		}
	}

	PaintSelection(pStyleSheet, pCanvas, ContentRect, PaintFlags);
}

// ----------------------------------------------------------------
// Function:	CalculateDesiredSize
// Description:	N/A
// ----------------------------------------------------------------
ivec2 APlaylistSongWidget::CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& /*LayoutSize*/) const
{
	if (m_CachedDesiredSize.IsDirty(pStyleSheet))
	{
		const FFont* pFont = pStyleSheet->GetFont(GetStyle(pStyleSheet));
		ivec2 DesiredSize = pTextProcessor->Measure(m_Text, pFont, 0);
		DesiredSize.x += 2;

		for (int i = 0; i < F_ARRAY_LENGTH(m_aPrefixIcons); i++)
		{
			if (m_aPrefixIcons[i].IsValidKey())
			{
				const FStyleBrush& Brush = pStyleSheet->FindBrush(m_aPrefixIcons[i]);
				DesiredSize.x += Brush.GetWidth() + 2;
				DesiredSize.y = FMax(DesiredSize.y, Brush.GetHeight());
			}
		}

		for (int i = 0; i < F_ARRAY_LENGTH(m_aPostfixIcons); i++)
		{
			if (m_aPostfixIcons[i].IsValidKey())
			{
				const FStyleBrush& Brush = pStyleSheet->FindBrush(m_aPostfixIcons[i]);
				DesiredSize.x += Brush.GetWidth() + 2;
				DesiredSize.y = FMax(DesiredSize.y, Brush.GetHeight());
			}
		}

		m_CachedDesiredSize.Refresh(pStyleSheet, DesiredSize);
	}

	return m_CachedDesiredSize;
}
