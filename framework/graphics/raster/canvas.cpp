// ----------------------------------------------------------------
// File: canvas.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/gpu/gpu_texture.h>
//#include <framework/graphics/text/font.h> // TEMP!!!!!
#include "canvas.h"

// ----------------------------------------------------------------
// Function:	PaintInnerMargin
// Description: N/A
// ----------------------------------------------------------------
void FCanvas::PaintInnerMargin(const FCanvasRect& Rect, const FCanvasMargin& Margin, const FColor32& Color, FRenderBlendMode BlendMode)
{
	const ivec2& Min = Rect.GetTopLeftPosition();
	const ivec2& Max = Rect.GetBottomRightPosition();

	PaintRect(FCanvasRect(Min.x, Min.y, Min.x + Margin.m_Left, Max.y), Color, BlendMode);
	PaintRect(FCanvasRect(Max.x - Margin.m_Right, Min.y, Max.x, Max.y), Color, BlendMode);
	PaintRect(FCanvasRect(Min.x + Margin.m_Left, Min.y, Max.x - Margin.m_Right, Min.y + Margin.m_Top), Color, BlendMode);
	PaintRect(FCanvasRect(Min.x + Margin.m_Left, Max.y - Margin.m_Bottom, Max.x - Margin.m_Right, Max.y), Color, BlendMode);
}

// ----------------------------------------------------------------
// Function:	PaintTextureStretched
// Description: N/A
// ----------------------------------------------------------------
void FCanvas::PaintTextureStretched(const FCanvasRect& Rect, FGpuTexture* pTexture, const FColor32& Color, FRenderBlendMode BlendMode)
{
	FCanvasRect UvRect(0, 0, pTexture->GetWidth(), pTexture->GetHeight());
	PaintTextureStretched(Rect, UvRect, pTexture, Color, BlendMode);
}
