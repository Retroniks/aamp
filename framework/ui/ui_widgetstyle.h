// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: ui_widgetstyle.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/base/adt/propertytree.h>
#include <framework/graphics/raster/canvas.h>

class FFont;

// Style properties
enum FWidgetStyleProperty
{
	F_STYLEPROPERTY_FONT		= F_BIT(0),
	F_STYLEPROPERTY_BRUSH		= F_BIT(1),
	F_STYLEPROPERTY_MARGIN		= F_BIT(2),
	F_STYLEPROPERTY_BORDER		= F_BIT(3),
	F_STYLEPROPERTY_PADDING		= F_BIT(4),
	F_STYLEPROPERTY_ALIGNMENT_V	= F_BIT(5),
	F_STYLEPROPERTY_ALIGNMENT_H	= F_BIT(6),
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FWidgetStyle
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
struct FWidgetStyle
{
	// Load from property tree
	void Load(const FPropertyTreeHashKey&);

	FFlagField<FWidgetStyleProperty> m_SetProperties;
	// The empty space around this widgets
	FCanvasMargin m_Margin;
	// The filled space between the margin and padding
	FCanvasMargin m_Border;
	// The inner space from the border to the first child widget
	FCanvasMargin m_Padding;
	// Vertical alignment
	FRectVerticalAlign m_VerticalAlignment;
	// Horizontal alignment
	FRectHorizontalAlign m_HorizontalAlignment;
	// Brush name hash
	FHashKey m_BrushName;
	// Font to use
	FFont* m_pFont;
};
