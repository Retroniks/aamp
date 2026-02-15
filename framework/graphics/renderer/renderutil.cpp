// ----------------------------------------------------------------
// File: renderutil.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/math/vectormath.h>
#include <framework/graphics/gpu/gpu_texture.h>
#include <framework/graphics/gpu/gpu_attribute.h>
#include <framework/graphics/gpu/gpu_framebuffer.h>
#include "rendercontext.h"
#include "renderutil.h"

struct UProgramConstants_GaussianBlur
{
	vec4 m_Weights;
	vec2 m_Samples0;
	vec2 m_Samples1;
	vec2 m_Samples2;
	fp32 m_MipmapVertical;
	fp32 m_MipmapHorizontal;
};

// ----------------------------------------------------------------
// Function:	FRenderUtil
// Description: N/A
// ----------------------------------------------------------------
FRenderUtil::FRenderUtil()
{
	// Create unit quad geometry
	{
		static uint16 pI[4] = { 0, 1, 3, 2 };
		static vec3 pV[4] = { vec3(0, 1, 0), vec3(0, 0, 0), vec3(1, 0, 0), vec3(1, 1, 0) };

		FGpuBuffer* pIB = FGpuBuffer::New();
		FGpuBuffer* pVB = FGpuBuffer::New();

		pIB->Create(F_GPU_BUFFER_INDEX, F_GPU_USAGE_STATIC, 4*2);
		pIB->Update(F_GPU_LOCALDATA_STATIC, pI);

		pVB->Create(F_GPU_BUFFER_VERTEX, F_GPU_USAGE_STATIC, 4*sizeof(vec3));
		pVB->Update(F_GPU_LOCALDATA_STATIC, pV);

	m_UnitQuadGeometry = FGpuGeometry::NewUniquePtr();
	m_UnitQuadGeometry->Create(F_GPU_PRIMITIVE_TRIANGLE_STRIP, pVB, pIB, true, sizeof(vec3), 0, 4);
	m_UnitQuadGeometry->DeclareVertexAttrib(F_GPU_VATTRIB_POSITION, 0, 3);
}

m_TextureBiasMat = mat4::ConstructTranslation(vec3(0.5f, 0.5f, 0.5f));
m_TextureBiasMat.Scale(vec3(0.5f, 0.5f, 0.5f));
m_TextureBiasFlipYMat = mat4::ConstructTranslation(vec3(0.5f, 0.5f, 0.5f));
m_TextureBiasFlipYMat.Scale(vec3(0.5f, -0.5f, 0.5f));
m_UnitOrthoProjectionMat = FVectorMath::ConstructOrthographicProjectionMatrix(0, 1, 0, 1, -1, 1);
}

// ----------------------------------------------------------------
// Function:	~FRenderUtil
// Description: N/A
// ----------------------------------------------------------------
FRenderUtil::~FRenderUtil()
{
}

