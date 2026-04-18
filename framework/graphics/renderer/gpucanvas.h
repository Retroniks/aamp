// ----------------------------------------------------------------
// File: defaultcanvas.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/container/array.h>
#include <framework/base/math/vec2.h>
#include <framework/base/types/uniqueptr.h>
#include <framework/graphics/text/glyphcache.h>
#include <framework/graphics/text/textprocessor.h>
#include "canvas.h"

class FGpuBuffer;
class FGpuContext;
class FRenderContext;
struct FGpuShaderConstants_ConstantColor;

// ----------------------------------------------------------------
// Class:		FDefaultCanvas
// Description:	Default implementation
// ----------------------------------------------------------------
class FDefaultCanvas : public FCanvas
{
	enum LBatchType
	{
		BATCHTYPE_QUAD,
		BATCHTYPE_QUAD_TILED,
		BATCHTYPE_GLYPH,
		BATCHTYPE_LINE,
		BATCHTYPE_CUSTOM,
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
		int16  m_aPosition[2];	// 4 bytes
		uint16 m_aUV[2];		// 4 bytes
		uint16 m_aTexRect[4];	// 8 bytes — (minU, minV, maxU, maxV) texel-space, same for all 4 verts of a quad
	};

	struct LBatch
	{
		LBatch() : m_IndicesDeallocateCounter(0) { }

		FArray<uint16> m_Indices;
		LBatchType m_Type;
		FCanvasRect m_Viewport;
		FColor32 m_Color;
		int32 m_Layer;
		uint8 m_IndicesDeallocateCounter;

		union
		{
			struct
			{
				FGpuTexture* m_pTexture;
				FGpuBlendMode m_BlendMode;
			};

			const FGpuAttrib* m_pCustomAttrib;
		};
	};

	struct LConstantBuffer
	{
		FGpuShaderConstants_ConstantColor* m_pData;
	};

	typedef FArray<LConstantBuffer> LConstantBufferCache;

public:
	FDefaultCanvas(FGpuContext* pContext, int nMaxBatches);
	~FDefaultCanvas();

	void Render(FRenderContext*, int iPass, int BackPriority, int ForePriority);

	virtual void NewLayer(int Priority) override;

	virtual void PushColor(const FColor32&) override;
	virtual void PopColor() override;

	virtual void PushViewport(const FCanvasRect&) override;
	virtual void PopViewport() override;

	virtual ivec2 PaintText(const FCanvasRect& LayoutRect, const FString& Text, const FFont*, const FColor32& Color, int TextStyle = 0, FTextEditParams* = nullptr, FGpuBlendMode = F_GPU_BLENDMODE_ALPHABLEND) override;
	virtual void PaintLine(const ivec2& p0, const ivec2& p1, const FColor32& Color, FGpuBlendMode) override;
	virtual void PaintRect(const FCanvasRect& Rect, const FColor32&, FGpuBlendMode) override;
	virtual void PaintTextureTiled(const FCanvasRect& Rect, const FCanvasRect& RectUV, FGpuTexture*, const FColor32&, FGpuBlendMode) override;
	virtual void PaintTextureStretched(const FCanvasRect& Rect, const FCanvasRect& RectUV, FGpuTexture*, const FColor32&, FGpuBlendMode) override;
	virtual void PaintComplex(const FCanvasRect& Rect, const FCanvasRect& RectUV, const FGpuAttrib* pAttrib, const FColor32&) override;

	virtual FTextProcessor& GetTextProcessor() override { return m_TextProcessor; }

private:
	void AddLine(LBatch*, const ivec2& p0, const ivec2& p1, const FColor32& Color);
	void AddQuad(LBatch*, const ivec2& Min, const ivec2& Max, const ivec2& MinUV, const ivec2& MaxUV);

	void RenderBatch(FRenderContext*, int iPass, LBatch*, FGpuBuffer* pVB, FGpuBuffer* pVBTiled, int Priority);

	LBatch* AllocBatch(const FGpuAttrib*, const FColor32&);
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
	FArray<FColor32> m_ColorStack;
	FArray<FCanvasRect> m_ViewportStack;
	FArray<FTextProcessor::LTextGeometry> m_TextGeometry;
	FFixedArray<LBatch> m_Batches;
	LConstantBufferCache m_ConstantBufferCache;

	int m_nBatches;
	int m_CurrentLayer;
};
