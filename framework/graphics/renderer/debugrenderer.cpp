// ----------------------------------------------------------------
// File: debugrenderer.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/debug/profile.h>
#include <framework/base/math/boundbox.h>
#include <framework/base/math/vectormath.h>
#include <framework/base/types/color.h>
#include <framework/graphics/gpu/gpu_attribute.h>
#include <framework/graphics/gpu/gpu_geometry.h>
#include <framework/graphics/renderer/rendercontext.h>
#include "commonprogramconstants.h"
#include "debugrenderer.h"

// ----------------------------------------------------------------
// Function:	Clear
// Description: N/A
// ----------------------------------------------------------------
void FDebugRenderer::LWireArray::Clear()
{
	m_Indices.Clear();
	m_Vertices.Clear();
}

// ----------------------------------------------------------------
// Function:	Submit
// Description: N/A
// ----------------------------------------------------------------
void FDebugRenderer::LWireArray::Submit(FRenderContext* pRC, int iPass, bool bZTest)
{
	if (m_Vertices.IsEmpty())
		return;

	const int nIndices = m_Indices.GetNum();
	const int nVertices = m_Vertices.GetNum();
	const int nVBBytes = nVertices * sizeof(LWireVertex);
	const int nIBBytes = nIndices * 2;

	const void* pIBData = pRC->Alloc(nIBBytes, m_Indices.GetPtr());
	const void* pVBData = pRC->Alloc(nVBBytes, m_Vertices.GetPtr());
	const void* pCBData = pRC->Alloc(sizeof(mat4), &pRC->GetViewProjectionTransform());

	FGpuBuffer* pIB = pRC->AllocBuffer(F_GPU_BUFFER_INDEX, nIBBytes, pIBData);
	FGpuBuffer* pVB = pRC->AllocBuffer(F_GPU_BUFFER_VERTEX, nVBBytes, pVBData);
	FGpuBuffer* pCB = pRC->AllocBuffer(F_GPU_BUFFER_CONSTANT, sizeof(mat4), pCBData);
	FGpuAttrib* pAttrib = pRC->AllocAttrib();
	FGpuGeometry* pGeometry = pRC->AllocGeometry();

	pGeometry->Create(F_GPU_PRIMITIVE_LINE_LIST, pVB, pIB, false, sizeof(LWireVertex), 0, nIndices);
	pGeometry->DeclareVertexAttrib(F_GPU_VATTRIB_COLOR, 0, 4);
	pGeometry->DeclareVertexAttrib(F_GPU_VATTRIB_POSITION, 16, 3);

	pAttrib->SetBlendMode(F_GPU_BLENDMODE_ALPHABLEND);
	pAttrib->SetProgram("vertexcolor");
	pAttrib->SetProgramConstants(0, pCB);

	if (bZTest)
	{
		pAttrib->SetZTest(F_GPU_TEST_LESS);
		pAttrib->SetZWrite(true);
	}
	else
	{
		pAttrib->SetZTest(F_GPU_TEST_ALWAYS);
		pAttrib->SetZWrite(false);
	}

	pRC->AddGeometry(iPass, 0, pAttrib, pGeometry);

	// Clean up
	Clear();
}

