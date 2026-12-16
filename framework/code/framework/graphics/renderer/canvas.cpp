// ----------------------------------------------------------------
// File: gpucanvas.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/cpu/numericlimits.h>
#include <framework/base/debug/profile.h>
#include <framework/graphics/gpu/gpu_context.h>
#include <framework/graphics/gpu/gpu_geometry.h>
#include <framework/graphics/gpu/gpu_attribute.h>
#include <framework/graphics/gpu/gpu_texture.h>
#include <framework/graphics/text/font.h>
#include "commonshaderconstants.h"
#include "rendercontext.h"
#include "canvas.h"

// ----------------------------------------------------------------
// Function:	FCanvas
// Description:	N/A
// ----------------------------------------------------------------
FCanvas::FCanvas(FGpuContext* pContext, int nMaxBatches, int GlyphCacheSize)
{
	m_pContext = pContext;
	m_CurrentLayer = 0;
	m_nBatches = 0;
	m_Batches.SetNum(nMaxBatches);

	// Create glyph cache
	if (GlyphCacheSize > 0)
		m_GlyphCache.Create(pContext, GlyphCacheSize, GlyphCacheSize);

	m_TextProcessor.Initialize(&m_GlyphCache);

	// Create white texture
	{
		const uint32 Pixel = 0xFFFFFFFF;
		const uint32 pData[4] = { Pixel, Pixel, Pixel, Pixel };

		FGpuTextureDesc Desc;
		Desc.m_Width = 2;
		Desc.m_Height = 2;
		Desc.m_Format = F_GPU_TEXTURE_FORMAT_RGBA8;
		Desc.m_aData[0] = pData;
		m_TextureWhite.Reset(pContext->CreateTexture(Desc));
	}
}

// ----------------------------------------------------------------
// Function:	~FCanvas
// Description:	N/A
// ----------------------------------------------------------------
FCanvas::~FCanvas()
{
}

// ----------------------------------------------------------------
// Function:	NewLayer
// Description:	N/A
// ----------------------------------------------------------------
void FCanvas::NewLayer()
{
	++m_CurrentLayer;
}

// ----------------------------------------------------------------
// Function:	PushColor
// Description:	N/A
// ----------------------------------------------------------------
void FCanvas::PushColor(const FColor32& Color)
{
	m_ColorStack.PushBack(FColorTransfer::ToLinear(Color));

	const int nColors = m_ColorStack.GetNum();
	if (nColors > 1)
		m_ColorStack[nColors - 1] *= m_ColorStack[nColors - 2];
}

// ----------------------------------------------------------------
// Function:	PopColor
// Description:	N/A
// ----------------------------------------------------------------
void FCanvas::PopColor()
{
	F_ASSERT(m_ColorStack.GetNum() > 0);
	m_ColorStack.PopBack();
}

// ----------------------------------------------------------------
// Function:	PushViewport
// Description:	N/A
// ----------------------------------------------------------------
void FCanvas::PushViewport(const FCanvasRect& Rect)
{
	FCanvasRect RectCopy = Rect;

	// Intersect with any previous viewport
	if (m_ViewportStack.IsNonEmpty())
	{
		const FCanvasRect& PreviousViewport = GetViewport();
		RectCopy.Intersect(PreviousViewport);
	}

	m_ViewportStack.PushBack(RectCopy);
}

// ----------------------------------------------------------------
// Function:	PopViewport
// Description:	N/A
// ----------------------------------------------------------------
void FCanvas::PopViewport()
{
	m_ViewportStack.PopBack();
}

