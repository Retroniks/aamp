// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: boundbox.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include "vec3.h"
#include "mat4.h"

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FBoundBox
// Description: Axis-aligned bounding box
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FBoundBox
{
public:
	FBoundBox();
	FBoundBox(const vec3* pP, int nP);
	FBoundBox(const vec3& Min, const vec3& Max);

	void			Clear();
	void			Union(const vec3& P);
	void			Union(const vec3* pP, int nP);
	void			Union(const FBoundBox&);
	void			Translate(const vec3&);
	void			Enlarge(fp32 Amount);

	bool			OverlapsPoint(const vec3& Point) const;
	bool			OverlapsTriangle(const class FTriangle& Triangle) const;
	bool			OverlapsRay(const class FLineSegment& Ray) const;
	bool			OverlapsSphere(const class FSphere&) const;
	bool			OverlapsBoundBox(const FBoundBox& BoundBox) const;

	bool			EnclosesTriangle(const class FTriangle& Triangle) const;
	bool			EnclosesBoundBox(const FBoundBox& BoundBox) const;

	FBoundBox		Transform(const mat4&) const;

	void			GetCorners(vec3 pPoints[8]) const;
	vec3			GetCenter() const { return (m_Min + m_Max) * 0.5f; }
	vec3			GetExtent() const { return m_Max - GetCenter(); }
	const vec3&		GetMin() const { return m_Min; }
	const vec3&		GetMax() const { return m_Max; }

private:
	vec3			m_Min;
	vec3			m_Max;
};
