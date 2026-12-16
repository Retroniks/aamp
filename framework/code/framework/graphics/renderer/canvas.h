// ----------------------------------------------------------------
// File: canvas.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/container/array.h>
#include <framework/base/math/rect.h>
#include <framework/base/math/margin.h>
#include <framework/base/math/vec2.h>
#include <framework/base/types/color.h>
#include <framework/base/types/uniqueptr.h>
#include <framework/graphics/gpu/gpu_types.h>
#include <framework/graphics/text/glyphcache.h>
#include <framework/graphics/text/textprocessor.h>

class FFont;
class FString;
class FGpuGraphicsAttrib;
class FGpuBuffer;
class FGpuContext;
class FGpuTexture;
class FRenderContext;
struct FGpuShaderConstants_ConstantColor;
struct FTextEditParams;

using FCanvasRect = FRect<int>;
using FCanvasMargin = FMargin<int>;

// ----------------------------------------------------------------
// Class:		FCanvas
// Description:	Interface for drawing 2D elements
// ----------------------------------------------------------------
class FCanvas
{
	enum LBatchType
	{
		BATCHTYPE_QUAD,
		BATCHTYPE_QUAD_TILED,
		BATCHTYPE_GLYPH,
		BATCHTYPE_LINE,
		BATCHTYPE_CUSTOM
	};

	struct LVertex
	{
		int16 m_aPosition[2];
		union
		{
			uint16 m_aUV[2];
			uint32 m_Color;
		};
	};

	struct LVertexTiled
	{
		int16 m_aPosition[2];	// 4 bytes
		uint16 m_aUV[2];		// 4 bytes
		uint16 m_aTexRect[4];	// 8 bytes - (minU, minV, maxU, maxV)
	};

	struct LBatch
	{
		FArray<uint16> m_Indices;
		LBatchType m_Type;
		FCanvasRect m_Viewport;
		FColor128Linear m_Color;
		int32 m_Layer;

		union
		{
			struct
			{
				FGpuTexture* m_pTexture;
				FGpuBlendMode m_BlendMode;
			};

			const FGpuGraphicsAttrib* m_pCustomAttrib;
		};
	};

public:
	FCanvas(FGpuContext* pContext, int nMaxBatches, int GlyphCacheSize);
	~FCanvas();

	// Clear all cached glyphs (not allowed between paint and render)
	void ResetGlyphCache(int Size);
	// Render queued batches
	void Render(FRenderContext*, int iPass, int BasePriority);

	// Creating a new layer means that no previous draw calls will be reused
	void NewLayer();

	// Push color multiplied with the top of the stack
	void PushColor(const FColor32&);
	// Pops color
	void PopColor();

	// Push viewport intersected with the top of the stack
	void PushViewport(const FCanvasRect&);
	// Pop viewport
	void PopViewport();

	// Paints text in the input rectangle with the specified text style
	ivec2 PaintText(const FCanvasRect& LayoutRect, const FStringView& Text, const FFont*, const FColor32& Color, int TextStyle = 0, FTextEditParams* = nullptr, FGpuBlendMode = F_GPU_BLENDMODE_ALPHABLEND);
	// Paints a line between to points
	void PaintLine(const ivec2& p0, const ivec2& p1, const FColor32& Color, FGpuBlendMode = F_GPU_BLENDMODE_ALPHABLEND);
	// Paints a filled rectangle
	void PaintRect(const FCanvasRect& Rect, const FColor32&, FGpuBlendMode = F_GPU_BLENDMODE_ALPHABLEND);
	// Paints a non-filled rectangle
	void PaintInnerMargin(const FCanvasRect& Rect, const FCanvasMargin& Margin, const FColor32&, FGpuBlendMode = F_GPU_BLENDMODE_ALPHABLEND);
	// Paints a tiled texture with custom texture coordinates
	void PaintTextureTiled(const FCanvasRect& Rect, const FCanvasRect& RectUV, FGpuTexture*, const FColor32& = F_COLOR_WHITE, FGpuBlendMode = F_GPU_BLENDMODE_ALPHABLEND, int TileScale = 1);
	// Paints a stretched texture
	void PaintTextureStretched(const FCanvasRect& Rect, FGpuTexture*, const FColor32& = F_COLOR_WHITE, FGpuBlendMode = F_GPU_BLENDMODE_ALPHABLEND);
	// Paints a stretched texture with custom texture coordinates
	void PaintTextureStretched(const FCanvasRect& Rect, const FCanvasRect& RectUV, FGpuTexture*, const FColor32& = F_COLOR_WHITE, FGpuBlendMode = F_GPU_BLENDMODE_ALPHABLEND);
	// Paints a rectangle with custom attributes
	void PaintCustom(const FCanvasRect& Rect, const FCanvasRect& RectUV, const FGpuGraphicsAttrib* pAttrib, const FColor32& = F_COLOR_WHITE);

	// Returns text processor instance
	FTextProcessor& GetTextProcessor() { return m_TextProcessor; }

private:
	void AddLine(LBatch*, const ivec2& p0, const ivec2& p1, const FColor32& Color);
	void AddQuad(LBatch*, const ivec2& Min, const ivec2& Max, const ivec2& MinUV, const ivec2& MaxUV, int TileScale = 1);

	void RenderBatch(FRenderContext*, int iPass, LBatch*, FGpuBuffer* pVB, FGpuBuffer* pVBTiled, int Priority);

	LBatch* AllocBatch(const FGpuGraphicsAttrib*, const FColor32&);
	LBatch* AllocBatch(LBatchType, FGpuTexture*, const FColor32&, FGpuBlendMode);
	FGpuShaderConstants_ConstantColor* AllocConstantBuffer(FRenderContext* pRC, const vec4& Color);

	const FCanvasRect& GetViewport() const { return m_ViewportStack.GetLast(); }

private:
	FGlyphCache m_GlyphCache;
	FTextProcessor m_TextProcessor;
	FGpuContext* m_pContext;
	FUniquePtr<FGpuTexture> m_TextureWhite;

	FArray<LVertex> m_Vertices;
	FArray<LVertexTiled> m_VerticesTiled;
	FArray<FColor128Linear> m_ColorStack;
	FArray<FCanvasRect> m_ViewportStack;
	FArray<FTextProcessor::LTextGeometry> m_TextGeometry;
	FArray<FGpuShaderConstants_ConstantColor*> m_ConstantBufferCache;
	FFixedArray<LBatch> m_Batches;

	int m_nBatches;
	int m_CurrentLayer;
};