// ----------------------------------------------------------------
// Function:	PaintText
// Description:	N/A
// ----------------------------------------------------------------
ivec2 FCanvas::PaintText(const FCanvasRect& LayoutRect, const FStringView& Text, const FFont* pFont, const FColor32& Color, int TextStyle, FTextEditParams* pTextEditParams, FGpuBlendMode BlendMode)
{
	const ivec2 Measure = m_TextProcessor.BuildGeometry(LayoutRect, Text, pFont, TextStyle, m_TextGeometry, pTextEditParams);
	const int nTextGeometry = m_TextGeometry.GetNum();

	if (nTextGeometry > 0)
	{
		if (TextStyle & F_TEXTSTYLE_DROPSHADOW)
		{
			// Shadow keeps the alpha of the text so faded text fades its shadow too
			LBatch* pShadowBatch = AllocBatch(BATCHTYPE_GLYPH, nullptr, FColor32(F_COLOR_BLACK, Color.GetAlphaI8()), BlendMode);
			if (pShadowBatch)
			{
				const ivec2 ShadowOffset(1, 1);
				for (int i = 0; i < nTextGeometry; i++)
				{
					const FTextProcessor::LTextGeometry& TextGeometry = m_TextGeometry[i];
					if (TextGeometry.m_Type == FTextProcessor::GEOMETRY_GLYPH)
						AddQuad(pShadowBatch, ivec2(TextGeometry.m_Min) + ShadowOffset, ivec2(TextGeometry.m_Max) + ShadowOffset, ivec2(TextGeometry.m_MinUV), ivec2(TextGeometry.m_MaxUV));
				}
			}
		}

		if (TextStyle & F_TEXTSTYLE_OUTLINE)
		{
			// Outline keeps the alpha of the text so faded text fades its outline too
			LBatch* pOutlineBatch = AllocBatch(BATCHTYPE_GLYPH, nullptr, FColor32(F_COLOR_BLACK, Color.GetAlphaI8()), BlendMode);
			if (pOutlineBatch)
			{
				for (int i = 0; i < nTextGeometry; i++)
				{
					const FTextProcessor::LTextGeometry& TextGeometry = m_TextGeometry[i];
					if (TextGeometry.m_Type != FTextProcessor::GEOMETRY_GLYPH)
						continue;

					// Copies on the 8 surrounding pixels
					for (int OffsetY = -1; OffsetY <= 1; OffsetY++)
					{
						for (int OffsetX = -1; OffsetX <= 1; OffsetX++)
						{
							const ivec2 Offset(OffsetX, OffsetY);
							if (Offset != ivec2(0, 0))
								AddQuad(pOutlineBatch, ivec2(TextGeometry.m_Min) + Offset, ivec2(TextGeometry.m_Max) + Offset, ivec2(TextGeometry.m_MinUV), ivec2(TextGeometry.m_MaxUV));
						}
					}
				}
			}
		}

		LBatch* pBatch = AllocBatch(BATCHTYPE_GLYPH, nullptr, Color, BlendMode);
		if (pBatch)
		{
			for (int i = 0; i < nTextGeometry; i++)
			{
				const FTextProcessor::LTextGeometry& TextGeometry = m_TextGeometry[i];
				if (TextGeometry.m_Type == FTextProcessor::GEOMETRY_GLYPH)
					AddQuad(pBatch, ivec2(TextGeometry.m_Min), ivec2(TextGeometry.m_Max), ivec2(TextGeometry.m_MinUV), ivec2(TextGeometry.m_MaxUV));
			}

			if (pTextEditParams)
			{
				for (int i = 0; i < nTextGeometry; i++)
				{
					const FTextProcessor::LTextGeometry& TextGeometry = m_TextGeometry[i];
					if (TextGeometry.m_Type == FTextProcessor::GEOMETRY_CARET)
						PaintRect(FCanvasRect::PositionConstruct(ivec2(TextGeometry.m_Min), ivec2(TextGeometry.m_Max)), Color, BlendMode);
					else if (TextGeometry.m_Type == FTextProcessor::GEOMETRY_SELECTION)
						PaintRect(FCanvasRect::PositionConstruct(ivec2(TextGeometry.m_Min), ivec2(TextGeometry.m_Max)), pTextEditParams->m_SelectionColor, BlendMode);
				}
			}
		}
	}

	return Measure;
}

// ----------------------------------------------------------------
// Function:	PaintLine
// Description:	N/A
// ----------------------------------------------------------------
void FCanvas::PaintLine(const ivec2& p0, const ivec2& p1, const FColor32& Color, FGpuBlendMode BlendMode)
{
	LBatch* pBatch = AllocBatch(BATCHTYPE_LINE, nullptr, F_COLOR_WHITE, BlendMode);
	if (pBatch)
		AddLine(pBatch, p0, p1, Color);
}

// ----------------------------------------------------------------
// Function:	PaintRect
// Description:	N/A
// ----------------------------------------------------------------
void FCanvas::PaintRect(const FCanvasRect& Rect, const FColor32& Color, FGpuBlendMode BlendMode)
{
	FCanvas::PaintTextureStretched(Rect, m_TextureWhite.GetPtr(), Color, BlendMode);
}

