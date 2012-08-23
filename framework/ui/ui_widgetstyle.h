// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: ui_widgetstyle.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/base/adt/propertykey.h>
#include <framework/graphics/raster/canvas.h>

class FFont;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FWidgetStyle
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
struct FWidgetStyle
{
	// The empty space around this widgets
	FCanvasMargin m_Margin;
	// The inner space from the border to the first child widget
	FCanvasMargin m_Padding;
	// Brush name hash
	FHashKey m_BrushName;
	// Font to use
	FFont* m_pFont;
};
