// ----------------------------------------------------------------
// File: canvas.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/math/rect.h>
#include <framework/base/math/margin.h>
#include <framework/graphics/util/color.h>
#include <framework/gpu/gpu_types.h>

class FFont;
class FColor;
class FString;
class FTexture;
class FTextProcessor;
class FRenderAttrib;
struct FTextEditParams;

typedef FRect<int> FCanvasRect;
typedef FMargin<int> FCanvasMargin;

enum FCanvasSpace
{
	F_CANVAS_SPACE_SCREEN,	// Screen-space for pixel perfect rendering
};

enum FCanvasLayer
{
	F_CANVAS_LAYER_BACK,	// Back
	F_CANVAS_LAYER_FORE,	// Fore
};

// ----------------------------------------------------------------
// Class:		FCanvas
// Description: Interface for drawing 2D elements
// ----------------------------------------------------------------
class FCanvas
{
public:
	virtual ~FCanvas() { }

	// Push layer
	virtual void PushLayer(FCanvasLayer) pure;
	// Pop layer
	virtual void PopLayer() pure;

	// Push color multiplied with the top of the stack
	virtual void PushColor(const FColor32&) pure;
	// Pops color
	virtual void PopColor() pure;

	// Push viewport intersected with the top of the stack
	virtual void PushViewport(const FCanvasRect&) pure;
	// Pop viewport
	virtual void PopViewport() pure;

	// Paints text in the input rectangle with the specified text style
	virtual ivec2 PaintText(const FCanvasRect& LayoutRect, const FString& Text, const FFont*, const FColor32& Color, int TextStyle = 0, FTextEditParams* = nullptr, FRenderBlendMode = F_RENDER_BLENDMODE_ALPHABLEND) pure;
	// Paints a line between to points
	virtual void PaintLine(const ivec2& p0, const ivec2& p1, const FColor32& Color, FRenderBlendMode = F_RENDER_BLENDMODE_ALPHABLEND) pure;
	// Paints a filled rectangle
	virtual void PaintRect(const FCanvasRect& Rect, const FColor32&, FRenderBlendMode = F_RENDER_BLENDMODE_ALPHABLEND) pure;
	// Paints a non-filled rectangle
	virtual void PaintInnerMargin(const FCanvasRect& Rect, const FCanvasMargin& Margin, const FColor32&, FRenderBlendMode = F_RENDER_BLENDMODE_ALPHABLEND);
	// Paints a tiled texture with custom texture coordinates
	virtual void PaintTextureTiled(const FCanvasRect& Rect, const FCanvasRect& RectUV, FTexture*, const FColor32& = F_COLOR_WHITE, FRenderBlendMode = F_RENDER_BLENDMODE_ALPHABLEND) pure;
	// Paints a streched texture
	virtual void PaintTextureStretched(const FCanvasRect& Rect, FTexture*, const FColor32& = F_COLOR_WHITE, FRenderBlendMode = F_RENDER_BLENDMODE_ALPHABLEND);
	// Paints a streched texture with custom texture coordinates
	virtual void PaintTextureStretched(const FCanvasRect& Rect, const FCanvasRect& RectUV, FTexture*, const FColor32& = F_COLOR_WHITE, FRenderBlendMode = F_RENDER_BLENDMODE_ALPHABLEND) pure;
	// Paints a rectangle with custom attributes
	virtual void PaintComplex(const FCanvasRect& Rect, const FCanvasRect& RectUV, const FRenderAttrib* pAttrib) pure;

	// Returns text processor instance
	virtual FTextProcessor& GetTextProcessor() pure;
};
