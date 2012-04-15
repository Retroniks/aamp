// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: canvas.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/base/math/rect.h>
#include <framework/render/color.h>
#include <framework/render/renderdrv.h>

class FFont;
class FString;

typedef FRect<int> FCanvasRect;

enum FCanvasSpace
{
	F_CANVAS_SPACE_SCREEN,				// Screen-space for pixel perfect rendering
};

enum FCanvasTextStyle
{
	F_CANVAS_TEXTSTYLE_ALIGN_H_RIGHT	= F_BIT(0),
	F_CANVAS_TEXTSTYLE_ALIGN_H_CENTER	= F_BIT(1),
	F_CANVAS_TEXTSTYLE_ALIGN_V_BOTTOM	= F_BIT(2),
	F_CANVAS_TEXTSTYLE_ALIGN_V_CENTER	= F_BIT(3),
	F_CANVAS_TEXTSTYLE_WORDWRAP			= F_BIT(4),
	F_CANVAS_TEXTSTYLE_OUTLINE			= F_BIT(5),
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FCanvas
// Description: Interface for drawing 2D elements
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FCanvas
{
public:
	virtual ~FCanvas() { }

	virtual void SetTranslation(const ivec2& Translation) pure;

//	virtual void PushClipRect(const FCanvasRect& Rect) pure;
	virtual void PushClipRect(const ivec2& MinClip, const ivec2& MaxClip) pure;
	virtual void PopClipRect() pure;

	virtual void PushViewport(const FCanvasRect&) pure;
	virtual void PopViewport() pure;

	virtual void PaintText(FFont*, const ivec2& Position, const FColor32& Color, const FString& Text, int Size, int TextStyle = 0, FRenderDriverBlendMode = F_RENDER_BLENDMODE_ALPHABLEND) pure;
	virtual ivec2 PaintText(FFont*, const FCanvasRect& Rect, const FColor32& Color, const FString& Text, int Size, int TextStyle, FRenderDriverBlendMode = F_RENDER_BLENDMODE_ALPHABLEND) pure;
	virtual void PaintLine(const ivec2& p0, const ivec2& p1, const FColor32& Color, FRenderDriverBlendMode = F_RENDER_BLENDMODE_ALPHABLEND) pure;
	virtual void PaintRect(const FCanvasRect& Rect, const FColor32&, FRenderDriverBlendMode = F_RENDER_BLENDMODE_ALPHABLEND) pure;
	virtual void PaintTexture(const FCanvasRect& Rect, FTexture*, const FColor32& = F_COLOR_WHITE, FRenderDriverBlendMode = F_RENDER_BLENDMODE_ALPHABLEND) pure;
	virtual void PaintTexture(const FCanvasRect& Rect, const FCanvasRect& RectUV, FTexture*, const FColor32& = F_COLOR_WHITE, FRenderDriverBlendMode = F_RENDER_BLENDMODE_ALPHABLEND) pure;

	int MeasureText(FFont*, int FontSize, const FString&) const; // REMOVE
	int MeasureText(FFont*, int FontSize, const FString&, int iBegin, int iEnd) const; // REMOVE
};
