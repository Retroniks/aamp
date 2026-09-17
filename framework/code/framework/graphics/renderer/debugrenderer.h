// ----------------------------------------------------------------
// File: debugrenderer.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/types/color.h>
#include <framework/base/math/vec3.h>
#include <framework/base/math/mat4.h>
#include <framework/base/container/array.h>
#include <framework/base/concurrency/mutex.h>
#include <framework/graphics/gpu/gpu_geometry.h>

class FBoundBox;
class FRenderContext;

// ----------------------------------------------------------------
// Class:		FDebugRenderer
// Description:	N/A
// ----------------------------------------------------------------
class FDebugRenderer
{
	struct LWireVertex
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
		FArray<LWireVertex> m_Vertices;
		FArray<uint16> m_Indices;
	};

	class LGeometryArray
	{
		struct LEntry
		{
			mat4 m_Transform;
			vec4 m_Color;
			FGpuGeometry m_Geometry;
		};

	public:
		void Clear();
		void Submit(FRenderContext*, int iPass, bool bZTest);
		void AddGeometry(const mat4&, const FGpuGeometry&, const vec4& Color);

	private:
		FArray<LEntry> m_Array;
	};

public:
	// Submit everything to render context
	void Submit(FRenderContext*, int iPass);

	// Submit a wire in world space
	void RenderWire(const vec3& a, const vec3& b, const FColor32& Color, bool bZTest = true);
	// Submit a vector in world space
	void RenderVector(const vec3& Positon, const vec3& Direction, const FColor32& Color, bool bZTest = true);
	// Submit basis vectors
	void RenderBasis(const mat4&, float32 Size, bool bZTest = true);
	// Submit a circle around the Z axis
	void RenderCircle(const mat4&, float32 Radius, int Sides, const FColor32& Color, bool bZTest = true);
	// Submit a matrix as lines
	void RenderSphere(const mat4&, float32 Radius, int Sides, const FColor32& Color, bool bZTest = true);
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
