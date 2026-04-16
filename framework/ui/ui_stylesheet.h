// ----------------------------------------------------------------
// File: ui_stylesheet.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/types/delegate.h>
#include <framework/base/types/uniqueptr.h>
#include <framework/base/types/flagfield.h>
#include <framework/base/container/flatmap.h>
#include <framework/base/container/propertykey.h>
#include <framework/base/container/propertymap.h>
#include <framework/graphics/text/font.h>
#include <framework/graphics/renderer/canvas.h>
#include <framework/graphics/gpu/gpu_texture.h>

class FGpuContext;
class FTextProcessor;

// Global style flags
enum FGlobalStyleFlags
{
	F_UI_STYLEFLAG_ANIMATE	= F_BIT(0), // Animations is allowed
};

extern const FHashKey F_UI_COLOR_SELECTION;
extern const FHashKey F_UI_COLOR_SELECTION_INACTIVE;
extern const FHashKey F_UI_COLOR_DROPTARGET_VALID;
extern const FHashKey F_UI_COLOR_DROPTARGET_INVALID;

// ----------------------------------------------------------------
// Class:		FUIBrush
// Description:	N/A
// ----------------------------------------------------------------
class FUIBrush
{
public:
	enum LType
	{
		TYPE_UNSCALED,		// Unscaled texture aligned in the input rectangle
		TYPE_TILE,			// Tile the entire texture inside of the input rectangle
		TYPE_BOX,			// A 3x3 box where the sides and the middle stretch based on the margin
		TYPE_BOX_HOLLOW,	// A 3x3 box where the sides stretch based on the margin. The middle is not painted
		TYPE_OUTERBORDER,	// A 3x3 border outside the input rectangle where the sides tile and the middle is empty. Used for drop shadows
	};

	// Load
	void Load(const FPropertyMapHashKey&);

	// Paint brush
	void Paint(FCanvas* pCanvas, const FCanvasRect& Rect, const FColor32& Color = F_COLOR_WHITE) const;
	// Paint as TYPE_UNSCALED
	void PaintUnscaled(FCanvas* pCanvas, const FCanvasRect& Rect, const FColor32& Color) const;
	// Paint as TYPE_TILE
	void PaintTile(FCanvas* pCanvas, const FCanvasRect& Rect, const FColor32& Color) const;
	// Paint as TYPE_BOX
	void PaintBox(FCanvas* pCanvas, const FCanvasRect& Rect, const FColor32& Color) const;
	// Paint as TYPE_BOX_HOLLOW
	void PaintBoxHollow(FCanvas* pCanvas, const FCanvasRect& Rect, const FColor32& Color) const;
	// Paint as TYPE_OUTERBORDER
	void PaintOuterBorder(FCanvas* pCanvas, const FCanvasRect& Rect, const FColor32& Color) const;

	// Returns the texture width
	int GetWidth() const { return m_TextureRect.GetWidth(); }
	// Returns the texture height
	int GetHeight() const { return m_TextureRect.GetHeight(); }
	// Returns the texture dimensions
	ivec2 GetDimensions() const { return m_TextureRect.GetDimensions(); }

private:
	// Paint a 3x3 box with optional middle
	void PaintBoxInternal(FCanvas* pCanvas, const FCanvasRect& Rect, const FColor32& Color, bool bMiddle) const;

public:
	// Brush type
	LType m_Type = TYPE_UNSCALED;
	// Texture
	FGpuTexture* m_pTexture = nullptr;
	// Texture coordinates
	FCanvasRect m_TextureRect;
	// Texture margin
	FCanvasMargin m_TextureMargin;
	// Offset
	ivec2 m_Offset;
	// Mul color
	FColor32 m_Color;
	// Vertical alignment
	FRectVerticalAlign m_VerticalAlignment;
	// Horizontal alignment
	FRectHorizontalAlign m_HorizontalAlignment;
};

// ----------------------------------------------------------------
// Class:		FStyle
// Description:	N/A
// ----------------------------------------------------------------
struct FStyle
{
	enum LSizeRule
	{
		SIZERULE_FILL,						// Fill entire space
		SIZERULE_AUTO,						// Use the widgets desired size
		SIZERULE_AUTO_VERTICAL,				// Use the widgets desired size for vertical size and fill horizontal space
		SIZERULE_AUTO_HORIZONTAL,			// Use the widgets desired size for horizontal size and fill vertical space
	};

