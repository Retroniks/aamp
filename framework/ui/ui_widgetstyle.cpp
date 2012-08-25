// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: ui_widgetstyle.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/base/adt/propertyutil.h>
#include "ui_widgetstyle.h"

static const char* g_VerticalAlignmentEnumStr[] = { "top", "center", "bottom", 0x0 };
static const char* g_HorizontalAlignmentEnumStr[] = { "left", "center", "right" , 0x0 };

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Load
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FWidgetStyle::Load(const FPropertyTreeHashKey& Properties)
{
	const FCanvasMargin DefaultMargin;

	// Margin
	if (Properties.IsPropertyKeyUsed("MARGIN"))
	{
		m_SetProperties.Add(F_STYLEPROPERTY_MARGIN);
		m_Margin = FPropertyUtil::ParseMargin(Properties, FHashKey("MARGIN"), DefaultMargin);
	}
	// Border
	if (Properties.IsPropertyKeyUsed("BORDER"))
	{
		m_SetProperties.Add(F_STYLEPROPERTY_BORDER);
		m_Border = FPropertyUtil::ParseMargin(Properties, FHashKey("BORDER"), DefaultMargin);
	}
	// Padding
	if (Properties.IsPropertyKeyUsed("PADDING"))
	{
		m_SetProperties.Add(F_STYLEPROPERTY_PADDING);
		m_Padding = FPropertyUtil::ParseMargin(Properties, FHashKey("PADDING"), DefaultMargin);
	}
	// Vertical alignment
	if (Properties.IsPropertyKeyUsed("VERTICALALIGNMENT"))
	{
		m_SetProperties.Add(F_STYLEPROPERTY_ALIGNMENT_V);
		m_VerticalAlignment = Properties.ParseEnum<FRectVerticalAlign>("VERTICALALIGNMENT", g_VerticalAlignmentEnumStr, m_VerticalAlignment, F_RECT_VALIGN_TOP);
	}
	// Horizontal alignment
	if (Properties.IsPropertyKeyUsed("HORIZONTALALIGNMENT"))
	{
		m_SetProperties.Add(F_STYLEPROPERTY_ALIGNMENT_H);
		m_HorizontalAlignment = Properties.ParseEnum<FRectHorizontalAlign>("HORIZONTALALIGNMENT", g_HorizontalAlignmentEnumStr, m_HorizontalAlignment, F_RECT_HALIGN_LEFT);
	}
	// Brush
	if (Properties.IsPropertyKeyUsed("BRUSH"))
	{
		m_SetProperties.Add(F_STYLEPROPERTY_BRUSH);
		m_BrushName = Properties.GetValue<FString>("BRUSH", "");
	}
}
