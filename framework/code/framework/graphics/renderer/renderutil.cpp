// ----------------------------------------------------------------
// File: renderutil.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/math/vectormath.h>
#include <framework/base/memory/memory.h>
#include <framework/graphics/gpu/gpu_context.h>
#include <framework/graphics/gpu/gpu_texture.h>
#include <framework/graphics/gpu/gpu_attribute.h>
#include <framework/graphics/gpu/gpu_buffer.h>
#include <framework/graphics/gpu/gpu_command.h>
#include <framework/graphics/gpu/gpu_framebuffer.h>
#include <framework/graphics/gpu/gpu_thread.h>
#include <framework/graphics/raster/bitmap.h>
#include "rendercontext.h"
#include "renderutil.h"

struct UShaderConstants_GaussianBlur
{
	vec4 m_Weights;
	vec2 m_Samples0;
	vec2 m_Samples1;
	vec2 m_Samples2;
	float32 m_MipmapVertical;
	float32 m_MipmapHorizontal;
};

// ----------------------------------------------------------------
// Function:	FRenderUtil
// Description:	N/A
// ----------------------------------------------------------------
FRenderUtil::FRenderUtil(FGpuContext* pGpuContext)
{
	// Create unit quad geometry
	{
		const uint16 pI[4] = { 0, 1, 3, 2 };
		const vec3 pV[4] = { vec3(0, 1, 0), vec3(0, 0, 0), vec3(1, 0, 0), vec3(1, 1, 0) };

		FGpuBuffer* pIB = pGpuContext->CreateBuffer({F_GPU_BUFFER_USAGE_INDEX, F_GPU_USAGE_STATIC, 4*2, pI});
		FGpuBuffer* pVB = pGpuContext->CreateBuffer({F_GPU_BUFFER_USAGE_VERTEX, F_GPU_USAGE_STATIC, 4*sizeof(vec3), pV});

		m_UnitQuadGeometry = FUniquePtr<FGpuGeometry>(new FGpuGeometry);
		m_UnitQuadGeometry->Create(F_GPU_PRIMITIVE_TRIANGLE_STRIP, pVB, pIB, true, sizeof(vec3), 0, 4);
		m_UnitQuadGeometry->DeclareVertexAttrib(F_GPU_VATTRIB_POSITION, 0, 3);
	}

	m_TextureBiasTransform = mat4::ConstructTranslation(vec3(0.5f, 0.5f, 0.5f));
	m_TextureBiasTransform.Scale(vec3(0.5f, 0.5f, 0.5f));
	m_TextureBiasFlipYTransform = mat4::ConstructTranslation(vec3(0.5f, 0.5f, 0.5f));
	m_TextureBiasFlipYTransform.Scale(vec3(0.5f, -0.5f, 0.5f));
	m_UnitOrthoProjectionTransform = FVectorMath::ConstructOrthographicProjectionMatrix(0, 1, 0, 1, -1, 1);
}

// ----------------------------------------------------------------
// Function:	~FRenderUtil
// Description:	N/A
// ----------------------------------------------------------------
FRenderUtil::~FRenderUtil()
{
}

