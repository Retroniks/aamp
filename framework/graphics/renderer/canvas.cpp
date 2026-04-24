// ----------------------------------------------------------------
// File: canvas.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/graphics/gpu/gpu_texture.h>
#include "canvas.h"

// ----------------------------------------------------------------
// Function:	PaintInnerMargin
// Description:	N/A
// ----------------------------------------------------------------
void FCanvas::PaintInnerMargin(const FCanvasRect& Rect, const FCanvasMargin& Margin, const FColor32& Color, FGpuBlendMode BlendMode)
{
	const ivec2& Min = Rect.GetTopLeftPosition();
	const ivec2& Max = Rect.GetBottomRightPosition();

	PaintRect(FCanvasRect(Min.x, Min.y, Min.x + Margin.GetLeft(), Max.y), Color, BlendMode);
	PaintRect(FCanvasRect(Max.x - Margin.GetRight(), Min.y, Max.x, Max.y), Color, BlendMode);
	PaintRect(FCanvasRect(Min.x + Margin.GetLeft(), Min.y, Max.x - Margin.GetRight(), Min.y + Margin.GetTop()), Color, BlendMode);
	PaintRect(FCanvasRect(Min.x + Margin.GetLeft(), Max.y - Margin.GetBottom(), Max.x - Margin.GetRight(), Max.y), Color, BlendMode);
}

// ----------------------------------------------------------------
// Function:	PaintTextureStretched
// Description:	N/A
// ----------------------------------------------------------------
void FCanvas::PaintTextureStretched(const FCanvasRect& Rect, FGpuTexture* pTexture, const FColor32& Color, FGpuBlendMode BlendMode)
{
	const FCanvasRect UvRect(0, 0, pTexture->GetWidth(), pTexture->GetHeight());
	PaintTextureStretched(Rect, UvRect, pTexture, Color, BlendMode);
}
