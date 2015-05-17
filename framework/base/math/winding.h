// ----------------------------------------------------------------
// File: winding.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/container/array.h>
#include <framework/base/math/plane.h>
#include <framework/base/math/vec3.h>
#include "geometryutil.h" // TEMP

// ----------------------------------------------------------------
// Function:	FWinding
// Description: Simple class to encapsule a convex polygon in 3D
// ----------------------------------------------------------------
template <typename T>
class FWinding
{
public:
	// Clear
	void Clear() { m_Vertices.Clear(); }
	// Add point
	void Add(const FVector3<T>&);
	// Returns the number of points
	int GetNum() const { return m_Vertices.GetNum(); }
	// Returns true if this is a valid polygon
	bool IsValid() const { return GetNum() > 2; }
	// Returns all vertices
	const FArrayPOD<FVector3<T>>& GetAll() const { return m_Vertices; }
	// Returns a point from an index
	const FVector3<T>& operator [] (int iVertex) const { return m_Vertices[iVertex]; }

	// Split
	void Split(const FPlane<T>& Plane, FWinding<T>* pFrontWinding, FWinding<T>* pBackWinding, T Epsilon = 1e-8) const;

private:
	FArrayInplace<FVector3<T>, 16, true> m_Vertices;
};

// ----------------------------------------------------------------
// Function:	Add
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
void FWinding<T>::Add(const FVector3<T>& Point)
{
	if (m_Vertices.GetNum() == 0 || m_Vertices.GetFirst() != Point && m_Vertices.GetLast() != Point)
		m_Vertices.PushBack(Point);
}

// ----------------------------------------------------------------
// Function:	Split
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
void FWinding<T>::Split(const FPlane<T>& Plane, FWinding<T>* pFrontWinding, FWinding<T>* pBackWinding, T Epsilon) const
{
	FGeometryUtil<T>::PolygonClip(Plane, m_Vertices.GetPtr(), GetNum(), pFrontWinding ? &pFrontWinding->m_Vertices : nullptr, pBackWinding ? &pBackWinding->m_Vertices : nullptr, Epsilon);
}