// ----------------------------------------------------------------
// Function:	GaussianBlur
// Description:	N/A
// ----------------------------------------------------------------
void FRenderUtil::GaussianBlur(FRenderContext* pRC, int iPass, FGpuFramebuffer* pFramebuffer, FGpuFramebuffer* pTempFramebuffer, int MipLevel, int iTempMipmap)
{
	auto Gaussian = [](const float32 x, const float32 q)
	{
		return FMath::Exp(-x*x / (2 * q*q)) / FMath::Sqrt(FMath::Numbers<float32>::PI_TWO * q * q);
	};

	F_ASSERT(pFramebuffer->GetMipWidth(MipLevel) == pTempFramebuffer->GetMipWidth(iTempMipmap));
	F_ASSERT(pFramebuffer->GetMipHeight(MipLevel) == pTempFramebuffer->GetMipHeight(iTempMipmap));

	const float32 q = 2.5f;
	const float32 WeightSum = Gaussian(0, q) + 2 * Gaussian(1, q) + 2 * Gaussian(2, q) + 2 * Gaussian(3, q) + 2 * Gaussian(4, q) + 2 * Gaussian(5, q) + 2 * Gaussian(6, q);
	float32 Weights[7];

	for (int i = 0; i < 7; i++)
		Weights[i] = Gaussian((float32)i, q) / WeightSum;

	const int Width = pFramebuffer->GetMipWidth(MipLevel);
	const int Height = pFramebuffer->GetMipHeight(MipLevel);

	const float32 WidthRcp = 1.0f / Width;
	const float32 HeightRcp = 1.0f / Height;

	const float32 Offset0 = 1.0f + Weights[2] / (Weights[2] + Weights[1]);
	const float32 Offset1 = 3.0f + Weights[4] / (Weights[4] + Weights[3]);
	const float32 Offset2 = 5.0f + Weights[6] / (Weights[6] + Weights[5]);

	const float32 OffsetX0 = Offset0 * WidthRcp;
	const float32 OffsetX1 = Offset1 * WidthRcp;
	const float32 OffsetX2 = Offset2 * WidthRcp;
	const float32 OffsetY0 = Offset0 * HeightRcp;
	const float32 OffsetY1 = Offset1 * HeightRcp;
	const float32 OffsetY2 = Offset2 * HeightRcp;

	vec4 SampleWeights(Weights[0], Weights[1] + Weights[2], Weights[3] + Weights[4], Weights[5] + Weights[6]);

	UShaderConstants_GaussianBlur* pParams = pRC->Alloc<UShaderConstants_GaussianBlur>();
	pParams->m_Weights = SampleWeights;
	pParams->m_Samples0 = vec2(OffsetX0, OffsetY0);
	pParams->m_Samples1 = vec2(OffsetX1, OffsetY1);
	pParams->m_Samples2 = vec2(OffsetX2, OffsetY2);
	pParams->m_MipmapVertical = (float32)iTempMipmap;
	pParams->m_MipmapHorizontal = (float32)MipLevel;

	// Blur horizontally
	{
		FGpuGraphicsAttrib* pAttrib = pRC->AllocGraphicsAttrib();
		pAttrib->SetZTest(F_GPU_TEST_ALWAYS);
		pAttrib->SetZWrite(false);
		pAttrib->SetTexture(0, pFramebuffer->GetColorAttachment(0), F_GPU_SAMPLER_BILINEAR_CLAMP);
		pAttrib->SetShader("postprocess_gaussianblur13x13", 0);
		pAttrib->SetShaderConstants(0, pParams, sizeof(*pParams));

		pRC->BeginRender(iPass, pTempFramebuffer, iTempMipmap);
		pRC->RenderGeometry(iPass, 0, pAttrib, m_UnitQuadGeometry.GetPtr());
		pRC->EndRender(iPass);
	}

	// Blur vertically
	{
		FGpuGraphicsAttrib* pAttrib = pRC->AllocGraphicsAttrib();
		pAttrib->SetZTest(F_GPU_TEST_ALWAYS);
		pAttrib->SetZWrite(false);
		pAttrib->SetTexture(0, pTempFramebuffer->GetColorAttachment(0), F_GPU_SAMPLER_BILINEAR_CLAMP);
		pAttrib->SetShader("postprocess_gaussianblur13x13", 1);
		pAttrib->SetShaderConstants(0, pParams, sizeof(*pParams));

		pRC->BeginRender(iPass, pFramebuffer, MipLevel);
		pRC->RenderGeometry(iPass, 0, pAttrib, m_UnitQuadGeometry.GetPtr());
		pRC->EndRender(iPass);
	}
}

