// ----------------------------------------------------------------
// File: defaultcanvas.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/container/array.h>
#include <framework/base/math/vec2.h>
#include <framework/graphics/raster/canvas.h>
#include <framework/graphics/text/glyphcache.h>
#include <framework/graphics/text/textprocessor.h>

class FGpuBuffer;
class FRenderContext;
struct FGpuProgramConstants_ConstantColor;

// ----------------------------------------------------------------
// Class:		FDefaultCanvas
// Description: Default GPU implementation
// ----------------------------------------------------------------
class FDefaultCanvas : public FCanvas
{
	enum LBatchType
	{
		BATCHTYPE_QUAD,
		BATCHTYPE_QUAD_TILED,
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

	struct LBatch
	{
		LBatch() : m_IndicesDeallocateCounter(0) { }

		FArrayPOD<uint16> m_Indices;
		LBatchType m_Type;
		FCanvasRect m_Viewport;
		FCanvasBaseLayer m_BaseLayer;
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
		FGpuProgramConstants_ConstantColor* m_pData;
		FGpuBuffer* m_pBuffer;
	};

	typedef FArrayPOD<LConstantBuffer> LConstantBufferCache;

public:
	FDefaultCanvas(int nMaxBatches);
	~FDefaultCanvas();

	void Render(FRenderContext*, int iPass, int BackPriority, int ForePriority);

	virtual void PushBaseLayer(FCanvasBaseLayer) override;
	virtual void PopBaseLayer() override;
	virtual void NewLayer() override;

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

	void RenderBatch(FRenderContext*, int iPass, LBatch*, FGpuBuffer* pVB, int Priority);

	LBatch* AllocBatch(const FGpuAttrib*, const FColor32&);
	LBatch* AllocBatch(LBatchType, FGpuTexture*, const FColor32&, FGpuBlendMode);
	FGpuBuffer* AllocConstantBuffer(FRenderContext* pRC, const vec4& Color);

	const FCanvasRect& GetViewport() const { return m_ViewportStack.GetLast(); }

private:
	FGlyphCache m_GlyphCache;
	FTextProcessor m_TextProcessor;
	FGpuTextureUniquePtr m_TextureWhite;

	FArrayPOD<LVertex> m_Vertices;
	FArrayPOD<FColor32> m_ColorStack;
	FArrayPOD<FCanvasRect> m_ViewportStack;
	FArrayPOD<FCanvasBaseLayer> m_BaseLayerStack;
	FArrayPOD<FTextProcessor::LTextGeometry> m_TextGeometry;
	FFixedArray<LBatch> m_Batches;
	LConstantBufferCache m_ConstantBufferCache;

	int m_nBatches;
	int m_CurrentLayer;
};
