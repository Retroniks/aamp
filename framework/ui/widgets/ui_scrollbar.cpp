// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: ui_scrollbar.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/ui/ui_style.h>
#include "ui_scrollbar.h"

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FScrollBar
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FScrollBar::FScrollBar()
{
	m_WindowHeight = 0;
	m_VirtualHeight = 0;
	m_ThumbPosition = 0;
	m_ScrollUnit = UNIT_VALUE;
	m_ScrollSpeed = 1;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Construct
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FScrollBar::Construct(const FPropertyTreeHashKey& Properties)
{
	if (!LSuperClass::Construct(Properties))
		return false;

	Properties.GetValue("SCROLLSPEED", m_ScrollSpeed);
	Properties.GetValue("WINDOWHEIGHT", m_WindowHeight);
	Properties.GetValue("VIRTUALHEIGHT", m_VirtualHeight);
	Properties.GetValue("THUMBPOSITION", m_ThumbPosition);

	if (Properties.GetValue<bool>("PERCENTAL", false))
		m_ScrollUnit = UNIT_PERCENT;
	else
		m_ScrollUnit = UNIT_VALUE;

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseWheel
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FScrollBar::OnMouseWheel(const FArrangedWidget&, const FInputState&, int Delta)
{
	Scroll(-Delta);
	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Scroll
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FScrollBar::Scroll(int nSteps)
{
	if (m_ScrollUnit == UNIT_VALUE)
		SetThumbPosition(m_ThumbPosition + nSteps * m_ScrollSpeed);
	else if (m_ScrollUnit == UNIT_PERCENT)
		SetThumbPosition(m_ThumbPosition + nSteps * m_VirtualHeight * m_ScrollSpeed / 100);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetThumbPosition
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FScrollBar::SetThumbPosition(int ThumbPosition)
{
	m_ThumbPosition = FClamp(ThumbPosition, 0, FMax(0, m_VirtualHeight - m_WindowHeight));
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetHeights
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FScrollBar::SetHeights(int WindowHeight, int VirtualHeight)
{
	m_WindowHeight = WindowHeight;
	m_VirtualHeight = VirtualHeight;
	m_ThumbPosition = FClamp(m_ThumbPosition, 0, FMax(0, VirtualHeight - WindowHeight));
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

F_CLASS_REGISTER(FScrollBarVertical);

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnPaint
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FScrollBarVertical::OnPaint(FUIStyle* pStyle, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags)
{
	int ThumbHeight = Rect.GetHeight();
	int ThumbPosition = 0;

	if (m_VirtualHeight > m_WindowHeight)
	{
		ThumbHeight = FMax(Rect.GetHeight() * m_WindowHeight / m_VirtualHeight, 16);
		ThumbPosition = (Rect.GetHeight() - ThumbHeight) * m_ThumbPosition / (m_VirtualHeight - m_WindowHeight);
	}

	FCanvasRect ThumbRect = FCanvasRect::SizeConstruct(ivec2(Rect.GetWidth(), ThumbHeight));
	ThumbRect.Align(Rect, F_RECT_HALIGN_RIGHT, F_RECT_VALIGN_TOP, 0, ThumbPosition);

	pStyle->PaintBrush(pCanvas, "SCROLLBAR.VERTICAL.BACKGROUND", Rect);
	pStyle->PaintBrush(pCanvas, "SCROLLBAR.VERTICAL.THUMB", ThumbRect);

	if (m_VirtualHeight > m_WindowHeight)
		pStyle->PaintBrush(pCanvas, "SCROLLBAR.VERTICAL.THUMB.USABLE", ThumbRect);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetLocalDesiredSize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
ivec2 FScrollBarVertical::GetLocalDesiredSize(FUIStyle* pStyle, const FCanvasRect& LayoutRect) const
{
	const FUIBrush* pBrush = pStyle->FindBrush("SCROLLBAR.VERTICAL.BACKGROUND");
	return ivec2(pBrush->m_TextureRect.GetWidth(), LayoutRect.GetHeight());
}