// ----------------------------------------------------------------
// Function:	CreateCone
// Description:	N/A
// ----------------------------------------------------------------
void FRenderUtil::CreateCone(FGpuContext* pGpuContext, float32 Height, float32 Radius, int nSegments, FGpuGeometry* pGeometry)
{
	F_ASSERT(nSegments > 2);

	FArray<vec3> VertexList;
	FArray<uint16> IndexList;

	VertexList.SetNum(nSegments + 2);

	for (int i = 0; i < nSegments; i++)
	{
		float32 a = FMath::Numbers<float32>::PI_TWO * i / nSegments;
		VertexList[i] = vec3(Radius*FMath::Sin(a), Radius*FMath::Cos(a), -Height);

		IndexList.PushBack(uint16(i));
		IndexList.PushBack(uint16(nSegments));
		IndexList.PushBack(uint16((i + 1) % nSegments));

		IndexList.PushBack(uint16(nSegments + 1));
		IndexList.PushBack(uint16(i));
		IndexList.PushBack(uint16((i + 1) % nSegments));
	}

	VertexList[nSegments] = vec3(0, 0, 0);
	VertexList[nSegments + 1] = vec3(0, 0, -Height);

	// Create geometry
	FGpuBuffer* pIB = pGpuContext->CreateBuffer({F_GPU_BUFFER_USAGE_INDEX, F_GPU_USAGE_STATIC, size_t(IndexList.GetByteSize()), IndexList.GetPtr()});
	FGpuBuffer* pVB = pGpuContext->CreateBuffer({F_GPU_BUFFER_USAGE_VERTEX, F_GPU_USAGE_STATIC, size_t(VertexList.GetByteSize()), VertexList.GetPtr()});

	pGeometry->Create(F_GPU_PRIMITIVE_TRIANGLE_LIST, pVB, pIB, true, sizeof(vec3), 0, IndexList.GetNum());
	pGeometry->DeclareVertexAttrib(F_GPU_VATTRIB_POSITION, 0, 3);
}

// ----------------------------------------------------------------
// Function:	CreateSphere
// Description:	N/A
// ----------------------------------------------------------------
void FRenderUtil::CreateSphere(FGpuContext* pGpuContext, float32 Radius, int nSubdivisions, FGpuGeometry* pGeometry)
{
	struct LTriangle
	{
		uint16 i0, i1, i2;
	};

	FArray<vec3> VertexList;
	FArray<LTriangle> TriangleList;

	vec3 NewVerts[3];
	LTriangle NewTris[4];

	// Create level 0 shape
	const int NumVertices = 6;
	const int NumTriangles = 8;
	const int NumIndices = NumTriangles * NumVertices;

	const vec3 Vertices[NumVertices] = {
		vec3(0, -1, 0), vec3(1, 0, 0),
		vec3(0, 0, 1), vec3(-1, 0, 0),
		vec3(0, 0, -1), vec3(0, 1, 0)
	};

	const uint16 Indices[NumIndices] = {
		0, 1, 2, 0, 2, 3,
		0, 3, 4, 0, 4, 1,
		1, 5, 2, 2, 5, 3,
		3, 5, 4, 4, 5, 1
	};

	const int ReserveSize = NumTriangles * (1 << (nSubdivisions << 1));
	VertexList.Reserve(ReserveSize);
	TriangleList.Reserve(ReserveSize);

	VertexList.SetNum(NumVertices);
	for (int i = 0; i < NumVertices; i++)
		VertexList[i] = Vertices[i];

	TriangleList.SetNum(NumTriangles);
	for (int i = 0; i < NumTriangles; i++)
	{
		TriangleList[i].i0 = Indices[i * 3];
		TriangleList[i].i1 = Indices[i * 3 + 1];
		TriangleList[i].i2 = Indices[i * 3 + 2];
	}

	// Subdivide
	for (int Iteration = 0; Iteration < nSubdivisions; Iteration++)
	{
		for (int i = TriangleList.GetNum(); i--;)
		{
			const uint16 i0 = TriangleList[i].i0;
			const uint16 i1 = TriangleList[i].i1;
			const uint16 i2 = TriangleList[i].i2;

			// Generate three new indices
			const uint16 ni0 = uint16(VertexList.GetNum());
			const uint16 ni1 = uint16(ni0 + 1);
			const uint16 ni2 = uint16(ni1 + 1);

			NewVerts[0] = (VertexList[i0] + VertexList[i1]) * 0.5f;
			NewVerts[1] = (VertexList[i1] + VertexList[i2]) * 0.5f;
			NewVerts[2] = (VertexList[i2] + VertexList[i0]) * 0.5f;

			NewTris[0].i0 = i0;		NewTris[1].i0 = ni0;
			NewTris[0].i1 = ni0;	NewTris[1].i1 = i1;
			NewTris[0].i2 = ni2;	NewTris[1].i2 = ni1;

			NewTris[2].i0 = ni2;	NewTris[3].i0 = ni0;
			NewTris[2].i1 = ni1;	NewTris[3].i1 = ni1;
			NewTris[2].i2 = i2;		NewTris[3].i2 = ni2;

			TriangleList[i] = NewTris[0];
			TriangleList.PushBack(NewTris[1]);
			TriangleList.PushBack(NewTris[2]);
			TriangleList.PushBack(NewTris[3]);

			VertexList.PushBack(NewVerts[0]);
			VertexList.PushBack(NewVerts[1]);
			VertexList.PushBack(NewVerts[2]);
		}
	}

	for (int i = VertexList.GetNum(); i--;)
		VertexList[i] = Radius * vec3::Normalize(VertexList[i]);

	// Create geometry
	FGpuBuffer* pIB = pGpuContext->CreateBuffer({F_GPU_BUFFER_USAGE_INDEX, F_GPU_USAGE_STATIC, size_t(TriangleList.GetByteSize()), TriangleList.GetPtr()});
	FGpuBuffer* pVB = pGpuContext->CreateBuffer({F_GPU_BUFFER_USAGE_VERTEX, F_GPU_USAGE_STATIC, size_t(VertexList.GetByteSize()), VertexList.GetPtr()});

	pGeometry->Create(F_GPU_PRIMITIVE_TRIANGLE_LIST, pVB, pIB, true, sizeof(vec3), 0, 3 * TriangleList.GetNum());
	pGeometry->DeclareVertexAttrib(F_GPU_VATTRIB_POSITION, 0, 3);
}