// ----------------------------------------------------------------
// Function:	AddWire
// Description: N/A
// ----------------------------------------------------------------
void FDebugRenderer::LWireArray::AddWire(const vec3& a, const vec3& b, const vec4& Color)
{
	LWireVertex Vertex;
	Vertex.m_Color = Color;

	m_Indices.PushBack(uint16(m_Vertices.GetNum()));
	m_Indices.PushBack(uint16(m_Vertices.GetNum() + 1));

	Vertex.m_Position = a;
	m_Vertices.PushBack(Vertex);
	Vertex.m_Position = b;
	m_Vertices.PushBack(Vertex);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	Clear
// Description: N/A
// ----------------------------------------------------------------
void FDebugRenderer::LGeometryArray::Clear()
{
	m_Array.Clear();
}

// ----------------------------------------------------------------
// Function:	Submit
// Description: N/A
// ----------------------------------------------------------------
void FDebugRenderer::LGeometryArray::Submit(FRenderContext* pRC, int iPass, bool bZTest)
{
	if (m_Array.IsEmpty())
		return;

	for (int i = 0; i < m_Array.GetNum(); i++)
	{
		const LEntry& Entry = m_Array[i];

		FGpuProgramConstants_ConstantColor* pCBData = pRC->Alloc<FGpuProgramConstants_ConstantColor>();
		pCBData->m_ProjMat = pRC->GetViewProjectionTransform() * Entry.m_Transform;
		pCBData->m_Color = Entry.m_Color;

		FGpuBuffer* pCB = pRC->AllocBuffer(F_GPU_BUFFER_CONSTANT, sizeof(FGpuProgramConstants_ConstantColor), pCBData);
		FGpuAttrib* pAttrib = pRC->AllocAttrib();

		pAttrib->SetFaceCull(F_GPU_CULL_NONE);
		pAttrib->SetBlendMode(F_GPU_BLENDMODE_ALPHABLEND);
		pAttrib->SetRasterMode(F_GPU_RASTERMODE_WIRE);
		pAttrib->SetProgram("constantcolor");
		pAttrib->SetProgramConstants(0, pCB);
		pAttrib->SetVertexAttribUsageMask(F_GPU_VATTRIB_BIT_POSITION);

		if (bZTest)
		{
			pAttrib->SetZTest(F_GPU_TEST_LESS);
			pAttrib->SetZWrite(true);
		}
		else
		{
			pAttrib->SetZTest(F_GPU_TEST_ALWAYS);
			pAttrib->SetZWrite(false);
		}

		pRC->AddGeometry(iPass, 0, pAttrib, Entry.m_pGeometry);
	}

	// Clean up
	Clear();
}

// ----------------------------------------------------------------
// Function:	AddGeometry
// Description: N/A
// ----------------------------------------------------------------
void FDebugRenderer::LGeometryArray::AddGeometry(const mat4& Transform, const FGpuGeometry& Geometry, const vec4& Color)
{
	m_Array.Expand(1);
	LEntry& rEntry = m_Array.GetLast();
	rEntry.m_pGeometry = &Geometry;
	rEntry.m_Transform = Transform;
	rEntry.m_Color = Color;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	Submit
// Description: N/A
// ----------------------------------------------------------------
void FDebugRenderer::Submit(FRenderContext* pRC, int iPass)
{
	F_PROFILER_SCOPE();

	m_WireArrayZ.Submit(pRC, iPass, true);
	m_WireArrayNoZ.Submit(pRC, iPass, false);
	m_GeometryArrayZ.Submit(pRC, iPass, true);
	m_GeometryArrayNoZ.Submit(pRC, iPass, false);
}

// ----------------------------------------------------------------
// Function:	RenderWire
// Description: N/A
// ----------------------------------------------------------------
void FDebugRenderer::RenderWire(const vec3& a, const vec3& b, const FColor32& Color, bool bZTest)
{
	F_CRITICAL_SECTION_SCOPE(m_Mutex);

	if (bZTest)
		m_WireArrayZ.AddWire(a, b, Color);
	else
		m_WireArrayNoZ.AddWire(a, b, Color);
}

// ----------------------------------------------------------------
// Function:	RenderVector
// Description: N/A
// ----------------------------------------------------------------
void FDebugRenderer::RenderVector(const vec3& Positon, const vec3& Direction, const FColor32& Color, bool bZTest /*= true*/)
{
	vec3 EndPosition = Positon + Direction;
	vec3 NormalizedDirection = Direction;
	fp32 Length = NormalizedDirection.Normalize();

	vec3 Normal0;
	vec3 Normal1;
	FVectorMath::GetOrthonormalBasis(NormalizedDirection, Normal0, Normal1);

	Normal0 *= Length;
	Normal1 *= Length;

	RenderWire(Positon, EndPosition, Color, bZTest);
	RenderWire(EndPosition, EndPosition + 0.1f * ( Normal0 - Direction), Color, bZTest);
	RenderWire(EndPosition, EndPosition + 0.1f * (-Normal0 - Direction), Color, bZTest);
	RenderWire(EndPosition, EndPosition + 0.1f * ( Normal1 - Direction), Color, bZTest);
	RenderWire(EndPosition, EndPosition + 0.1f * (-Normal1 - Direction), Color, bZTest);
}

// ----------------------------------------------------------------
// Function:	RenderBasis
// Description: N/A
// ----------------------------------------------------------------
void FDebugRenderer::RenderBasis(const mat4& M, fp32 Size, bool bZTest)
{
	const vec3& o = M.GetTranslation();
	const vec3& x = M.GetXAxis();
	const vec3& y = M.GetYAxis();
	const vec3& z = M.GetZAxis();

	RenderWire(o, o + x * Size, FColor32(1.0f, 0.0f, 0.0f, 1.0f), bZTest);
	RenderWire(o, o + y * Size, FColor32(0.0f, 1.0f, 0.0f, 1.0f), bZTest);
	RenderWire(o, o + z * Size, FColor32(0.0f, 0.0f, 1.0f, 1.0f), bZTest);
}

// ----------------------------------------------------------------
// Function:	RenderCircle
// Description: N/A
// ----------------------------------------------------------------
void FDebugRenderer::RenderCircle(const mat4& M, fp32 Radius, int Sides, const FColor32& Color, bool bZTest)
{
	FFixedArray<vec3> Points(Sides+1);

	for (int i = 0; i < Sides; i++)
	{
		const fp32 a = FMath::Numbers<fp32>::PI_TWO * i / Sides;
		Points[i] = M * vec3(Radius * FMath::Cos(a), Radius * FMath::Sin(a), 0);
	}

	Points[Sides] = Points[0];

	for (int i = 0; i < Sides; i++)
		RenderWire(Points[i], Points[i+1], Color, bZTest);
}

// ----------------------------------------------------------------
// Function:	RenderSphere
// Description: N/A
// ----------------------------------------------------------------
void FDebugRenderer::RenderSphere(const mat4& M, fp32 Radius, int Sides, const FColor32& Color, bool bZTest)
{
	mat4 Rot;
	Rot.ConstructRotationX(FMath::Numbers<fp32>::PI_HALF);

	RenderCircle(M, Radius, Sides, Color, bZTest);
	RenderCircle(M*Rot, Radius, Sides, Color, bZTest);
}

// ----------------------------------------------------------------
// Function:	RenderBoundBox
// Description: N/A
// ----------------------------------------------------------------
void FDebugRenderer::RenderBoundBox(const FBoundBox& BoundBox, const FColor32& Color, bool bZTest)
{
	vec3 pP[8];
	BoundBox.GetCorners(pP);

	RenderWire(pP[0], pP[1], Color, bZTest);
	RenderWire(pP[1], pP[2], Color, bZTest);
	RenderWire(pP[2], pP[3], Color, bZTest);
	RenderWire(pP[3], pP[0], Color, bZTest);

	RenderWire(pP[4], pP[5], Color, bZTest);
	RenderWire(pP[5], pP[6], Color, bZTest);
	RenderWire(pP[6], pP[7], Color, bZTest);
	RenderWire(pP[7], pP[4], Color, bZTest);

	RenderWire(pP[0], pP[4], Color, bZTest);
	RenderWire(pP[1], pP[5], Color, bZTest);
	RenderWire(pP[2], pP[6], Color, bZTest);
	RenderWire(pP[3], pP[7], Color, bZTest);
}

// ----------------------------------------------------------------
// Function:	RenderWireGeometry
// Description: N/A
// ----------------------------------------------------------------
void FDebugRenderer::RenderWireGeometry(const mat4& Transform, const FGpuGeometry& Geometry, const FColor32& Color, bool bZTest)
{
	if (bZTest)
		m_GeometryArrayZ.AddGeometry(Transform, Geometry, Color);
	else
		m_GeometryArrayNoZ.AddGeometry(Transform, Geometry, Color);
}
