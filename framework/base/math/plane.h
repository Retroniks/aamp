// ----------------------------------------------------------------
// File: plane.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include "vec3.h"
#include "vec4.h"

// ----------------------------------------------------------------
// Class:		FPlane
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
class FPlane
{
public:
	enum LPlaneClassification
	{
		PLANECLASS_COPLANAR,
		PLANECLASS_PARALLEL,
		PLANECLASS_CUTS,
	};

	enum LObjectClassification
	{
		CLASS_COPLANAR,
		CLASS_INFRONT,
		CLASS_BEHIND,
		CLASS_CUTS
	};

	// Construct an invalid plane
	FPlane() { }
	// Construct a copy
	FPlane(const FVector4<T>& Coefficients) : m_Coefficients(Coefficients) { }
	// Construct from coefficients
	FPlane(T a, T b, T c, T d);
	// Construct from point and normal
	FPlane(const FVector3<T>& Point, const FVector3<T>& Normal);
	// Construct from three points
	FPlane(const FVector3<T>& v0, const FVector3<T>& v1, const FVector3<T>& v2);

	// Classify another plane
	LPlaneClassification Classify(const FPlane&) const;
	// Classify a point
	LObjectClassification Classify(const FVector3<T>& Point) const;
	// Classify a bounding box
	LObjectClassification Classify(const class FBoundBox&) const;
	// Classify a set of points
	LObjectClassification Classify(const FVector3<T>* pVertices, int nVertices, T EpsilonCoplanar, T EpsilonCut) const;

	// Flip normal
	void Flip();

	// Set plane coefficients
	void SetCoefficients(const FVector4<T>& Coefficients) { m_Coefficients = Coefficients; }
	// Returns the plane coefficients
	const FVector4<T>& GetCoefficients() const { return m_Coefficients; }
	// Returns normal
	FVector3<T> GetNormal() const { return m_Coefficients.GetXYZ(); }
	// Returns the closest point on this plane to the specified point
	FVector3<T> GetClosestPoint(const FVector3<T>& Point) const;
	// Returns the distance to the origin
	T GetDistance() const { return m_Coefficients.w; }
	// Returns the distance to the specified point
	T GetDistance(const FVector3<T>& Point) const { return FVector4<T>::Dot(m_Coefficients, FVector4<T>(Point)); }

	// Returns the plane coefficients
	operator FVector4<T>& () { return m_Coefficients; }
	// Returns the plane coefficients
	operator const FVector4<T>& () const { return m_Coefficients; }
	// Returns one of the plane coefficients
	T operator [] (int i) const { return m_Coefficients[i]; }
	// Returns one of the plane coefficients
	T& operator [] (int i) { return m_Coefficients[i]; }
	// Deserialize
	friend FInputStream& operator >> (FInputStream& s, FPlane& p) { return s >> p.m_Coefficients; }
	// Serialize
	friend FOutputStream& operator << (FOutputStream& s, const FPlane& p) { return s << p.m_Coefficients; }

private:
	FVector4<T> m_Coefficients;
};

#include "plane.inl"