// ----------------------------------------------------------------
// Function:	PaintTextureTiled
// Description:	N/A
// ----------------------------------------------------------------
void FCanvas::PaintTextureTiled(const FCanvasRect& Rect, const FCanvasRect& RectUV, FGpuTexture* pTexture, const FColor32& Color, FGpuBlendMode BlendMode, int TileScale)
{
	LBatch* pBatch = AllocBatch(BATCHTYPE_QUAD_TILED, pTexture, Color, BlendMode);
	if (pBatch)
		AddQuad(pBatch, Rect.GetTopLeftPosition(), Rect.GetBottomRightPosition(), RectUV.GetTopLeftPosition(), RectUV.GetBottomRightPosition(), TileScale);
}

// ----------------------------------------------------------------
// Function:	PaintTextureStretched
// Description:	N/A
// ----------------------------------------------------------------
void FCanvas::PaintTextureStretched(const FCanvasRect& Rect, const FCanvasRect& RectUV, FGpuTexture* pTexture, const FColor32& Color, FGpuBlendMode BlendMode)
{
	LBatch* pBatch = AllocBatch(BATCHTYPE_QUAD, pTexture, Color, BlendMode);
	if (pBatch)
		AddQuad(pBatch, Rect.GetTopLeftPosition(), Rect.GetBottomRightPosition(), RectUV.GetTopLeftPosition(), RectUV.GetBottomRightPosition());
}

// ----------------------------------------------------------------
// Function:	PaintCustom
// Description:	N/A
// ----------------------------------------------------------------
void FCanvas::PaintCustom(const FCanvasRect& Rect, const FCanvasRect& RectUV, const FGpuGraphicsAttrib* pAttrib, const FColor32& Color)
{
	LBatch* pBatch = AllocBatch(pAttrib, Color);
	if (pBatch)
		AddQuad(pBatch, Rect.GetTopLeftPosition(), Rect.GetBottomRightPosition(), RectUV.GetTopLeftPosition(), RectUV.GetBottomRightPosition());
}

// ----------------------------------------------------------------
// Function:	ResetGlyphCache
// Description:	N/A
// ----------------------------------------------------------------
void FCanvas::ResetGlyphCache(int Size)
{
	F_ASSERT(m_nBatches == 0);
	m_GlyphCache.Create(m_pContext, Size, Size);
}

// ----------------------------------------------------------------
// Function:	Render
// Description:	N/A
// ----------------------------------------------------------------
void FCanvas::Render(FRenderContext* pRC, int iPass, int BasePriority)
{
	F_PROFILER_SCOPE();

	if (m_Vertices.IsEmpty() && m_VerticesTiled.IsEmpty())
		return;

	// Update font cache texture
	m_GlyphCache.UpdateTexture();

	// Allocate vertex buffer (non-tiled)
	FGpuBuffer* pVB = nullptr;
	if (!m_Vertices.IsEmpty())
	{
		void* pVBData = pRC->Alloc(m_Vertices.GetByteSize(), m_Vertices.GetPtr());
		pVB = pRC->AllocBuffer(F_GPU_BUFFER_USAGE_VERTEX, m_Vertices.GetByteSize(), pVBData);
	}

	// Allocate vertex buffer (tiled - separate struct, separate VB)
	FGpuBuffer* pVBTiled = nullptr;
	if (!m_VerticesTiled.IsEmpty())
	{
		void* pData = pRC->Alloc(m_VerticesTiled.GetByteSize(), m_VerticesTiled.GetPtr());
		pVBTiled = pRC->AllocBuffer(F_GPU_BUFFER_USAGE_VERTEX, m_VerticesTiled.GetByteSize(), pData);
	}

	// Render batches
	for (int iBatch = 0; iBatch < m_nBatches; iBatch++)
	{
		LBatch& rBatch = m_Batches[iBatch];
		RenderBatch(pRC, iPass, &rBatch, pVB, pVBTiled, BasePriority + iBatch);
	}

	m_Vertices.Clear();
	m_VerticesTiled.Clear();
	m_TextGeometry.Clear();
	m_ViewportStack.Clear();
	m_ColorStack.Clear();
	m_ConstantBufferCache.Clear();

	m_nBatches = 0;
	m_CurrentLayer = 0;
}

