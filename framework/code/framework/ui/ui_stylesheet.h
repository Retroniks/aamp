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
#include <framework/base/container/hashmap.h>
#include <framework/base/container/propertykey.h>
#include <framework/base/container/propertymap.h>
#include <framework/base/time/time.h>
#include <framework/graphics/text/font.h>
#include <framework/graphics/renderer/canvas.h>
#include <framework/graphics/gpu/gpu_texture.h>

class FGpuContext;
class FTextProcessor;

// Global style flags
enum FGlobalStyleFlags
{
	F_UI_STYLEFLAG_ANIMATE		= F_BIT(0), // Animations is allowed
	F_UI_STYLEFLAG_DROPSHADOW	= F_BIT(1), // Styles paint their text with a drop shadow unless they turn it off
};

extern const FHashKey F_UI_COLOR_SELECTION;
extern const FHashKey F_UI_COLOR_SELECTION_INACTIVE;
extern const FHashKey F_UI_COLOR_DROPTARGET_VALID;
extern const FHashKey F_UI_COLOR_DROPTARGET_INVALID;
extern const FHashKey F_UI_COLOR_TEXT_DISABLED;

// ----------------------------------------------------------------
// Class:		FStyleBrush
// Description:	N/A
// ----------------------------------------------------------------
class FStyleBrush
{
public:
	enum LType
	{
		TYPE_STAMP,			// Single copy at the bitmap size, placed in the input rectangle by the alignment
		TYPE_TILE,			// Tile the entire texture inside of the input rectangle
		TYPE_SLICE,			// 9-slice scaling: corners are fixed, sides and middle stretch based on the bitmap border
		TYPE_FRAME,			// 9-slice scaling: corners and sides only, middle is not painted
		TYPE_OUTER_FRAME,	// 9-slice frame outside the input rectangle where the sides tile and the middle is empty. Used for drop shadows
		TYPE_STRETCH,		// Stretch the entire texture to fill the input rectangle, ignores the bitmap border
		TYPE_COMPOUND,		// Paints other brushes in order. Has no image itself and the child brushes cannot be compound
		TYPE_EMPTY,			// Paints nothing, only makes sense in inheritance/join
	};

	// Load
	void Load(const FPropertyMapHashKey&, int DisplayScale);
	// Paint brush
	void Paint(FCanvas* pCanvas, const FCanvasRect& Rect, const FColor32& Color = F_COLOR_WHITE) const;
	// Paint brush centered around the specified position
	void PaintCentered(FCanvas* pCanvas, const ivec2& Position, const FColor32& Color = F_COLOR_WHITE) const;