// ----------------------------------------------------------------
// Function:	GaussianBlur
// Description: N/A
// ----------------------------------------------------------------
void FRenderUtil::GaussianBlur(FRenderContext* pRC, int iPass, FGpuFramebuffer* pFramebuffer, FGpuFramebuffer* pTempFramebuffer, int iMipmap, int iTempMipmap)
{
	auto Gaussian = [](const fp32 x, const fp32 q)
	{
		return FMath::Exp(-x*x / (2 * q*q)) / FMath::Sqrt(FMath::Numbers<fp32>::PI_TWO * q * q);
	};

	F_ASSERT_MSG(pFramebuffer->GetColorAttachment(0)->HasBilinearFilter(), "Bilinear filtering required");
	F_ASSERT(pFramebuffer->GetWidth(iMipmap) == pTempFramebuffer->GetWidth(iTempMipmap));
	F_ASSERT(pFramebuffer->GetHeight(iMipmap) == pTempFramebuffer->GetHeight(iTempMipmap));

	const fp32 q = 2.5f;
	const fp32 WeightSum = Gaussian(0, q) + 2 * Gaussian(1, q) + 2 * Gaussian(2, q) + 2 * Gaussian(3, q) + 2 * Gaussian(4, q) + 2 * Gaussian(5, q) + 2 * Gaussian(6, q);
	fp32 Weights[7];

	for (int i = 0; i < 7; i++)
		Weights[i] = Gaussian((fp32)i, q) / WeightSum;

	const int Width = pFramebuffer->GetWidth(iMipmap);
	const int Height = pFramebuffer->GetHeight(iMipmap);

	const fp32 WidthRcp = 1.0f / Width;
	const fp32 HeightRcp = 1.0f / Height;

	const fp32 Offset0 = 1.0f + Weights[2] / (Weights[2] + Weights[1]);
	const fp32 Offset1 = 3.0f + Weights[4] / (Weights[4] + Weights[3]);
	const fp32 Offset2 = 5.0f + Weights[6] / (Weights[6] + Weights[5]);

	const fp32 OffsetX0 = Offset0 * WidthRcp;
	const fp32 OffsetX1 = Offset1 * WidthRcp;
	const fp32 OffsetX2 = Offset2 * WidthRcp;
	const fp32 OffsetY0 = Offset0 * HeightRcp;
	const fp32 OffsetY1 = Offset1 * HeightRcp;
	const fp32 OffsetY2 = Offset2 * HeightRcp;

	vec4 SampleWeights(Weights[0], Weights[1] + Weights[2], Weights[3] + Weights[4], Weights[5] + Weights[6]);

	UProgramConstants_GaussianBlur* pParams = pRC->Alloc<UProgramConstants_GaussianBlur>();
	FGpuBuffer* pCB = pRC->AllocBuffer(F_GPU_BUFFER_CONSTANT, sizeof(*pParams), pParams);
	pParams->m_Weights = SampleWeights;
	pParams->m_Samples0 = vec2(OffsetX0, OffsetY0);
	pParams->m_Samples1 = vec2(OffsetX1, OffsetY1);
	pParams->m_Samples2 = vec2(OffsetX2, OffsetY2);
	pParams->m_MipmapVertical = (fp32)iTempMipmap;
	pParams->m_MipmapHorizontal = (fp32)iMipmap;

	// Blur horizontally
	{
		FGpuAttrib* pAttrib = pRC->AllocAttrib();
		pAttrib->SetZTest(F_GPU_TEST_ALWAYS);
		pAttrib->SetZWrite(false);
		pAttrib->SetTexture(0, pFramebuffer->GetColorAttachment(0));
		pAttrib->SetProgram("postprocess_gaussianblur13x13", 0);
		pAttrib->SetProgramConstants(0, pCB);

		pRC->AddFramebuffer(iPass, 0, pTempFramebuffer, iTempMipmap);
		pRC->AddGeometry(iPass, 0, pAttrib, m_UnitQuadGeometry.GetPtr());
	}

	// Blur vertically
	{
		FGpuAttrib* pAttrib = pRC->AllocAttrib();
		pAttrib->SetZTest(F_GPU_TEST_ALWAYS);
		pAttrib->SetZWrite(false);
		pAttrib->SetTexture(0, pTempFramebuffer->GetColorAttachment(0));
		pAttrib->SetProgram("postprocess_gaussianblur13x13", 1);
		pAttrib->SetProgramConstants(0, pCB);

		pRC->AddFramebuffer(iPass, 0, pFramebuffer, iMipmap);
		pRC->AddGeometry(iPass, 0, pAttrib, m_UnitQuadGeometry.GetPtr());
	}
}