// ----------------------------------------------------------------
// Function:	AddLine
// Description:	N/A
// ----------------------------------------------------------------
void FCanvas::AddLine(LBatch* pBatch, const ivec2& p0, const ivec2& p1, const FColor32& Color)
{
	F_ASSERT(pBatch->m_Type == BATCHTYPE_LINE);

	int iVertex = m_Vertices.GetNum();
	int iIndex = pBatch->m_Indices.GetNum();

	pBatch->m_Indices.Expand(2);
	pBatch->m_Indices[iIndex++] = uint16(iVertex);
	pBatch->m_Indices[iIndex  ] = uint16(iVertex + 1);

	m_Vertices.Expand(2);
	m_Vertices[iVertex].m_aPosition[0] = int16(p0.x);
	m_Vertices[iVertex].m_aPosition[1] = int16(p0.y);
	m_Vertices[iVertex].m_Color = Color.GetABGR32();
	++iVertex;

	m_Vertices[iVertex].m_aPosition[0] = int16(p1.x);
	m_Vertices[iVertex].m_aPosition[1] = int16(p1.y);
	m_Vertices[iVertex].m_Color = m_Vertices[iVertex - 1].m_Color;

	F_ASSERT(m_Vertices.GetNum() < 0x10000);
}

// ----------------------------------------------------------------
// Function:	AddQuad
// Description:	N/A
// ----------------------------------------------------------------
void FCanvas::AddQuad(LBatch* pBatch, const ivec2& Min, const ivec2& Max, const ivec2& MinUV, const ivec2& MaxUV, int TileScale)
{
	F_ASSERT(pBatch->m_Type != BATCHTYPE_LINE);

	// Reject quads fully outside the viewport
	if (!GetViewport().Overlaps(FCanvasRect::PositionConstruct(Min, Max)))
		return;

	if (pBatch->m_Type == BATCHTYPE_QUAD_TILED)
	{
		F_ASSERT(TileScale >= 1);
		const int ClampedTileScale = TileScale > 1 ? TileScale : 1;
		int iVertex = m_VerticesTiled.GetNum();
		int iIndex  = pBatch->m_Indices.GetNum();

		pBatch->m_Indices.Expand(6);
		pBatch->m_Indices[iIndex++] = uint16(iVertex);
		pBatch->m_Indices[iIndex++] = uint16(iVertex + 1);
		pBatch->m_Indices[iIndex++] = uint16(iVertex + 2);
		pBatch->m_Indices[iIndex++] = uint16(iVertex);
		pBatch->m_Indices[iIndex++] = uint16(iVertex + 2);
		pBatch->m_Indices[iIndex  ] = uint16(iVertex + 3);

		m_VerticesTiled.Expand(4);
		for (int i = 0; i < 4; i++)
		{
			m_VerticesTiled[iVertex + i].m_aTexRect[0] = uint16(MinUV.x);
			m_VerticesTiled[iVertex + i].m_aTexRect[1] = uint16(MinUV.y);
			m_VerticesTiled[iVertex + i].m_aTexRect[2] = uint16(MaxUV.x);
			m_VerticesTiled[iVertex + i].m_aTexRect[3] = uint16(MaxUV.y);
		}

		const uint16 LocalW = uint16((Max.x - Min.x) / ClampedTileScale);
		const uint16 LocalH = uint16((Max.y - Min.y) / ClampedTileScale);

		m_VerticesTiled[iVertex].m_aPosition[0] = int16(Min.x);
		m_VerticesTiled[iVertex].m_aPosition[1] = int16(Min.y);
		m_VerticesTiled[iVertex].m_aUV[0] = 0;
		m_VerticesTiled[iVertex].m_aUV[1] = 0;
		++iVertex;

		m_VerticesTiled[iVertex].m_aPosition[0] = int16(Min.x);
		m_VerticesTiled[iVertex].m_aPosition[1] = int16(Max.y);
		m_VerticesTiled[iVertex].m_aUV[0] = 0;
		m_VerticesTiled[iVertex].m_aUV[1] = LocalH;
		++iVertex;

		m_VerticesTiled[iVertex].m_aPosition[0] = int16(Max.x);
		m_VerticesTiled[iVertex].m_aPosition[1] = int16(Max.y);
		m_VerticesTiled[iVertex].m_aUV[0] = LocalW;
		m_VerticesTiled[iVertex].m_aUV[1] = LocalH;
		++iVertex;

		m_VerticesTiled[iVertex].m_aPosition[0] = int16(Max.x);
		m_VerticesTiled[iVertex].m_aPosition[1] = int16(Min.y);
		m_VerticesTiled[iVertex].m_aUV[0] = LocalW;
		m_VerticesTiled[iVertex].m_aUV[1] = 0;

		F_ASSERT(m_VerticesTiled.GetNum() <= FNumericLimits<uint16>::GetMax());
	}
	else
	{
		int iVertex = m_Vertices.GetNum();
		int iIndex  = pBatch->m_Indices.GetNum();

		pBatch->m_Indices.Expand(6);
		pBatch->m_Indices[iIndex++] = uint16(iVertex);
		pBatch->m_Indices[iIndex++] = uint16(iVertex + 1);
		pBatch->m_Indices[iIndex++] = uint16(iVertex + 2);
		pBatch->m_Indices[iIndex++] = uint16(iVertex);
		pBatch->m_Indices[iIndex++] = uint16(iVertex + 2);
		pBatch->m_Indices[iIndex  ] = uint16(iVertex + 3);

		m_Vertices.Expand(4);
		m_Vertices[iVertex].m_aPosition[0] = int16(Min.x);
		m_Vertices[iVertex].m_aPosition[1] = int16(Min.y);
		m_Vertices[iVertex].m_aUV[0] = uint16(MinUV.x);
		m_Vertices[iVertex].m_aUV[1] = uint16(MinUV.y);
		++iVertex;

		m_Vertices[iVertex].m_aPosition[0] = int16(Min.x);
		m_Vertices[iVertex].m_aPosition[1] = int16(Max.y);
		m_Vertices[iVertex].m_aUV[0] = uint16(MinUV.x);
		m_Vertices[iVertex].m_aUV[1] = uint16(MaxUV.y);
		++iVertex;

		m_Vertices[iVertex].m_aPosition[0] = int16(Max.x);
		m_Vertices[iVertex].m_aPosition[1] = int16(Max.y);
		m_Vertices[iVertex].m_aUV[0] = uint16(MaxUV.x);
		m_Vertices[iVertex].m_aUV[1] = uint16(MaxUV.y);
		++iVertex;

		m_Vertices[iVertex].m_aPosition[0] = int16(Max.x);
		m_Vertices[iVertex].m_aPosition[1] = int16(Min.y);
		m_Vertices[iVertex].m_aUV[0] = uint16(MaxUV.x);
		m_Vertices[iVertex].m_aUV[1] = uint16(MinUV.y);

		F_ASSERT(m_Vertices.GetNum() <= FNumericLimits<uint16>::GetMax());
	}
}

