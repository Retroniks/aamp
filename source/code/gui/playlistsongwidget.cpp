// ----------------------------------------------------------------
// File: playlistsongwidget.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/input/inputdrv.h>
#include <framework/graphics/text/textprocessor.h>
#include <framework/ui/ui_stylesheet.h>
#include <framework/ui/ui.h>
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
	const FCanvasRect ContentRect = GetContentRect(pStyleSheet, Rect);
	if (ContentRect.GetWidth() <= 0 || ContentRect.GetHeight() <= 0)
		return;

	// Paint selection
	PaintSelection(pStyleSheet, pCanvas, Rect, PaintFlags);

	// Create new layer if needed
	if (Style.HasBrush() || IsSelected())
		pCanvas->NewLayer();

	// Paint icons and text
	const ivec2 DesiredSize = CalculateDesiredSize(pStyleSheet, &pCanvas->GetTextProcessor(), ContentRect.GetDimensions());
	const bool bClipContent = DesiredSize.x >= ContentRect.GetWidth() || DesiredSize.y > ContentRect.GetHeight();
	if (bClipContent)
		pCanvas->PushViewport(ContentRect);

	FCanvasRect TextRect = ContentRect;

	for (int i = 0; i < F_ARRAY_LENGTH(m_aPrefixIcons); i++)
	{
		if (m_aPrefixIcons[i].IsValidKey())
		{
			const FStyleBrush& Brush = pStyleSheet->FindBrush(m_aPrefixIcons[i]);
			if (Brush.GetWidth() > 0)
			{
				Brush.Paint(pCanvas, TextRect);
				TextRect.TranslateLeft(Brush.GetWidth() + GetUserInterface()->ScaleToDisplay(2));
			}
		}
	}

	int PostfixWidth = 0;
	for (const FHashKey& Icon : m_aPostfixIcons)
	{
		if (Icon.IsValidKey())
		{
			const int Width = pStyleSheet->FindBrush(Icon).GetWidth();
			if (Width > 0)
				PostfixWidth += Width + GetUserInterface()->ScaleToDisplay(2);
		}
	}
	TextRect.TranslateRight(-PostfixWidth);

	ivec2 MeasuredSize(0, 0);
	if (TextRect.GetWidth() > 0)
	{
		if (bClipContent)
			pCanvas->PushViewport(TextRect);
		MeasuredSize = pCanvas->PaintText(TextRect, m_Text, pFont, GetTextColor(pStyleSheet), F_TEXTSTYLE_ALIGN_V_CENTER | Style.GetTextStyle());
		if (bClipContent)
			pCanvas->PopViewport();
	}

	FCanvasRect IconRect = ContentRect;
	IconRect.SetLeft(FMin(TextRect.GetLeft() + MeasuredSize.x, TextRect.GetRight()));

	for (int i = 0; i < F_ARRAY_LENGTH(m_aPostfixIcons); i++)
	{
		if (m_aPostfixIcons[i].IsValidKey())
		{
			const FStyleBrush& Brush = pStyleSheet->FindBrush(m_aPostfixIcons[i]);
			if (Brush.GetWidth() > 0)
			{
				IconRect.TranslateLeft(GetUserInterface()->ScaleToDisplay(2));
				Brush.Paint(pCanvas, IconRect);
				IconRect.TranslateLeft(Brush.GetWidth());
			}
		}
	}

	if (bClipContent)
		pCanvas->PopViewport();
}

// ----------------------------------------------------------------
// Function:	SetText
// Description:	N/A
// ----------------------------------------------------------------
void APlaylistSongWidget::SetText(const FString& Text)
{
	if (m_Text != Text)
	{
		m_Text = Text;
		m_CachedDesiredSize.MarkDirty();
		Rearrange();
	}
}

// ----------------------------------------------------------------
// Function:	SetPrefixIcon
// Description:	N/A
// ----------------------------------------------------------------
void APlaylistSongWidget::SetPrefixIcon(int iIcon, const FHashKey& Icon)
{
	if (m_aPrefixIcons[iIcon] != Icon)
	{
		m_aPrefixIcons[iIcon] = Icon;
		m_CachedDesiredSize.MarkDirty();
		Rearrange();
	}
}

// ----------------------------------------------------------------
// Function:	SetPostfixIcon
// Description:	N/A
// ----------------------------------------------------------------
void APlaylistSongWidget::SetPostfixIcon(int iIcon, const FHashKey& Icon)
{
	if (m_aPostfixIcons[iIcon] != Icon)
	{
		m_aPostfixIcons[iIcon] = Icon;
		m_CachedDesiredSize.MarkDirty();
		Rearrange();
	}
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

		for (int i = 0; i < F_ARRAY_LENGTH(m_aPrefixIcons); i++)
		{
			if (m_aPrefixIcons[i].IsValidKey())
			{
				const FStyleBrush& Brush = pStyleSheet->FindBrush(m_aPrefixIcons[i]);
				if (Brush.GetWidth() > 0)
				{
					DesiredSize.x += Brush.GetWidth() + GetUserInterface()->ScaleToDisplay(2);
					DesiredSize.y = FMax(DesiredSize.y, Brush.GetHeight());
				}
			}
		}

		for (int i = 0; i < F_ARRAY_LENGTH(m_aPostfixIcons); i++)
		{
			if (m_aPostfixIcons[i].IsValidKey())
			{
				const FStyleBrush& Brush = pStyleSheet->FindBrush(m_aPostfixIcons[i]);
				if (Brush.GetWidth() > 0)
				{
					DesiredSize.x += Brush.GetWidth() + GetUserInterface()->ScaleToDisplay(2);
					DesiredSize.y = FMax(DesiredSize.y, Brush.GetHeight());
				}
			}
		}

		m_CachedDesiredSize.Refresh(pStyleSheet, DesiredSize);
	}

	return m_CachedDesiredSize;
}
