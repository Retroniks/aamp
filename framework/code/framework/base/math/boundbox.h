// ----------------------------------------------------------------
// File: boundbox.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include "vec3.h"
#include "mat4.h"

// ----------------------------------------------------------------
// Class:		FBoundBox
// Description:	Axis-aligned bounding box
// ----------------------------------------------------------------
class FBoundBox
{
public:
	// Construct invalid bound box
	FBoundBox();
	// Construct from point cloud
	FBoundBox(const vec3* pP, int nP);
	// Construct from min and max points
	FBoundBox(const vec3& Min, const vec3& Max);

	// Make the rect invalid by settings min and max to inf and -inf respectively
	void Invalidate();
	// Modifies this to be the union of itself and the specified point
	void Union(const vec3& P);
	// Modifies this to be the union of itself and the specified point cloud
	void Union(const vec3* pP, int nP);
	// Modifies this to be the union of itself and the specified box
	void Union(const FBoundBox&);
	// Translates this box
	void Translate(const vec3&);
	// Enlarges this box uniformly
	void Enlarge(float32 Amount);

	// Returns true if this box overlaps the specified point
	bool OverlapsPoint(const vec3& Point) const;
	// Returns true if this box overlaps the specified triangle
	bool OverlapsTriangle(const class FTriangle& Triangle) const;
	// Returns true if this box overlaps the specified sphere
	bool OverlapsSphere(const class FSphere&) const;
	// Returns true if this box overlaps the specified box
	bool OverlapsBoundBox(const FBoundBox& BoundBox) const;

	// Returns true if this box completely encloses the specified triangle
	bool EnclosesTriangle(const class FTriangle& Triangle) const;
	// Returns true if this box completely encloses the specified box
	bool EnclosesBoundBox(const FBoundBox& BoundBox) const;

	// Transform corner vertices and set this box to be the bounds of the transformed vertices
	FBoundBox GetTransformed(const mat4&) const;

	// Returns true if the volume is above zero
	bool IsValid() const { vec3 d = m_Max - m_Min; return d.x > 0.0f && d.y > 0.0f && d.z > 0.0f; }
	// Returns the eight corner vertices
	void GetCorners(vec3 pPoints[8]) const;
	// Returns the center point
	vec3 GetCenter() const { return (m_Min + m_Max) * 0.5f; }
	// Returns the extents in three directions from the center
	vec3 GetExtent() const { return m_Max - GetCenter(); }
	// Returns the min coordinates
	const vec3& GetMin() const { return m_Min; }
	// Returns the max coordinates
	const vec3& GetMax() const { return m_Max; }

private:
	vec3 m_Min;
	vec3 m_Max;
};
