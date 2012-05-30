// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: canvas.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/base/math/rect.h>
#include <framework/graphics/util/color.h>
#include <framework/graphics/text/textprocessor.h>
#include <framework/graphics/render/renderdrv.h> // TODO: Remove this dependency

class FFont;
class FString;
class FTexture;

typedef FRect<int> FCanvasRect;
typedef FMargin<int> FCanvasMargin;

enum FCanvasSpace
{
	F_CANVAS_SPACE_SCREEN, // Screen-space for pixel perfect rendering
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FCanvasTextEditParams
// Description: Optional parameters for text rendering
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
struct FCanvasTextEditParams
{
	// If true the typical blinking cursor will be painted at m_CursorPosition
	bool m_bPaintCursor;
	// If true the selected range of characters will be highlighted
	bool m_bPaintSelection;
	// Cursor position
	int32 m_CursorPosition;
	// Selection from this position to cursor
	int32 m_SelectionStart;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FCanvas
// Description: Interface for drawing 2D elements
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FCanvas
{
public:
	virtual ~FCanvas() { }

	// Set the root viewport
	virtual void SetViewport(const FCanvasRect&) pure;
	// Pushes a viewport intersected with the previous on the stack
	virtual void PushViewport(const FCanvasRect&) pure;
	// Pops a viewport from the stack
	virtual void PopViewport() pure;

	// Paints text in the input rectangle with the specified text style
	virtual ivec2 PaintText(const FCanvasRect& LayoutRect, const FString& Text, FFont*, int FontSize, const FColor32& Color, int TextStyle = 0, FCanvasTextEditParams* = 0x0, FRenderDriverBlendMode = F_RENDER_BLENDMODE_ALPHABLEND) pure;
	// Paints a line between to points
	virtual void PaintLine(const ivec2& p0, const ivec2& p1, const FColor32& Color, FRenderDriverBlendMode = F_RENDER_BLENDMODE_ALPHABLEND) pure;
	// Paints a filled rectangle
	virtual void PaintRect(const FCanvasRect& Rect, const FColor32&, FRenderDriverBlendMode = F_RENDER_BLENDMODE_ALPHABLEND) pure;
	// Paints a non-filled rectangle
	virtual void PaintFrame(const FCanvasRect& Rect, const FColor32&, FRenderDriverBlendMode = F_RENDER_BLENDMODE_ALPHABLEND);
	// Paints a texture
	virtual void PaintTexture(const FCanvasRect& Rect, FTexture*, const FColor32& = F_COLOR_WHITE, FRenderDriverBlendMode = F_RENDER_BLENDMODE_ALPHABLEND) pure;
	// Paints a texture with custom texture coordinates
	virtual void PaintTexture(const FCanvasRect& Rect, const FCanvasRect& RectUV, FTexture*, const FColor32& = F_COLOR_WHITE, FRenderDriverBlendMode = F_RENDER_BLENDMODE_ALPHABLEND) pure;

	int MeasureText(FFont*, int FontSize, const FString&) const; // REMOVE
	int MeasureText(FFont*, int FontSize, const FString&, int iBegin, int iEnd) const; // REMOVE
};
