// ----------------------------------------------------------------
// File: plane.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include "vec3.h"
#include "vec4.h"

class FReader;
class FWriter;

// ----------------------------------------------------------------
// Class:		FPlane
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
class alignas(16) FPlane
{
public:
	enum class LPlaneClassification
	{
		COPLANAR,
		PARALLEL,
		CUTS,
	};

	enum class LObjectClassification
	{
		COPLANAR,
		INFRONT,
		BEHIND,
		CUTS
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
	// Typecast a plane of another type
	template <class T2> explicit FPlane(const FPlane<T2>& Plane) { m_Coefficients = FVector4<T>(Plane.GetCoefficients()); }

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
	// Project point on plane
	FVector3<T> ProjectPoint(const FVector3<T>&) const;

	// Set plane coefficients
	void SetCoefficients(const FVector4<T>& Coefficients) { m_Coefficients = Coefficients; }
	// Returns the plane coefficients
	F_INLINE const FVector4<T>& GetCoefficients() const { return m_Coefficients; }
	// Returns the plane normal
	FVector3<T> GetNormal() const { return FVector4<T>::ToVector3(m_Coefficients); }
	// Returns the closest point on this plane to the specified point
	FVector3<T> GetClosestPoint(const FVector3<T>& Point) const;
	// Returns an arbitrary point on the plane
	FVector3<T> GetArbitraryPoint() const { return FVector4<T>::ToVector3(m_Coefficients) * -m_Coefficients.w; }
	// Returns the distance to the origin
	T GetDistance() const { return m_Coefficients.w; }
	// Returns the distance to the specified point
	T GetDistanceTo(const FVector3<T>& Point) const { return FVector4<T>::Dot4(m_Coefficients, FVector4<T>::ConstructPoint(Point)); }

	// Returns one of the plane coefficients
	T operator [] (int i) const { return m_Coefficients[i]; }
	// Returns one of the plane coefficients
	T& operator [] (int i) { return m_Coefficients[i]; }

	// Deserialize
	template <typename T2> friend FReader& operator >> (FReader&, FPlane<T2>&);
	// Serialize
	template <typename T2> friend FWriter& operator << (FWriter&, const FPlane<T2>&);

private:
	FVector4<T> m_Coefficients;
};

#include "plane.inl"