	enum LAnimation
	{
		ANIMATION_FADE		= F_BIT(0),		// Fade in and out
		ANIMATION_WIDTH		= F_BIT(1),		// Alter width
		ANIMATION_HEIGHT	= F_BIT(2),		// Alter height
	};

	enum LTextStyle							// Generic flags that may or may not used for text content
	{
		TEXTSTYLE_ALIGN_CENTER	= F_BIT(0),
		TEXTSTYLE_ALIGN_RIGHT	= F_BIT(1),
		TEXTSTYLE_WORDWRAP		= F_BIT(2),
	};

	FStyle();
	~FStyle();

	// Load from property tree
	void Load(const FPropertyMapHashKey&);

	// Font to use
	FHashKey m_FontName;
	// Brush name hash
	FHashKey m_BrushName;
	// Shadow brush name hash
	FHashKey m_ShadowBrushName;
	// Text color
	FHashKey m_TextColor;
	// The empty space around a widget
	FCanvasMargin m_Margin;
	// The filled space between the margin and padding
	FCanvasMargin m_Border;
	// The inner space from the border to the child widgets
	FCanvasMargin m_Padding;
	// Vertical alignment
	FRectVerticalAlign m_VerticalAlignment;
	// Horizontal alignment
	FRectHorizontalAlign m_HorizontalAlignment;
	// Size rule
	LSizeRule m_SizeRule;
	// Text style
	FFlagField<LTextStyle> m_TextStyle;
	// Animation
	FFlagField<LAnimation> m_Animation;
	// Animation duration
	fp32 m_AnimDuration;
	// Fixed width. Only valid if > 0
	int m_FixedWidth;
	// Fixed height. Only valid if > 0
	int m_FixedHeight;
	// Min width
	int m_MinWidth;
	// Min height
	int m_MinHeight;
	// Max width
	int m_MaxWidth;
	// Max height
	int m_MaxHeight;
};

// ----------------------------------------------------------------
// Class:		FStyleSheet
// Description:	N/A
// ----------------------------------------------------------------
class FStyleSheet
{
public:
	using LBitmapLoader = FDelegate<bool(const FString&, FBitmap&)>;
	using LTypeFaceLoader = FDelegate<FSharedPtr<const FTypeFace>(const FString&)>;

	// Load from file
	bool Load(FGpuContext* pContext, const FString& Filename, LBitmapLoader pfnBitmapLoader, LTypeFaceLoader pfnTypeFaceLoader);
	// Paint a brush
	void PaintBrush(FCanvas* pCanvas, const FHashKey& NameHash, const FCanvasRect&, const FColor32& Color = F_COLOR_WHITE) const;
	// Paint a brush centered around the specified position
	void PaintBrush(FCanvas* pCanvas, const FHashKey& NameHash, const ivec2& Position, const FColor32& Color = F_COLOR_WHITE) const;
	// Find a image by name
	const FUIBrush& FindBrush(const FHashKey& NameHash) const;
	// Find a style by name
	const FStyle& FindStyle(const FHashKey& NameHash) const;

	// Returns a specific font
	FFont* GetFont(const FStyle& Style) const;
	// Return a color from the palette
	const FColor32& GetColor(const FHashKey& Name) const { return m_ColorPalette[Name]; }
	// Returns global style flags
	const FFlagField<FGlobalStyleFlags>& GetFlagField() const { return m_Flags; }

private:
	// Brush definitions
	FFlatMap<FHashKey, FUIBrush> m_Brushes;
	// All image definitions
	FFlatMap<FHashKey, FStyle> m_Styles;
	// Color palette
	FFlatMap<FHashKey, FColor32> m_ColorPalette;
	// Type faces
	FFlatMap<FHashKey, FSharedPtr<FFont> > m_Fonts;
	// Skin texture
	FUniquePtr<FGpuTexture> m_Texture;
	// Style flags
	FFlagField<FGlobalStyleFlags> m_Flags;
};