// ----------------------------------------------------------------
// Function:	CreateRectangle
// Description:	N/A
// ----------------------------------------------------------------
void FRenderUtil::CreateRectangle(FGpuContext* pGpuContext, float32 SizeX, float32 SizeZ, FGpuGeometry* pGeometry)
{
	const vec3 aVertices[4] = {
		vec3(0, 0, 0),
		vec3(0, 0, SizeZ),
		vec3(SizeX, 0, SizeZ),
		vec3(SizeX, 0, 0)
	};

	const uint16 aIndices[12] = {
		0, 1, 2,
		0, 2, 3,
		0, 2, 1,
		0, 3, 2
	};

	// Create geometry
	FGpuBuffer* pIB = pGpuContext->CreateBuffer({F_GPU_BUFFER_USAGE_INDEX, F_GPU_USAGE_STATIC, sizeof aIndices, aIndices});
	FGpuBuffer* pVB = pGpuContext->CreateBuffer({F_GPU_BUFFER_USAGE_VERTEX, F_GPU_USAGE_STATIC, sizeof aVertices, aVertices});

	pGeometry->Create(F_GPU_PRIMITIVE_TRIANGLE_LIST, pVB, pIB, true, sizeof(vec3), 0, 12);
	pGeometry->DeclareVertexAttrib(F_GPU_VATTRIB_POSITION, 0, 3);
}

// ----------------------------------------------------------------
// Function:	CreateDynamicBillboard
// Description:	N/A
// ----------------------------------------------------------------
FGpuGeometry* FRenderUtil::CreateDynamicBillboard(FRenderContext* pRC, const vec3& Position, float32 Size, int Flags)
{
	const mat4& ViewMat = pRC->GetViewTransform();
	const vec3 Up = ViewMat.GetRow3(1);
	const vec3 Right = ViewMat.GetRow3(0);

	if (Flags & BILLBOARD_FLAG_PERSPECTIVE_SCALE)
	{
		// TODO: This is wrong, does not take FOV into account
		Size = -Size * (ViewMat * vec4(Position, 1.0f)).z;
		if (Size < 1.0f)
			return nullptr;
	}

	// Create indices
	const int IBSize = 4 * 2;
	uint16* pI = (uint16*)pRC->Alloc(IBSize);
	pI[0] = 0;
	pI[1] = 1;
	pI[2] = 3;
	pI[3] = 2;

	// Create vertices
	const int VBSize = 4 * sizeof(LBillboardVertex);
	LBillboardVertex* pV = (LBillboardVertex*)pRC->Alloc(VBSize);
	pV[0].m_Position = Position + Size*(-Right + Up);
	pV[0].m_TexCoord = vec2(0, 0);
	pV[1].m_Position = Position + Size*(-Right - Up);
	pV[1].m_TexCoord = vec2(0, 1);
	pV[2].m_Position = Position + Size*(Right - Up);
	pV[2].m_TexCoord = vec2(1, 1);
	pV[3].m_Position = Position + Size*(Right + Up);
	pV[3].m_TexCoord = vec2(1, 0);

	// Create geometry
	FGpuBuffer* pIB = pRC->AllocBuffer(F_GPU_BUFFER_USAGE_INDEX, IBSize, pI);
	FGpuBuffer* pVB = pRC->AllocBuffer(F_GPU_BUFFER_USAGE_VERTEX, VBSize, pV);
	FGpuGeometry* pGeometry = pRC->AllocGeometry();

	pGeometry->Create(F_GPU_PRIMITIVE_TRIANGLE_STRIP, pVB, pIB, false, sizeof(LBillboardVertex), 0, 4);
	pGeometry->DeclareVertexAttrib(F_GPU_VATTRIB_TEXCOORD0, 0, 2);
	pGeometry->DeclareVertexAttrib(F_GPU_VATTRIB_POSITION, 8, 3);

	return pGeometry;
}

