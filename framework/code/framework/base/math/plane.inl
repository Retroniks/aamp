// ----------------------------------------------------------------
// File: plane.inl
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include "boundbox.h"
#include "plane.h"

// ----------------------------------------------------------------
// Function:	FPlane
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
FPlane<T>::FPlane(T a, T b, T c, T d)
{
	m_Coefficients = FVector4<T>(a, b, c, d) / FVector3<T>::Length({a, b, c});
}

// ----------------------------------------------------------------
// Function:	FPlane
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
FPlane<T>::FPlane(const FVector3<T>& Point, const FVector3<T>& Normal)
{
	F_ASSERT(FVector3<T>::IsNormalized(Normal));

	m_Coefficients.x = Normal.x;
	m_Coefficients.y = Normal.y;
	m_Coefficients.z = Normal.z;
	m_Coefficients.w = -FVector3<T>::Dot(Normal, Point);
}

// ----------------------------------------------------------------
// Function:	FPlane
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
FPlane<T>::FPlane(const FVector3<T>& v0, const FVector3<T>& v1, const FVector3<T>& v2)
{
	const FVector3<T> n = FVector3<T>::Normalize(FVector3<T>::Cross(v1 - v0, v2 - v0));

	m_Coefficients.x = n.x;
	m_Coefficients.y = n.y;
	m_Coefficients.z = n.z;
	m_Coefficients.w = -FVector3<T>::Dot(n, v0);
}

// ----------------------------------------------------------------
// Function:	Flip
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
void FPlane<T>::Flip()
{
	m_Coefficients = -m_Coefficients;
}

// ----------------------------------------------------------------
// Function:	ProjectPoint
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
FVector3<T> FPlane<T>::ProjectPoint(const FVector3<T>& Point) const
{
	return Point - FVector4<T>::ToVector3(m_Coefficients) * GetDistanceTo(Point);
}

// ----------------------------------------------------------------
// Function:	Classify
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
typename FPlane<T>::LPlaneClassification FPlane<T>::Classify(const FPlane<T>& Plane) const
{
	if (GetNormal() == Plane.GetNormal())
	{
		if (GetDistance() == Plane.GetDistance())
			return LPlaneClassification::COPLANAR;
		else
			return LPlaneClassification::PARALLEL;
	}

	return LPlaneClassification::CUTS;
}

// ----------------------------------------------------------------
// Function:	Classify
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
typename FPlane<T>::LObjectClassification FPlane<T>::Classify(const FVector3<T>& Point) const
{
	const T Distance = GetDistanceTo(Point);

	if (Distance >= 0)
		return LObjectClassification::INFRONT;
	else
		return LObjectClassification::BEHIND;
}

// ----------------------------------------------------------------
// Function:	Classify
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
typename FPlane<T>::LObjectClassification FPlane<T>::Classify(const FBoundBox& BoundBox) const
{
	FVector3<T> v[8];
	BoundBox.GetCorners(v);

	int nPositive = 0;
	int nNegative = 0;

	for (int i = 0; i < 8; i++)
	{
		LObjectClassification Class = Classify(v[i]);

		if (Class == LObjectClassification::INFRONT)
			nPositive++;
		else
			nNegative++;
	}

	if (nPositive > 0 && nNegative == 0)
		return LObjectClassification::INFRONT;
	else if (nPositive == 0 && nNegative > 0)
		return LObjectClassification::BEHIND;
	else
		return LObjectClassification::CUTS;
}

// ----------------------------------------------------------------
// Function:	Classify
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
typename FPlane<T>::LObjectClassification FPlane<T>::Classify(const FVector3<T>* pVertices, int nVertices, T EpsilonCoplanar, T EpsilonCut) const
{
	// Get min/max distance to the plane
	int nPositive = 0;
	T MaxDPos = 0.0;
	T MaxDNeg = 0.0;

	for (int i = 0; i < nVertices; i++)
	{
		const T d = GetDistanceTo(pVertices[i]);

		if (d >= 0.0)
			nPositive++;
		if (d > MaxDPos)
			MaxDPos = d;
		if (-d > MaxDNeg)
			MaxDNeg = -d;
	}

	// Check if coplanar
	if (MaxDNeg < EpsilonCoplanar && MaxDPos < EpsilonCoplanar)
		return LObjectClassification::COPLANAR;

	// Check if infront or behind
	if (nPositive == nVertices)
		return LObjectClassification::INFRONT;
	else if (nPositive == 0)
		return LObjectClassification::BEHIND;

	// The polygon cuts the plane
	if (MaxDPos > MaxDNeg && MaxDNeg < EpsilonCut)
		return LObjectClassification::INFRONT;
	else if (MaxDNeg > MaxDPos && MaxDPos < EpsilonCut)
		return LObjectClassification::BEHIND;
	else
		return LObjectClassification::CUTS;
}

// ----------------------------------------------------------------
// Function:	GetClosestPoint
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
FVector3<T> FPlane<T>::GetClosestPoint(const FVector3<T>& Point) const
{
	const FVector3<T> n = FVector4<T>::ToVector3(m_Coefficients);
	return Point - n * FVector3<T>::Dot(n, Point) - n * GetDistance();
}
