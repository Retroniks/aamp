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
class FGpuTexture;
class FTextProcessor;
class FGpuAttrib;
struct FTextEditParams;

typedef FRect<int> FCanvasRect;
typedef FMargin<int> FCanvasMargin;

enum FCanvasSpace
{
	F_CANVAS_SPACE_SCREEN,	// Screen-space for pixel perfect rendering
};

enum FCanvasBaseLayer
{
	F_CANVAS_BASELAYER_BACK,	// Back
	F_CANVAS_BASELAYER_FORE,	// Fore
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
	virtual void PushBaseLayer(FCanvasBaseLayer) pure;
	// Pop layer
	virtual void PopBaseLayer() pure;
	// Creating a new layer means that no previous draw calls will be reused
	virtual void NewLayer() pure;

	// Push color multiplied with the top of the stack
	virtual void PushColor(const FColor32&) pure;
	// Pops color
	virtual void PopColor() pure;

	// Push viewport intersected with the top of the stack
	virtual void PushViewport(const FCanvasRect&) pure;
	// Pop viewport
	virtual void PopViewport() pure;

	// Paints text in the input rectangle with the specified text style
	virtual ivec2 PaintText(const FCanvasRect& LayoutRect, const FString& Text, const FFont*, const FColor32& Color, int TextStyle = 0, FTextEditParams* = nullptr, FGpuBlendMode = F_GPU_BLENDMODE_ALPHABLEND) pure;
	// Paints a line between to points
	virtual void PaintLine(const ivec2& p0, const ivec2& p1, const FColor32& Color, FGpuBlendMode = F_GPU_BLENDMODE_ALPHABLEND) pure;
	// Paints a filled rectangle
	virtual void PaintRect(const FCanvasRect& Rect, const FColor32&, FGpuBlendMode = F_GPU_BLENDMODE_ALPHABLEND) pure;
	// Paints a non-filled rectangle
	virtual void PaintInnerMargin(const FCanvasRect& Rect, const FCanvasMargin& Margin, const FColor32&, FGpuBlendMode = F_GPU_BLENDMODE_ALPHABLEND);
	// Paints a tiled texture with custom texture coordinates
	virtual void PaintTextureTiled(const FCanvasRect& Rect, const FCanvasRect& RectUV, FGpuTexture*, const FColor32& = F_COLOR_WHITE, FGpuBlendMode = F_GPU_BLENDMODE_ALPHABLEND) pure;
	// Paints a stretched texture
	virtual void PaintTextureStretched(const FCanvasRect& Rect, FGpuTexture*, const FColor32& = F_COLOR_WHITE, FGpuBlendMode = F_GPU_BLENDMODE_ALPHABLEND);
	// Paints a stretched texture with custom texture coordinates
	virtual void PaintTextureStretched(const FCanvasRect& Rect, const FCanvasRect& RectUV, FGpuTexture*, const FColor32& = F_COLOR_WHITE, FGpuBlendMode = F_GPU_BLENDMODE_ALPHABLEND) pure;
	// Paints a rectangle with custom attributes
	virtual void PaintComplex(const FCanvasRect& Rect, const FCanvasRect& RectUV, const FGpuAttrib* pAttrib, const FColor32& = F_COLOR_WHITE) pure;

	// Returns text processor instance
	virtual FTextProcessor& GetTextProcessor() pure;
};