// ----------------------------------------------------------------
// Function:	ReadbackTextureBlocking
// Description:	Stalls until the GPU is idle so it is for screenshots and tests and not for every frame
// ----------------------------------------------------------------
bool FRenderUtil::ReadbackTextureBlocking(FGpuContext* pGpuContext, FGpuThread* pGpuThread, FGpuTexture* pTexture, FBitmap& rBitmap, const ivec2& KeepSize)
{
	if (pTexture == nullptr || pTexture->GetFormat() != F_GPU_TEXTURE_FORMAT_SRGB8_A8)
		return false;

	const int Width = pTexture->GetWidth();
	const int Height = pTexture->GetHeight();

	const bool bKeepAll = KeepSize.x == 0 && KeepSize.y == 0;
	if (!bKeepAll && (KeepSize.x <= 0 || KeepSize.y <= 0 || KeepSize.x > Width || KeepSize.y > Height))
		return false;

	FGpuTransferBufferDesc TransferDesc;
	TransferDesc.m_Usage = FGpuTransferBufferUsage::DOWNLOAD;
	TransferDesc.m_Size = size_t(Width) * size_t(Height) * size_t(FGpuTexture::GetFormatBytesPerPixel(pTexture->GetFormat()));

	FGpuTransferBuffer* pTransferBuffer = pGpuContext->CreateTransferBuffer(TransferDesc);
	if (pTransferBuffer == nullptr)
		return false;

	FGpuCommand_CopyTextureToBuffer Command;
	Command.m_pTexture = pTexture;
	Command.m_pTransferBuffer = pTransferBuffer;

	const FGpuCommand* ppCommands[] = { &Command };
	FGpuCommandBufferDesc CommandBuffer(ppCommands, 1, F_GPU_CMDBUFFERFLAG_SYNC_GPU);

	if (pGpuThread != nullptr)
	{
		// Everything rendered to the texture has to be submitted before the copy and the copy has to be done before the buffer is mapped
		pGpuThread->Wait();
		pGpuThread->Submit(pGpuContext, &CommandBuffer);
		pGpuThread->Wait();
	}
	else
	{
		pGpuContext->Dispatch(CommandBuffer);
	}

	bool bResult = false;
	if (const void* pData = pTransferBuffer->Map(false))
	{
		if (bKeepAll)
		{
			bResult = rBitmap.Create(FBitmap::FMT_RGBA8_SRGB, Width, Height, const_cast<void*>(pData));
		}
		else if (rBitmap.Create(FBitmap::FMT_RGBA8_SRGB, KeepSize.x, KeepSize.y))
		{
			// The rows come top-down, so the v = 0 corner is the last rows where the framebuffer origin is at the bottom
			const int FirstRow = pGpuContext->GetCapabilities().m_bFramebufferOriginBottomLeft ? Height - KeepSize.y : 0;
			const int SourcePitch = Width * rBitmap.GetBytesPerPixel();
			const int RowBytes = KeepSize.x * rBitmap.GetBytesPerPixel();

			const uint8* pSource = static_cast<const uint8*>(pData) + size_t(FirstRow) * size_t(SourcePitch);
			uint8* pDest = static_cast<uint8*>(rBitmap.GetDataPtr());
			for (int y = 0; y < KeepSize.y; y++)
				FMemory::Copy(pDest + y * rBitmap.GetPitch(), pSource + y * SourcePitch, size_t(RowBytes));

			bResult = true;
		}

		pTransferBuffer->Unmap();
	}

	pTransferBuffer->Release();

	return bResult;
}
