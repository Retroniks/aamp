// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: ui_stylesheet.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/base/delegate.h>
#include <framework/base/adt/map.h>
#include <framework/base/adt/propertykey.h>
#include <framework/graphics/text/font.h>
#include <framework/graphics/raster/canvas.h>
#include "ui_widget.h"

typedef FSharedPtr<FTexture> FTextureSP;

// Color palette
enum FUIColor
{
	F_UI_COLOR_TEXT,
	F_UI_COLOR_HIGHLIGHT,
	F_UI_COLOR_SELECTION,
	F_UI_COLOR_SELECTION_INACTIVE,
	F_UI_MAX_COLORS,
};

// Type faces
enum FUITypeFace
{
	F_UI_TYPEFACE_DEFAULT,
	F_UI_TYPEFACE_DEFAULT_BOLD,
	F_UI_TYPEFACE_CUSTOM0,
	F_UI_TYPEFACE_CUSTOM1,
	F_UI_TYPEFACE_CUSTOM2,
	F_UI_TYPEFACE_CUSTOM3,
	F_UI_MAX_TYPEFACES
};

enum FUIBrushType
{
	F_UI_BRUSHTYPE_TILED,
	F_UI_BRUSHTYPE_STRECHED,
	F_UI_BRUSHTYPE_CENTERED,
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FUIBrush
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
struct FUIBrush
{
	FUIBrush() : m_pTexture(nullptr) { }

	// Paint brush
	void Paint(FCanvas* pCanvas, const FCanvasRect& Rect, const FColor32& Color = F_COLOR_WHITE) const;
	// Paint as F_UI_BRUSHTYPE_TILED
	void PaintTiled(FCanvas* pCanvas, const FCanvasRect& Rect, const FColor32& Color) const;
	// Paint as F_UI_BRUSHTYPE_CENTERED
	void PaintCentered(FCanvas* pCanvas, const FCanvasRect& Rect, const FColor32& Color) const;
	// Paint as F_UI_BRUSHTYPE_STRECHED_WITH_MARGIN
	void PaintStreched(FCanvas* pCanvas, const FCanvasRect& Rect, const FColor32& Color) const;

	// Returns the texture width
	int GetWidth() const { return m_TextureRect.GetWidth(); }
	// Returns the texture height
	int GetHeight() const { return m_TextureRect.GetHeight(); }
	// Returns the texture dimensions
	ivec2 GetDimensions() const { return m_TextureRect.GetDimensions(); }

	// Brush type
	FUIBrushType m_Type;
	// Texture
	FTexture* m_pTexture;
	// Texture coordinates
	FCanvasRect m_TextureRect;
	// Texture margin
	FCanvasMargin m_TextureMargin;
	// Mul color
	FColor32 m_Color;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FStyle
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
struct FStyle
{
	enum LSizeRule
	{
		SIZERULE_AUTO,						// Use the widgets desired size
		SIZERULE_FILL,						// Fill entire space
	};

	FStyle();
	~FStyle();

	// Load from property tree
	void Load(const FPropertyTreeHashKey&);

	// Font to use
	FFont* m_pFont;
	// Brush name hash
	FHashKey m_BrushName;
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
	// Size rule
	LSizeRule m_SizeRule;
	// Fixed width. Only valid if > 0
	int16 m_FixedWidth;
	// Fixed height. Only valid if > 0
	int16 m_FixedHeight;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FStyleSheet
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FStyleSheet
{
public:
	typedef FDelegate2<const FString&, FImage&, bool> LImageLoader;
	typedef FDelegate1<const FString&, FSharedPtr<FTypeFace> > LTypeFaceLoader;

	// Load from file
	bool Load(const FString& Filename, LImageLoader pfnImageLoader, LTypeFaceLoader pfnTypeFaceLoader);
	// Paint a brush
	void PaintBrush(FCanvas* pCanvas, const FHashKey& NameHash, const FCanvasRect&, const FColor32& Color = F_COLOR_WHITE) const;
	// Find a image by name
	const FUIBrush& FindBrush(const FHashKey& NameHash) const;
	// Find a style by name
	const FStyle& FindStyle(const FHashKey& NameHash) const;

	// Returns a specific font
	FSharedPtr<FFont> GetFont(FUITypeFace TypeFace = F_UI_TYPEFACE_DEFAULT, int Size = 0) const;
	// Return a color from the palette
	const FColor32& GetColor(FUIColor Color) const { return m_ColorPalette[Color]; }
	// Returns the default font size
	int GetDefaultFontSize() const { return m_DefaultFontSize; }

private:
	// Brush definitions
	FMap<uint32, FUIBrush> m_Brushes;
	// All image definitions
	FMap<uint32, FStyle> m_Styles;
	// Skin texture
	FTexture m_Texture;
	// Type faces
	FSharedPtr<FTypeFace> m_TypeFaces[F_UI_MAX_TYPEFACES];
	// Color palette
	FColor32 m_ColorPalette[F_UI_MAX_COLORS];
	// Default font size
	int32 m_DefaultFontSize;
};
