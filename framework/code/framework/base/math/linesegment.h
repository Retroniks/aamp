// ----------------------------------------------------------------
// File: linesegment.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include "vec3.h"

template <typename T> class FMatrix4x4;

// ----------------------------------------------------------------
// Class:		FLineSegment
// Description:	N/A
// ----------------------------------------------------------------
class FLineSegment
{
public:
	FLineSegment(const vec3& Start, const vec3& End);

	// Returns a position along the line
	vec3 GetPointAt(float32 t) const; // t = [0, 1]
	// Returns the closest point the line to any other point
	vec3 GetClosestApproach(const vec3& Point) const;
	// Returns the closest points between two lines
	void GetClosestApproach(const FLineSegment& Other, vec3& p0, vec3& p1) const;

	// Returns the length of this line segment
	float32 GetLength() const { return m_Length; }
	// Returns the normalized direction of the line
	const vec3& GetDirection() const { return m_Direction; }
	// Returns the start point
	const vec3& GetStart() const { return m_Start; }
	// Returns the end point
	const vec3& GetEnd() const { return m_End; }

	// Returns a transformed lined segment
	FLineSegment GetTransformed(const class FMatrix4x4<float32>&) const;

private:
	vec3 m_Direction;
	vec3 m_Start;
	vec3 m_End;
	float32 m_Length;
};