// ----------------------------------------------------------------
// Function:	RenderBatch
// Description:	N/A
// ----------------------------------------------------------------
void FCanvas::RenderBatch(FRenderContext* pRC, int iPass, LBatch* pBatch, FGpuBuffer* pVB, FGpuBuffer* pVBTiled, int Priority)
{
	const LBatchType BatchType = pBatch->m_Type;

	const int nIndices = pBatch->m_Indices.GetNum();

	if (nIndices == 0)
		return;

	// Allocate attribute object
	FGpuGraphicsAttrib* pAttrib = pRC->AllocGraphicsAttrib(BatchType == BATCHTYPE_CUSTOM ? pBatch->m_pCustomAttrib : nullptr);
	pAttrib->SetZTest(F_GPU_TEST_ALWAYS);
	pAttrib->SetZWrite(false);
	pAttrib->SetFaceCull(F_GPU_CULL_NONE);

	if (pBatch->m_Viewport.GetWidth() >= 0 && pBatch->m_Viewport.GetHeight() >= 0)
		pAttrib->SetScissorRect(pBatch->m_Viewport.GetTopLeftPosition(), pBatch->m_Viewport.GetBottomRightPosition());

	// Alloc buffers
	FGpuBuffer* pIB = pRC->AllocBuffer(F_GPU_BUFFER_USAGE_INDEX, pBatch->m_Indices.GetByteSize(), pBatch->m_Indices.GetPtr());
	FGpuShaderConstants_ConstantColor* pCBData = AllocConstantBuffer(pRC, pBatch->m_Color.ToVec4());

	// Allocate geometry object
	FGpuGeometry* pGeometry = pRC->AllocGeometry();

	if (BatchType == BATCHTYPE_CUSTOM)
	{
		// Render quad with custom attributes
		pGeometry->Create(F_GPU_PRIMITIVE_TRIANGLE_LIST, pVB, pIB, false, sizeof(LVertex), 0, nIndices);
		pGeometry->DeclareVertexAttrib(F_GPU_VATTRIB_POSITION, 0, 2, F_GPU_DATATYPE_INT16);
		pGeometry->DeclareVertexAttrib(F_GPU_VATTRIB_TEXCOORD0, 4, 2, F_GPU_DATATYPE_UINT16);

		pAttrib->SetShaderConstants(0, pCBData, sizeof(FGpuShaderConstants_ConstantColor));

		pRC->RenderGeometry(iPass, Priority, pAttrib, pGeometry);
	}
	else if (BatchType == BATCHTYPE_QUAD)
	{
		pGeometry->Create(F_GPU_PRIMITIVE_TRIANGLE_LIST, pVB, pIB, false, sizeof(LVertex), 0, nIndices);
		pGeometry->DeclareVertexAttrib(F_GPU_VATTRIB_POSITION, 0, 2, F_GPU_DATATYPE_INT16);
		pGeometry->DeclareVertexAttrib(F_GPU_VATTRIB_TEXCOORD0, 4, 2, F_GPU_DATATYPE_UINT16);

		pAttrib->SetShader("gui");
		pAttrib->SetShaderConstants(0, pCBData, sizeof(FGpuShaderConstants_ConstantColor));
		pAttrib->SetBlendMode(pBatch->m_BlendMode);
		pAttrib->SetTexture(0, pBatch->m_pTexture, F_GPU_SAMPLER_NEAREST_CLAMP);

		pRC->RenderGeometry(iPass, Priority, pAttrib, pGeometry);
	}
	else if (BatchType == BATCHTYPE_GLYPH)
	{
		pGeometry->Create(F_GPU_PRIMITIVE_TRIANGLE_LIST, pVB, pIB, false, sizeof(LVertex), 0, nIndices);
		pGeometry->DeclareVertexAttrib(F_GPU_VATTRIB_POSITION, 0, 2, F_GPU_DATATYPE_INT16);
		pGeometry->DeclareVertexAttrib(F_GPU_VATTRIB_TEXCOORD0, 4, 2, F_GPU_DATATYPE_UINT16);

		pAttrib->SetShader("gui", 2);
		pAttrib->SetShaderConstants(0, pCBData, sizeof(FGpuShaderConstants_ConstantColor));
		pAttrib->SetBlendMode(pBatch->m_BlendMode);
		pAttrib->SetTexture(0, m_GlyphCache.GetTexture(), F_GPU_SAMPLER_NEAREST_CLAMP);

		pRC->RenderGeometry(iPass, Priority, pAttrib, pGeometry);
	}
	else if (BatchType == BATCHTYPE_QUAD_TILED)
	{
		pGeometry->Create(F_GPU_PRIMITIVE_TRIANGLE_LIST, pVBTiled, pIB, false, sizeof(LVertexTiled), 0, nIndices);
		pGeometry->DeclareVertexAttrib(F_GPU_VATTRIB_POSITION, 0, 2, F_GPU_DATATYPE_INT16);
		pGeometry->DeclareVertexAttrib(F_GPU_VATTRIB_TEXCOORD0, 4, 2, F_GPU_DATATYPE_UINT16);
		pGeometry->DeclareVertexAttrib(F_GPU_VATTRIB_TEXCOORD1, 8, 4, F_GPU_DATATYPE_UINT16);

		pAttrib->SetShader("gui", 1);
		pAttrib->SetShaderConstants(0, pCBData, sizeof(FGpuShaderConstants_ConstantColor));
		pAttrib->SetBlendMode(pBatch->m_BlendMode);
		pAttrib->SetTexture(0, pBatch->m_pTexture, F_GPU_SAMPLER_NEAREST);

		pRC->RenderGeometry(iPass, Priority, pAttrib, pGeometry);
	}
	else if (BatchType == BATCHTYPE_LINE)
	{
		// Render line data
		pGeometry->Create(F_GPU_PRIMITIVE_LINE_LIST, pVB, pIB, false, sizeof(LVertex), 0, nIndices);
		pGeometry->DeclareVertexAttrib(F_GPU_VATTRIB_POSITION, 0, 2, F_GPU_DATATYPE_INT16);
		pGeometry->DeclareVertexAttrib(F_GPU_VATTRIB_COLOR, 4, 4, F_GPU_DATATYPE_UINT8, true);

		pAttrib->SetShader("vertexcolor_srgb");
		pAttrib->SetShaderConstants(0, pCBData, sizeof(FGpuShaderConstants_ConstantColor));
		pAttrib->SetBlendMode(pBatch->m_BlendMode);

		pRC->RenderGeometry(iPass, Priority, pAttrib, pGeometry);
	}
}

