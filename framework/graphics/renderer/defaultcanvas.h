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

class FRenderContext;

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

	struct F_ALIGN(16) LVertex
	{
		vec4 m_Vertex;
		vec4 m_Attrib;
	};

	struct LBatch
	{
		LBatchType m_Type;

		FCanvasRect m_Viewport;
		FCanvasLayer m_Layer;
		FColor32 m_Color;

		int32 m_Priority;
		int32 m_iFirstIndex;
		int32 m_iFirstVertex;
		int32 m_nIndices;
		int32 m_nVertices;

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

public:
	FDefaultCanvas();
	~FDefaultCanvas();

	void Render(FRenderContext*, int iPass, int BackPriority, int ForePriority);

	virtual void PushLayer(FCanvasLayer) override;
	virtual void PopLayer() override;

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

	int GetNextPriority() { return m_CurrentPriority++; }

private:
	void AddLine(LBatch*, const ivec2& p0, const ivec2& p1, const FColor32& Color);
	void AddQuad(LBatch*, const ivec2& Min, const ivec2& Max, const ivec2& MinUV, const ivec2& MaxUV);

	void RenderBatch(FRenderContext*, int iPass, LBatch*, int Priority);

	LBatch* CreateBatch(const FGpuAttrib*, const FColor32&);
	LBatch* CreateBatch(LBatchType, FGpuTexture*, const FColor32&, FGpuBlendMode);

	const FCanvasRect& GetViewport() const { return m_ViewportStack.GetLast(); }

private:
	FGlyphCache m_GlyphCache;
	FTextProcessor m_TextProcessor;
	FArray<LBatch> m_Batches;
	FArrayPOD<uint16> m_Indices;
	FArrayPOD<LVertex> m_Vertices;
	FArrayPOD<FColor32> m_ColorStack;
	FArrayPOD<FCanvasRect> m_ViewportStack;
	FArrayPOD<FCanvasLayer> m_LayerStack;
	FArrayPOD<FTextProcessor::LTextGeometry> m_TextGeometry;

	FGpuTextureUniquePtr m_TextureWhite;

	int m_CurrentPriority;
};
