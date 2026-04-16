// ----------------------------------------------------------------
// File: defaultcanvas.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/cpu/numericlimits.h>
#include <framework/base/debug/profile.h>
#include <framework/graphics/gpu/gpu_context.h>
#include <framework/graphics/gpu/gpu_geometry.h>
#include <framework/graphics/gpu/gpu_attribute.h>
#include <framework/graphics/text/font.h>
#include "commonshaderconstants.h"
#include "rendercontext.h"
#include "defaultcanvas.h"
#include "canvas.h"

// ----------------------------------------------------------------
// Function:	FDefaultCanvas
// Description:	N/A
// ----------------------------------------------------------------
FDefaultCanvas::FDefaultCanvas(FGpuContext* pContext, int nMaxBatches)
{
	m_pContext = pContext;
	m_nBatches = 0;
	m_Batches.SetNum(nMaxBatches);

	m_CurrentLayer = 0;

	// Create font cache
	m_GlyphCache.Create(pContext, 256, 256);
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
// Function:	~FDefaultCanvas
// Description:	N/A
// ----------------------------------------------------------------
FDefaultCanvas::~FDefaultCanvas()
{
}

// ----------------------------------------------------------------
// Function:	NewLayer
// Description:	N/A
// ----------------------------------------------------------------
void FDefaultCanvas::NewLayer(int /*Priority*/)
{
	// TODO: Priority
	++m_CurrentLayer;
}

// ----------------------------------------------------------------
// Function:	PushColor
// Description:	N/A
// ----------------------------------------------------------------
void FDefaultCanvas::PushColor(const FColor32& Color)
{
	m_ColorStack.PushBack(Color);

	const int nColors = m_ColorStack.GetNum();
	if (nColors > 1)
		m_ColorStack[nColors - 1] *= m_ColorStack[nColors - 2];
}

// ----------------------------------------------------------------
// Function:	PopColor
// Description:	N/A
// ----------------------------------------------------------------
void FDefaultCanvas::PopColor()
{
	F_ASSERT(m_ColorStack.GetNum() > 0);
	m_ColorStack.PopBack();
}

// ----------------------------------------------------------------
// Function:	PushViewport
// Description:	N/A
// ----------------------------------------------------------------
void FDefaultCanvas::PushViewport(const FCanvasRect& Rect)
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
void FDefaultCanvas::PopViewport()
{
	m_ViewportStack.PopBack();
}

// ----------------------------------------------------------------
// Function:	PaintText
// Description:	N/A
// ----------------------------------------------------------------
ivec2 FDefaultCanvas::PaintText(const FCanvasRect& LayoutRect, const FString& Text, const FFont* pFont, const FColor32& Color, int TextStyle, FTextEditParams* pTextEditParams, FGpuBlendMode BlendMode)
{
	const ivec2 Measure = m_TextProcessor.BuildGeometry(LayoutRect, Text, pFont, TextStyle, m_TextGeometry, pTextEditParams);

	const int nTextGeometry = m_TextGeometry.GetNum();
	if (nTextGeometry > 0)
	{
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
void FDefaultCanvas::PaintLine(const ivec2& p0, const ivec2& p1, const FColor32& Color, FGpuBlendMode BlendMode)
{
	LBatch* pBatch = AllocBatch(BATCHTYPE_LINE, nullptr, F_COLOR_WHITE, BlendMode);
	if (pBatch)
		AddLine(pBatch, p0, p1, Color);
}

// ----------------------------------------------------------------
// Function:	PaintRect
// Description:	N/A
// ----------------------------------------------------------------
void FDefaultCanvas::PaintRect(const FCanvasRect& Rect, const FColor32& Color, FGpuBlendMode BlendMode)
{
	FCanvas::PaintTextureStretched(Rect, m_TextureWhite.GetPtr(), Color, BlendMode);
}

// ----------------------------------------------------------------
// Function:	PaintTextureTiled
// Description:	N/A
// ----------------------------------------------------------------
void FDefaultCanvas::PaintTextureTiled(const FCanvasRect& Rect, const FCanvasRect& RectUV, FGpuTexture* pTexture, const FColor32& Color, FGpuBlendMode BlendMode)
{
	LBatch* pBatch = AllocBatch(BATCHTYPE_QUAD_TILED, pTexture, Color, BlendMode);
	if (pBatch)
		AddQuad(pBatch, Rect.GetTopLeftPosition(), Rect.GetBottomRightPosition(), RectUV.GetTopLeftPosition(), RectUV.GetBottomRightPosition());
}

// ----------------------------------------------------------------
// Function:	PaintTextureStretched
// Description:	N/A
// ----------------------------------------------------------------
void FDefaultCanvas::PaintTextureStretched(const FCanvasRect& Rect, const FCanvasRect& RectUV, FGpuTexture* pTexture, const FColor32& Color, FGpuBlendMode BlendMode)
{
	LBatch* pBatch = AllocBatch(BATCHTYPE_QUAD, pTexture, Color, BlendMode);
	if (pBatch)
		AddQuad(pBatch, Rect.GetTopLeftPosition(), Rect.GetBottomRightPosition(), RectUV.GetTopLeftPosition(), RectUV.GetBottomRightPosition());
}

// ----------------------------------------------------------------
// Function:	PaintComplex
// Description:	N/A
// ----------------------------------------------------------------
void FDefaultCanvas::PaintComplex(const FCanvasRect& Rect, const FCanvasRect& RectUV, const FGpuAttrib* pAttrib, const FColor32& Color)
{
	LBatch* pBatch = AllocBatch(pAttrib, Color);
	if (pBatch)
		AddQuad(pBatch, Rect.GetTopLeftPosition(), Rect.GetBottomRightPosition(), RectUV.GetTopLeftPosition(), RectUV.GetBottomRightPosition());
}

// ----------------------------------------------------------------
// Function:	Render
// Description:	N/A
// ----------------------------------------------------------------
void FDefaultCanvas::Render(FRenderContext* pRC, int iPass, int BackPriority, int /*ForePriority*/)
{
	F_PROFILER_SCOPE();

	if (m_Vertices.IsEmpty() && m_VerticesTiled.IsEmpty())
		return;

	// Build font cache
	m_GlyphCache.BuildTexture();

	// Allocate vertex buffer (non-tiled)
	FGpuBuffer* pVB = nullptr;
	if (!m_Vertices.IsEmpty())
	{
		void* pVBData = pRC->Alloc(m_Vertices.GetByteSize(), m_Vertices.GetPtr());
		pVB = pRC->AllocBuffer(F_GPU_BUFFER_USAGE_VERTEX, m_Vertices.GetByteSize(), pVBData);
	}

	// Allocate vertex buffer (tiled — separate struct, separate VB)
	FGpuBuffer* pVBTiled = nullptr;
	if (!m_VerticesTiled.IsEmpty())
	{
		void* pData = pRC->Alloc(m_VerticesTiled.GetByteSize(), m_VerticesTiled.GetPtr());
		pVBTiled = pRC->AllocBuffer(F_GPU_BUFFER_USAGE_VERTEX, m_VerticesTiled.GetByteSize(), pData);
	}

	// Render batches
	for (int iBatch = 0; iBatch < m_nBatches; iBatch++)
	{
		int Priority = BackPriority;/*m_Batches[iBatch].m_BaseLayer == F_CANVAS_BASELAYER_BACK ? BackPriority : ForePriority*/;
		Priority += iBatch;

		RenderBatch(pRC, iPass, &m_Batches[iBatch], pVB, pVBTiled, Priority);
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
void FDefaultCanvas::AddLine(LBatch* pBatch, const ivec2& p0, const ivec2& p1, const FColor32& Color)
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
void FDefaultCanvas::AddQuad(LBatch* pBatch, const ivec2& Min, const ivec2& Max, const ivec2& MinUV, const ivec2& MaxUV)
{
	F_ASSERT(pBatch->m_Type != BATCHTYPE_LINE);

	if (!GetViewport().Overlaps(FCanvasRect::PositionConstruct(Min, Max)))
		return;

	if (pBatch->m_Type == BATCHTYPE_QUAD_TILED)
	{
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

		m_VerticesTiled[iVertex].m_aPosition[0] = int16(Min.x);
		m_VerticesTiled[iVertex].m_aPosition[1] = int16(Min.y);
		m_VerticesTiled[iVertex].m_aUV[0] = uint16(MinUV.x);
		m_VerticesTiled[iVertex].m_aUV[1] = uint16(MinUV.y);
		++iVertex;

		m_VerticesTiled[iVertex].m_aPosition[0] = int16(Min.x);
		m_VerticesTiled[iVertex].m_aPosition[1] = int16(Max.y);
		m_VerticesTiled[iVertex].m_aUV[0] = uint16(MinUV.x);
		m_VerticesTiled[iVertex].m_aUV[1] = uint16(MaxUV.y);
		++iVertex;

		m_VerticesTiled[iVertex].m_aPosition[0] = int16(Max.x);
		m_VerticesTiled[iVertex].m_aPosition[1] = int16(Max.y);
		m_VerticesTiled[iVertex].m_aUV[0] = uint16(MaxUV.x);
		m_VerticesTiled[iVertex].m_aUV[1] = uint16(MaxUV.y);
		++iVertex;

		m_VerticesTiled[iVertex].m_aPosition[0] = int16(Max.x);
		m_VerticesTiled[iVertex].m_aPosition[1] = int16(Min.y);
		m_VerticesTiled[iVertex].m_aUV[0] = uint16(MaxUV.x);
		m_VerticesTiled[iVertex].m_aUV[1] = uint16(MinUV.y);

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
void FDefaultCanvas::RenderBatch(FRenderContext* pRC, int iPass, LBatch* pBatch, FGpuBuffer* pVB, FGpuBuffer* pVBTiled, int Priority)
{
	const LBatchType BatchType = pBatch->m_Type;

	const int nIndices = pBatch->m_Indices.GetNum();
	const int nIBBytes = pBatch->m_Indices.GetByteSize();

	if (nIndices == 0)
		return;

	// Allocate attribute object
	FGpuAttrib* pAttrib = pRC->AllocAttrib(BatchType == BATCHTYPE_CUSTOM ? pBatch->m_pCustomAttrib : nullptr);
	pAttrib->SetZTest(F_GPU_TEST_ALWAYS);
	pAttrib->SetZWrite(false);
	pAttrib->SetFaceCull(F_GPU_CULL_NONE);

	if (pBatch->m_Viewport.GetWidth() >= 0 && pBatch->m_Viewport.GetHeight() >= 0)
		pAttrib->SetScissorRect(pBatch->m_Viewport.GetTopLeftPosition(), pBatch->m_Viewport.GetBottomRightPosition());

	// Alloc buffers
	void* pIBData = pRC->Alloc(nIBBytes, pBatch->m_Indices.GetPtr());
	FGpuBuffer* pIB = pRC->AllocBuffer(F_GPU_BUFFER_USAGE_INDEX, nIBBytes, pIBData);
	FGpuShaderConstants_ConstantColor* pCBData = AllocConstantBuffer(pRC, pBatch->m_Color);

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

		pAttrib->SetProgram("gui");
		pAttrib->SetShaderConstants(0, pCBData, sizeof(FGpuShaderConstants_ConstantColor));
		pAttrib->SetBlendMode(pBatch->m_BlendMode);
		pAttrib->SetTexture(0, pBatch->m_pTexture, m_pContext->GetBuiltinSampler(F_GPU_SAMPLER_NEAREST));

		pRC->RenderGeometry(iPass, Priority, pAttrib, pGeometry);
	}
	else if (BatchType == BATCHTYPE_GLYPH)
	{
		pGeometry->Create(F_GPU_PRIMITIVE_TRIANGLE_LIST, pVB, pIB, false, sizeof(LVertex), 0, nIndices);
		pGeometry->DeclareVertexAttrib(F_GPU_VATTRIB_POSITION, 0, 2, F_GPU_DATATYPE_INT16);
		pGeometry->DeclareVertexAttrib(F_GPU_VATTRIB_TEXCOORD0, 4, 2, F_GPU_DATATYPE_UINT16);

		pAttrib->SetProgram("gui");
		pAttrib->SetShaderConstants(0, pCBData, sizeof(FGpuShaderConstants_ConstantColor));
		pAttrib->SetBlendMode(pBatch->m_BlendMode);
		pAttrib->SetTexture(0, m_GlyphCache.GetTexture(), m_pContext->GetBuiltinSampler(F_GPU_SAMPLER_NEAREST));

		pRC->RenderGeometry(iPass, Priority, pAttrib, pGeometry);
	}
	else if (BatchType == BATCHTYPE_QUAD_TILED)
	{
		// Uses LVertexTiled (16 bytes) in a separate VB — includes the UV rect for geometry-shader-free tiling
		pGeometry->Create(F_GPU_PRIMITIVE_TRIANGLE_LIST, pVBTiled, pIB, false, sizeof(LVertexTiled), 0, nIndices);
		pGeometry->DeclareVertexAttrib(F_GPU_VATTRIB_POSITION,  0, 2, F_GPU_DATATYPE_INT16);
		pGeometry->DeclareVertexAttrib(F_GPU_VATTRIB_TEXCOORD0, 4, 2, F_GPU_DATATYPE_UINT16);
		pGeometry->DeclareVertexAttrib(F_GPU_VATTRIB_TEXCOORD1, 8, 4, F_GPU_DATATYPE_UINT16);

		pAttrib->SetProgram("gui_tile");
		pAttrib->SetShaderConstants(0, pCBData, sizeof(FGpuShaderConstants_ConstantColor));
		pAttrib->SetBlendMode(pBatch->m_BlendMode);
		pAttrib->SetTexture(0, pBatch->m_pTexture, m_pContext->GetBuiltinSampler(F_GPU_SAMPLER_NEAREST_REPEAT));

		pRC->RenderGeometry(iPass, Priority, pAttrib, pGeometry);
	}
	else if (BatchType == BATCHTYPE_LINE)
	{
		// Render line data
		pGeometry->Create(F_GPU_PRIMITIVE_LINE_LIST, pVB, pIB, false, sizeof(LVertex), 0, nIndices);
		pGeometry->DeclareVertexAttrib(F_GPU_VATTRIB_POSITION, 0, 2, F_GPU_DATATYPE_INT16);
		pGeometry->DeclareVertexAttrib(F_GPU_VATTRIB_COLOR, 4, 4, F_GPU_DATATYPE_UINT8, true);

		pAttrib->SetProgram("vertexcolor");
		pAttrib->SetShaderConstants(0, pCBData, sizeof(FGpuShaderConstants_ConstantColor));
		pAttrib->SetBlendMode(pBatch->m_BlendMode);

		pRC->RenderGeometry(iPass, Priority, pAttrib, pGeometry);
	}

	// Deallocate underused index buffers. Memory management for index buffers needs to be revisited!
	if (pBatch->m_Indices.GetNum() > 256 && pBatch->m_Indices.GetNum() < (pBatch->m_Indices.GetCapacity() >> 1))
	{
		if (pBatch->m_IndicesDeallocateCounter > 0)
			--pBatch->m_IndicesDeallocateCounter;
		else
			pBatch->m_Indices.ClearAndDeallocate();
	}
	else
		pBatch->m_IndicesDeallocateCounter = 255;
}

// ----------------------------------------------------------------
// Function:	AllocBatch
// Description:	N/A
// ----------------------------------------------------------------
FDefaultCanvas::LBatch* FDefaultCanvas::AllocBatch(const FGpuAttrib* pCustomAttrib, const FColor32& Color)
{
	const FCanvasRect& Viewport = GetViewport();

	FColor32 FinalColor = Color;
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
FDefaultCanvas::LBatch* FDefaultCanvas::AllocBatch(LBatchType Type, FGpuTexture* pTexture, const FColor32& Color, FGpuBlendMode BlendMode)
{
	F_ASSERT(Type != BATCHTYPE_CUSTOM);

	const FCanvasRect& Viewport = GetViewport();

	FColor32 FinalColor = Color;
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
FGpuShaderConstants_ConstantColor* FDefaultCanvas::AllocConstantBuffer(FRenderContext* pRC, const vec4& Color)
{
	for (const LConstantBuffer& ConstantBuffer : m_ConstantBufferCache)
	{
		if (ConstantBuffer.m_pData->m_Color == Color)
			return ConstantBuffer.m_pData;
	}

	m_ConstantBufferCache.Expand(1);

	LConstantBuffer& rConstantBuffer = m_ConstantBufferCache.GetLast();
	rConstantBuffer.m_pData = pRC->Alloc<FGpuShaderConstants_ConstantColor>();
	const mat4& Proj = pRC->GetViewport()->GetProjectionMat();
	rConstantBuffer.m_pData->m_ProjMat = m_pContext->GetCapabilities().m_NativeClipSpaceTransform * Proj;
	rConstantBuffer.m_pData->m_Color = Color;

	return rConstantBuffer.m_pData;
}
