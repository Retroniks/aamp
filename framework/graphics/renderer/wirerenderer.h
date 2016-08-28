// ----------------------------------------------------------------
// File: wirerenderer.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/math/vec3.h>
#include <framework/base/math/mat4.h>
#include <framework/base/container/array.h>
#include <framework/base/concurrency/mutex.h>

class FColor32;
class FBoundBox;
class FGpuGeometry;
class FRenderContext;

// ----------------------------------------------------------------
// Class:		FWireRenderer
// Description: N/A
// ----------------------------------------------------------------
class FWireRenderer
{
	struct F_ALIGN(16) LWireVertex
	{
	    vec4 m_Color;
	    vec3 m_Position;
	};

	class LWireArray
	{
	public:
		void Clear();
		void Submit(FRenderContext*, int iPass, bool bZTest);
		void AddWire(const vec3& a, const vec3& b, const vec4& Color);

	private:
		FArrayPOD<LWireVertex> m_Vertices;
		FArrayPOD<uint16> m_Indices;
	};

	class LGeometryArray
	{
		struct LEntry
		{
			const FGpuGeometry* m_pGeometry;
			mat4 m_Transform;
			vec4 m_Color;
		};

	public:
		void Clear();
		void Submit(FRenderContext*, int iPass, bool bZTest);
		void AddGeometry(const mat4&, const FGpuGeometry&, const vec4& Color);

	private:
		FArrayPOD<LEntry> m_Array;
	};

public:
	// Submit everything to render context
	void Submit(FRenderContext*, int iPass);

	// Submit a wire in world space
	void RenderWire(const vec3& a, const vec3& b, const FColor32& Color, bool bZTest = true);
	// Submit a vector in world space
	void RenderVector(const vec3& Positon, const vec3& Direction, const FColor32& Color, bool bZTest = true);
	// Submit basis vectors
	void RenderBasis(const mat4&, fp32 Size, bool bZTest = true);
	// Submit a circle around the Z axis
	void RenderCircle(const mat4&, fp32 Radius, int Sides, const FColor32& Color, bool bZTest = true);
	// Submit a matrix as lines
	void RenderSphere(const mat4&, fp32 Radius, int Sides, const FColor32& Color, bool bZTest = true);
	// Submit an axis-aligned bound box
	void RenderBoundBox(const FBoundBox&, const FColor32& Color, bool bZTest = true);
	// Submit geometry as wires
	void RenderWireGeometry(const mat4&, const FGpuGeometry&, const FColor32& Color, bool bZTest = true);

private:
	LWireArray m_WireArrayZ;
	LWireArray m_WireArrayNoZ;
	LGeometryArray m_GeometryArrayZ;
	LGeometryArray m_GeometryArrayNoZ;
	FMutex m_Mutex;
};