// ----------------------------------------------------------------
// Function:	AllocBatch
// Description:	N/A
// ----------------------------------------------------------------
FCanvas::LBatch* FCanvas::AllocBatch(const FGpuGraphicsAttrib* pCustomAttrib, const FColor32& Color)
{
	const FCanvasRect& Viewport = GetViewport();

	FColor128Linear FinalColor = FColorTransfer::ToLinear(Color);
	if (m_ColorStack.IsNonEmpty())
		FinalColor *= m_ColorStack.GetLast();

	// Find a batch to reuse
	for (int i = m_nBatches; i--;)
	{
		LBatch& rBatch = m_Batches[i];

		if (rBatch.m_Layer < m_CurrentLayer)
			break;
		if (rBatch.m_Type == BATCHTYPE_CUSTOM &&
			rBatch.m_Viewport == Viewport &&
			rBatch.m_Color == FinalColor &&
			rBatch.m_pCustomAttrib == pCustomAttrib)
			return &rBatch;
	}

	// Allocate new batch
	F_ASSERT(m_nBatches < m_Batches.GetNum());
	LBatch& rBatch = m_Batches[m_nBatches++];
	rBatch.m_Type = BATCHTYPE_CUSTOM;
	rBatch.m_Viewport = Viewport;
	rBatch.m_Layer = m_CurrentLayer;
	rBatch.m_Color = FinalColor;
	rBatch.m_pCustomAttrib = pCustomAttrib;
	rBatch.m_Indices.Clear();

	return &rBatch;
}

