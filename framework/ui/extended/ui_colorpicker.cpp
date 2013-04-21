// ----------------------------------------------------------------
// File: ui_colorpicker.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/adt/propertyutil.h>
#include <framework/ui/ui.h>
#include <framework/ui/layouts/ui_layerlayout.h>
#include <framework/graphics/raster/bitmap.h>
#include "ui_colorpicker.h"

F_CLASS_REGISTER(FColorWidget);

// ----------------------------------------------------------------
// Function:	FColorWidget
// Description: N/A
// ----------------------------------------------------------------
FColorWidget::FColorWidget()
{
	m_Color = F_COLOR_WHITE;
}

// ----------------------------------------------------------------
// Function:	OnPaint
// Description: N/A
// ----------------------------------------------------------------
void FColorWidget::OnPaint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const
{
	pCanvas->PaintRect(Rect, m_Color);
}

// ----------------------------------------------------------------
// Function:	OnMouseClick
// Description: N/A
// ----------------------------------------------------------------
bool FColorWidget::OnMouseClick(const FArrangedWidget& ArrangedWidget, const FInputState&, int Button)
{
	FSharedPtr<FColorPicker> ColorPicker = FClassFactory::Create<FColorPicker>();

	FSharedPtr<FCompoundWidget> Root = ArrangedWidget.GetUserInterface()->GetRootWidget();
	FSharedPtr<FLayerLayout> Layer = Root->FindChild("MainFrame.LayerLayout");

	ColorPicker->OpenWindow(Layer, GetThis());

	return true;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	FColorPicker_HSL
// Description: N/A
// ----------------------------------------------------------------
FColorPicker_HSL::FColorPicker_HSL()
{
	m_bSelecting = false;
	m_bStaleTexture = false;
}

// ----------------------------------------------------------------
// Function:	OnPaint
// Description: N/A
// ----------------------------------------------------------------
void FColorPicker_HSL::OnPaint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const
{
	// Update last arranged rect
	m_LastRect = Rect;

	// Check if we need to rebuild the texture
	if (Rect.GetDimensions() != m_Texture.GetDimensions())
		m_bStaleTexture = true;

	// Paint texture
	pCanvas->PaintTexture(Rect, &m_Texture);
}

// ----------------------------------------------------------------
// Function:	BuildTexture
// Description: N/A
// ----------------------------------------------------------------
void FColorPicker_HSL::BuildTexture(const vec3& HSL)
{
	FBitmap Bitmap;
	Bitmap.Create(FBitmap::FMT_RGB8, m_LastRect.GetWidth(), m_LastRect.GetHeight());

	m_Texture.Create(m_LastRect.GetWidth(), m_LastRect.GetHeight(), nullptr, F_RENDER_TEXTURE_FMT_RGB8, F_RENDER_TEXTURE_FILTER_NEAREST, F_RENDER_TEXTURE_CLAMP_NONE);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

F_CLASS_REGISTER(FColorPicker_H);

// ----------------------------------------------------------------
// Function:	OnMouseMove
// Description: N/A
// ----------------------------------------------------------------
bool FColorPicker_H::OnMouseMove(const FArrangedWidget&, const FInputState&)
{
	return true;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

F_CLASS_REGISTER(FColorPicker_SL);

// ----------------------------------------------------------------
// Function:	OnMouseMove
// Description: N/A
// ----------------------------------------------------------------
bool FColorPicker_SL::OnMouseMove(const FArrangedWidget&, const FInputState&)
{
	return true;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

F_CLASS_REGISTER(FColorPicker);

// ----------------------------------------------------------------
// Function:	FColorPicker
// Description: N/A
// ----------------------------------------------------------------
FColorPicker::FColorPicker()
{
	// Create widgets
	SetChild( CreateFromFile("d:/code/jmbtech2/source/code/framework/ui/extended/ui_colorpicker.ui") );
}

// ----------------------------------------------------------------
// Function:	OnMouseClick
// Description: N/A
// ----------------------------------------------------------------
bool FColorPicker::OnMouseClick(const FArrangedWidget&, const FInputState&, int Button)
{
	return true;
}

// ----------------------------------------------------------------
// Function:	OnMouseMove
// Description: N/A
// ----------------------------------------------------------------
bool FColorPicker::OnMouseMove(const FArrangedWidget&, const FInputState&)
{
	return true;
}

// ----------------------------------------------------------------
// Function:	CalculateDesiredSize
// Description: N/A
// ----------------------------------------------------------------
ivec2 FColorPicker::CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const
{
	return LayoutSize;
}