	// Returns the texture width
	int GetWidth() const { return m_TextureRect.GetWidth() * m_DisplayScale; }
	// Returns the texture height
	int GetHeight() const { return m_TextureRect.GetHeight() * m_DisplayScale; }
	// Returns the texture dimensions
	ivec2 GetDimensions() const { return m_TextureRect.GetDimensions() * m_DisplayScale; }

private:
	// Paint as TYPE_STAMP
	void PaintStamp(FCanvas* pCanvas, const FCanvasRect& Rect, const FColor32& Color) const;
	// Paint as TYPE_TILE
	void PaintTile(FCanvas* pCanvas, const FCanvasRect& Rect, const FColor32& Color) const;
	// Paint as TYPE_SLICE
	void PaintSlice(FCanvas* pCanvas, const FCanvasRect& Rect, const FColor32& Color) const;
	// Paint as TYPE_FRAME
	void PaintFrame(FCanvas* pCanvas, const FCanvasRect& Rect, const FColor32& Color) const;
	// Paint a 9-slice with optional middle
	void PaintSliceInternal(FCanvas* pCanvas, const FCanvasRect& Rect, const FColor32& Color, bool bMiddle) const;
	// Paint as TYPE_OUTER_FRAME
	void PaintOuterFrame(FCanvas* pCanvas, const FCanvasRect& Rect, const FColor32& Color) const;
	// Paint as TYPE_STRETCH
	void PaintStretch(FCanvas* pCanvas, const FCanvasRect& Rect, const FColor32& Color) const;

public:
	// Brush type
	LType m_Type = TYPE_STAMP;
	// Texture
	FGpuTexture* m_pTexture = nullptr;
	// Texture coordinates
	FCanvasRect m_TextureRect;
	// Thickness of the 9-slice sides in display pixels
	FCanvasMargin m_BitmapBorder;
	// Thickness of the 9-slice sides in source pixels
	FCanvasMargin m_SourceBitmapBorder;
	// Offset
	ivec2 m_Offset;
	// Mul color
	FColor32 m_Color;
	// Vertical alignment
	FRectVerticalAlign m_VerticalAlignment;
	// Horizontal alignment
	FRectHorizontalAlign m_HorizontalAlignment;
	// True if brush size should use integer display scale
	bool m_bDisplayScale = true;
	// Integer display scale for brush dimensions
	int m_DisplayScale = 1;
	// Brushes to paint in order for TYPE_COMPOUND
	FArray<const FStyleBrush*> m_Children;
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
		TEXTSTYLE_DROPSHADOW	= F_BIT(3),
		TEXTSTYLE_OUTLINE		= F_BIT(4),
	};

	FStyle();
	~FStyle();

	// Load from property tree
	void Load(const FPropertyMapHashKey&, int DisplayScale);
	// Returns the FTextStyle flags the style adds to the layout flags of the widget
	int GetTextStyle() const { return (m_TextStyle.IsSet(TEXTSTYLE_DROPSHADOW) ? F_TEXTSTYLE_DROPSHADOW : 0) | (m_TextStyle.IsSet(TEXTSTYLE_OUTLINE) ? F_TEXTSTYLE_OUTLINE : 0); }
	// Returns true if the style has a brush
	bool HasBrush() const { return m_BrushName.IsValidKey(); }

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
	// The space between the widget bounds and padding
	FCanvasMargin m_Border;
	// The inner space between the border and content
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
	FDuration m_AnimDuration;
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

	FStyleSheet();
	~FStyleSheet() = default;

	// Load from file
	bool Load(FGpuContext* pContext, const FString& Filename, LBitmapLoader pfnBitmapLoader, LTypeFaceLoader pfnTypeFaceLoader, int DisplayScale = 1);

	// Paint a brush
	void PaintBrush(FCanvas* pCanvas, const FHashKey& NameHash, const FCanvasRect&, const FColor32& Color = F_COLOR_WHITE) const;
	// Paint a brush centered around the specified position
	void PaintBrush(FCanvas* pCanvas, const FHashKey& NameHash, const ivec2& Position, const FColor32& Color = F_COLOR_WHITE) const;

	// Find a image by name
	const FStyleBrush& FindBrush(const FHashKey& NameHash) const;
	// Find a style by name
	const FStyle& FindStyle(const FHashKey& NameHash) const;

	// Returns optional widget properties for a named style
	const FPropertyMapHashKey& GetWidgetProperties(const FHashKey& StyleName) const { return m_WidgetProperties.GetMap(StyleName); }
	// Returns a specific font
	FFont* GetFont(const FStyle& Style) const;
	// Return a color from the palette
	const FColor32& GetColor(const FHashKey& Name) const { return m_ColorPalette[Name]; }
	// Returns global style flags
	const FFlagField<FGlobalStyleFlags>& GetFlagField() const { return m_Flags; }
	// Returns a value that is unique for every construction and load, never 0
	uint32 GetGeneration() const { return m_Generation; }

private:
	// Brush definitions
	FHashMap<FHashKey, FStyleBrush> m_Brushes;
	// All image definitions
	FFlatMap<FHashKey, FStyle> m_Styles;
	// Contains only non-empty widget style properties
	FPropertyMapHashKey m_WidgetProperties;
	// Style returned for a missing name, with the defaults of the global style flags
	FStyle m_DefaultStyle;
	// Color palette
	FFlatMap<FHashKey, FColor32> m_ColorPalette;
	// Type faces
	FFlatMap<FHashKey, FSharedPtr<FFont> > m_Fonts;
	// Skin texture
	FUniquePtr<FGpuTexture> m_Texture;
	// Style flags
	FFlagField<FGlobalStyleFlags> m_Flags;
	// Lets caches detect styles from another sheet or an earlier load, which a pointer cannot
	uint32 m_Generation;

#ifdef F_ENABLE_STRINGHASH_DEBUG
	// Brush names already warned about, since lookups repeat every frame
	mutable FArray<FHashKey> m_WarnedMissingBrushes;
#endif

	// Generation of the next construction or load
	static uint32 ms_NextGeneration;
};
