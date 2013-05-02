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

	LProgramConstants DefaultConstants;
	DefaultConstants.m_HSL = vec3(0.0, 1.0, 0.5);

	m_Constants.Create(F_RENDER_BUFFER_CONSTANT, F_RENDER_USAGE_STATIC, sizeof(LProgramConstants));
	m_Constants.Update(F_RENDER_LOCALDATA_NEED_COPY, &DefaultConstants);

	m_Attrib.SetBlendMode(F_RENDER_BLENDMODE_REPLACE);
	m_Attrib.SetProgramConstants(1, &m_Constants);
}

// ----------------------------------------------------------------
// Function:	OnPaint
// Description: N/A
// ----------------------------------------------------------------
void FColorPicker_HSL::OnPaint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const
{
	FCanvasRect RectUV = FCanvasRect::SizeConstruct(1, 1);
	pCanvas->PaintComplex(Rect, RectUV, &m_Attrib);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

F_CLASS_REGISTER(FColorPicker_H);

// ----------------------------------------------------------------
// Function:	FColorPicker_H
// Description: N/A
// ----------------------------------------------------------------
FColorPicker_H::FColorPicker_H()
{
	m_Attrib.SetProgram("gui_colorpicker", 1);
}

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
// Function:	FColorPicker_SL
// Description: N/A
// ----------------------------------------------------------------
FColorPicker_SL::FColorPicker_SL()
{
	m_Attrib.SetProgram("gui_colorpicker", 0);
}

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
