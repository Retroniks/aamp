// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: plane.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include "vec3.h"
#include "vec4.h"

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FPlane
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FPlane
{
public:
	enum LPlaneClassification
	{
		PLANECLASS_COPLANAR,
		PLANECLASS_PARALLEL,
		PLANECLASS_CUTS,
	};

	enum EObjectClassification
	{
		CLASS_INFRONT,
		CLASS_BEHIND,
		CLASS_INSIDE,
		CLASS_OUTSIDE,
		CLASS_CUTS
	};

	// Construct invalid plane
	FPlane() { }
	// Construct a copy
	FPlane(const vec4& Plane) : m_PlaneCoeff(Plane) { }
	// Construct from coefficients
	FPlane(fp32 a, fp32 b, fp32 c, fp32 d);
	// Construct from point and normal
	FPlane(const vec3& Point, const vec3& Normal);
	// Construct from three points
	FPlane(const vec3& v0, const vec3& v1, const vec3& v2);

	// Classify another plane
	LPlaneClassification Classify(const FPlane& Plane) const;
	// Classify a point
	EObjectClassification Classify(const vec3& Point) const;
	// Classify a triangle
	EObjectClassification Classify(const class FTriangle& Triangle) const;
	// Classify a bounding box
	EObjectClassification Classify(const class FBoundBox& BoundBox) const;

	// Flip normal
	void Flip();

	// Returns normal
	vec3 GetNormal() const { return m_PlaneCoeff.GetVec3(); }
	// Returns the distance to the origin
	fp32 GetDistance() const { return m_PlaneCoeff.w; }
	// Returns the distance to the specified point
	fp32 GetDistance(const vec3& Point) const { return Dot(m_PlaneCoeff, vec4(Point)); }
	// Returns the closest point on this plane to the specified point
	vec3 GetClosestPoint(const vec3& Point) const;

	// Returns the plane coefficients
	operator vec4& () { return m_PlaneCoeff; }
	// Returns the plane coefficients
	operator const vec4& () const { return m_PlaneCoeff; }
	// Returns one of the plane coefficients
	fp32 operator [] (int i) const { return m_PlaneCoeff[i]; }
	// Returns one of the plane coefficients
	fp32& operator [] (int i) { return m_PlaneCoeff[i]; }
	// Deserialize
	friend FInputStream& operator >> (FInputStream& s, FPlane& p) { return s >> p.m_PlaneCoeff; }
	// Serialize
	friend FOutputStream& operator << (FOutputStream& s, const FPlane& p) { return s << p.m_PlaneCoeff; }

public:
	vec4 m_PlaneCoeff;
};