// ----------------------------------------------------------------
// Function:	AllocBatch
// Description:	N/A
// ----------------------------------------------------------------
FCanvas::LBatch* FCanvas::AllocBatch(LBatchType Type, FGpuTexture* pTexture, const FColor32& Color, FGpuBlendMode BlendMode)
{
	F_ASSERT(Type != BATCHTYPE_CUSTOM);

	const FCanvasRect& Viewport = GetViewport();

	FColor128Linear FinalColor = FColorTransfer::ToLinear(Color);
	if (m_ColorStack.IsNonEmpty())
		FinalColor *= m_ColorStack.GetLast();

	// Find a batch to reuse
	for (int i = m_nBatches; i--;)
	{
		LBatch& rBatch = m_Batches[i];

		if (rBatch.m_Layer < m_CurrentLayer)
			break;
		if (rBatch.m_Type == Type &&
			rBatch.m_Viewport == Viewport &&
			(Type == BATCHTYPE_GLYPH || rBatch.m_pTexture == pTexture) &&
			rBatch.m_Color == FinalColor &&
			rBatch.m_BlendMode == BlendMode)
			return &rBatch;
	}

	if (m_nBatches >= m_Batches.GetNum())
		return nullptr;

	// Allocate new batch
	LBatch& rBatch = m_Batches[m_nBatches++];
	rBatch.m_Type = Type;
	rBatch.m_Viewport = Viewport;
	rBatch.m_Layer = m_CurrentLayer;
	rBatch.m_Color = FinalColor;
	rBatch.m_pTexture = pTexture;
	rBatch.m_BlendMode = BlendMode;
	rBatch.m_Indices.Clear();

	return &rBatch;
}

// ----------------------------------------------------------------
// Function:	AllocConstantBuffer
// Description:	N/A
// ----------------------------------------------------------------
FGpuShaderConstants_ConstantColor* FCanvas::AllocConstantBuffer(FRenderContext* pRC, const vec4& Color)
{
	for (const auto& ConstantBuffer : m_ConstantBufferCache)
	{
		if (ConstantBuffer->m_Color == Color)
			return ConstantBuffer;
	}

	m_ConstantBufferCache.Expand(1);

	FGpuShaderConstants_ConstantColor*& rConstantBuffer = m_ConstantBufferCache.GetLast();
	rConstantBuffer = pRC->Alloc<FGpuShaderConstants_ConstantColor>();
	rConstantBuffer->m_ProjectionTransform = pRC->GetProjectionTransform();
	rConstantBuffer->m_Color = Color;

	return rConstantBuffer;
}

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
