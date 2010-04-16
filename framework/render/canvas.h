// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: canvas.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_CANVAS
#define FRAMEWORK_CANVAS

#include <framework/math/rect.h>
#include <framework/render/color.h>
#include <framework/render/texture.h>
#include <framework/render/renderdevice.h>

class FFont;
class FString;

typedef TRect<int> CCanvasRect;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FCanvas
// Description: Interface for drawing 2D elements
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FCanvas
{
public:
	virtual ~FCanvas() { }

	virtual void SetTranslation(const ivec2 &Translation) pure;

	virtual void PushScissor(const ivec2 &MinClip, const ivec2 &MaxClip) pure;
	virtual void PopScissor() pure;

	virtual void DrawText(FFont *, const ivec2 &Position, const FColor &Color, const FString &Text, int Size = 16, ERenderDeviceBlendMode = RD_BLENDMODE_ALPHABLEND) pure;
	virtual void DrawLine(const ivec2 &p0, const ivec2 &p1, const FColor &Color, ERenderDeviceBlendMode = RD_BLENDMODE_ALPHABLEND) pure;
	virtual void DrawRect(const CCanvasRect &Rect, const FColor &, ERenderDeviceBlendMode = RD_BLENDMODE_ALPHABLEND) pure;
	virtual void DrawTexture(const CCanvasRect &Rect, const CTextureSP &, const FColor & = COLOR_WHITE, ERenderDeviceBlendMode = RD_BLENDMODE_REPLACE) pure;
	virtual void DrawTexture(const CCanvasRect &Rect, const CCanvasRect &UvRect, const CTextureSP &, const FColor & = COLOR_WHITE, ERenderDeviceBlendMode = RD_BLENDMODE_REPLACE) pure;

	int MeasureText(FFont *, int FontSize, const FString &);
	int MeasureText(FFont *, int FontSize, const FString &, int iBegin, int iEnd);
};

#endif