// ----------------------------------------------------------------
// Function:	CreateCone
// Description: N/A
// ----------------------------------------------------------------
void FRenderUtil::CreateCone(fp32 Height, fp32 Radius, int nSegments, FGpuGeometry* pGeometry)
{
	F_ASSERT(nSegments > 2);

	FArray<vec3> VertexList;
	FArray<uint16> IndexList;

	VertexList.SetNum(nSegments + 2);

	for (int i = 0; i < nSegments; i++)
	{
		fp32 a = FMath::Numbers<fp32>::PI_TWO * i / nSegments;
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
	FGpuBuffer* pIB = FGpuBuffer::New();
	FGpuBuffer* pVB = FGpuBuffer::New();

	pIB->Create(F_GPU_BUFFER_INDEX, F_GPU_USAGE_STATIC, IndexList.GetByteSize());
	pIB->Update(F_GPU_LOCALDATA_COPY, IndexList.GetPtr());

	pVB->Create(F_GPU_BUFFER_VERTEX, F_GPU_USAGE_STATIC, VertexList.GetByteSize());
	pVB->Update(F_GPU_LOCALDATA_COPY, VertexList.GetPtr());

	pGeometry->Create(F_GPU_PRIMITIVE_TRIANGLE_LIST, pVB, pIB, true, sizeof(vec3), 0, IndexList.GetNum());
	pGeometry->DeclareVertexAttrib(F_GPU_VATTRIB_POSITION, 0, 3);
}

// ----------------------------------------------------------------
// Function:	CreateSphere
// Description: N/A
// ----------------------------------------------------------------
void FRenderUtil::CreateSphere(fp32 Radius, int nSubdivisions, FGpuGeometry* pGeometry)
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
	FGpuBuffer* pIB = FGpuBuffer::New();
	FGpuBuffer* pVB = FGpuBuffer::New();

	pIB->Create(F_GPU_BUFFER_INDEX, F_GPU_USAGE_STATIC, TriangleList.GetByteSize());
	pIB->Update(F_GPU_LOCALDATA_COPY, TriangleList.GetPtr());

	pVB->Create(F_GPU_BUFFER_VERTEX, F_GPU_USAGE_STATIC, VertexList.GetByteSize());
	pVB->Update(F_GPU_LOCALDATA_COPY, VertexList.GetPtr());

	pGeometry->Create(F_GPU_PRIMITIVE_TRIANGLE_LIST, pVB, pIB, true, sizeof(vec3), 0, 3 * TriangleList.GetNum());
	pGeometry->DeclareVertexAttrib(F_GPU_VATTRIB_POSITION, 0, 3);
}

// ----------------------------------------------------------------
// Function:	CreateRectangle
// Description: N/A
// ----------------------------------------------------------------
void FRenderUtil::CreateRectangle(fp32 SizeX, fp32 SizeZ, FGpuGeometry* pGeometry)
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
	FGpuBuffer* pIB = FGpuBuffer::New();
	FGpuBuffer* pVB = FGpuBuffer::New();

	pIB->Create(F_GPU_BUFFER_INDEX, F_GPU_USAGE_STATIC, sizeof aIndices);
	pIB->Update(F_GPU_LOCALDATA_COPY, aIndices);

	pVB->Create(F_GPU_BUFFER_VERTEX, F_GPU_USAGE_STATIC, sizeof aVertices);
	pVB->Update(F_GPU_LOCALDATA_COPY, aVertices);

	pGeometry->Create(F_GPU_PRIMITIVE_TRIANGLE_LIST, pVB, pIB, true, sizeof(vec3), 0, 12);
	pGeometry->DeclareVertexAttrib(F_GPU_VATTRIB_POSITION, 0, 3);
}

// ----------------------------------------------------------------
// Function:	CreateDynamicBillboard
// Description: N/A
// ----------------------------------------------------------------
FGpuGeometry* FRenderUtil::CreateDynamicBillboard(FRenderContext* pRC, const vec3& Position, fp32 Size, int Flags)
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
	FGpuBuffer* pIB = pRC->AllocBuffer(F_GPU_BUFFER_INDEX, IBSize, pI);
	FGpuBuffer* pVB = pRC->AllocBuffer(F_GPU_BUFFER_VERTEX, VBSize, pV);
	FGpuGeometry* pGeometry = pRC->AllocGeometry();

	pGeometry->Create(F_GPU_PRIMITIVE_TRIANGLE_STRIP, pVB, pIB, false, sizeof(LBillboardVertex), 0, 4);
	pGeometry->DeclareVertexAttrib(F_GPU_VATTRIB_TEXCOORD0, 0, 2);
	pGeometry->DeclareVertexAttrib(F_GPU_VATTRIB_POSITION, 8, 3);

	return pGeometry;
}
