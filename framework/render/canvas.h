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

enum FCanvasTextStyle
{
	FCANVAS_TEXTSTYLE_OUTLINE = F_BIT(0),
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

	virtual void PushClipRect(const ivec2& MinClip, const ivec2& MaxClip) pure;
	virtual void PopClipRect() pure;

	virtual void PaintText(FFont*, const ivec2& Position, const FColor32& Color, const FString& Text, int Size, int TextStyle = 0, ERenderDriverBlendMode = F_RENDER_BLENDMODE_ALPHABLEND) pure;
	virtual void PaintLine(const ivec2& p0, const ivec2& p1, const FColor32& Color, ERenderDriverBlendMode = F_RENDER_BLENDMODE_ALPHABLEND) pure;
	virtual void PaintRect(const FCanvasRect& Rect, const FColor32&, ERenderDriverBlendMode = F_RENDER_BLENDMODE_ALPHABLEND) pure;
	virtual void PaintTexture(const FCanvasRect& Rect, FTexture*, const FColor32& = F_COLOR_WHITE, ERenderDriverBlendMode = F_RENDER_BLENDMODE_ALPHABLEND) pure;
	virtual void PaintTexture(const FCanvasRect& Rect, const FCanvasRect& RectUV, FTexture*, const FColor32& = F_COLOR_WHITE, ERenderDriverBlendMode = F_RENDER_BLENDMODE_ALPHABLEND) pure;

	// Overloaded with smart pointers
	void PaintTexture(const FCanvasRect& Rect, const FTextureSP&, const FColor32& = F_COLOR_WHITE, ERenderDriverBlendMode = F_RENDER_BLENDMODE_ALPHABLEND);
	void PaintTexture(const FCanvasRect& Rect, const FCanvasRect& RectUV, const FTextureSP&, const FColor32& = F_COLOR_WHITE, ERenderDriverBlendMode = F_RENDER_BLENDMODE_ALPHABLEND);

	int MeasureText(FFont*, int FontSize, const FString&);
	int MeasureText(FFont*, int FontSize, const FString&, int iBegin, int iEnd);
};
