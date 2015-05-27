// ----------------------------------------------------------------
// File: winding.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/container/array.h>
#include <framework/base/math/plane.h>
#include <framework/base/math/vec3.h>

// ----------------------------------------------------------------
// Function:	FWinding
// Description: Simple class to encapsule a convex polygon in 3D
// ----------------------------------------------------------------
template <typename T>
class FWinding
{
public:
	// Create empty winding
	FWinding() { }
	// Create copy of another winding
	FWinding(const FWinding<T>& Other) { m_Vertices = Other.m_Vertices; }
	// Typecast a winding of another type
	template <typename T2> FWinding(const FWinding<T2>&);

	// Clear
	void Clear() { m_Vertices.Clear(); }
	// Add vertex
	void Add(const FVector3<T>&);
	// Set number of vertices
	void SetNum(int nVertices) { m_Vertices.SetNum(nVertices); }
	// Returns the number of vertices
	int GetNum() const { return m_Vertices.GetNum(); }
	// Returns true if this is a valid polygon
	bool IsValid() const { return GetNum() > 2; }
	// Returns a pointer to the first vertex
	const FVector3<T>* GetPtr() const { return m_Vertices.GetPtr(); }
	// Returns all vertices
	const FArrayPOD<FVector3<T>>& GetAll() const { return m_Vertices; }
	// Returns a vertex from an index
	FVector3<T>& operator [] (int iVertex) { return m_Vertices[iVertex]; }
	// Returns a vertex from an index
	const FVector3<T>& operator [] (int iVertex) const { return m_Vertices[iVertex]; }

	// Split
	void Split(const FPlane<T>& Plane, FWinding<T>* pFrontWinding, FWinding<T>* pBackWinding, T Epsilon = 1e-10) const;

	// Deserialize
	template <typename T2> friend FInputStream& operator >> (FInputStream&, FWinding<T2>&);
	// Serialize
	template <typename T2> friend FOutputStream& operator << (FOutputStream&, const FWinding<T2>&);

private:
	FArrayInplace<FVector3<T>, 32, true> m_Vertices;
};

// ----------------------------------------------------------------
// Function:	FWinding
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
template <typename T2>
FWinding<T>::FWinding(const FWinding<T2>& Other)
{
	m_Vertices.SetNum(Other.GetNum());

	for (int i = 0; i < Other.GetNum(); i++)
		m_Vertices[i] = FVector3<T>(Other[i]);
}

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
	F_ASSERT(IsValid());

	const int nVertices = m_Vertices.GetNum();
	const FVector4<T>& ClipPlaneCoff = Plane.GetCoefficients();
	const FVector3<T> EpsilonClip = Plane.GetNormal() * Epsilon;

	if (pFrontWinding)
		pFrontWinding->Clear();
	if (pBackWinding)
		pBackWinding->Clear();

	FArrayInplacePOD<T, 32, true> VertexDistances;
	VertexDistances.SetNum(nVertices);

	for (int i = 0; i < nVertices; i++)
		VertexDistances[i] = FVector4<T>::Dot4(ClipPlaneCoff, FVector4<T>(m_Vertices[i]));

	// Clip edges
	for (int i = 0; i < nVertices; i++)
	{
		const int i0 = i;
		const int i1 = (i + 1) % nVertices;

		// Edge In Front
		if (VertexDistances[i0] >= 0 && VertexDistances[i1] >= 0)
		{
			if (pFrontWinding)
			{
				pFrontWinding->Add(m_Vertices[i0]);
				pFrontWinding->Add(m_Vertices[i1]);
			}
		}
		// Edge Behind
		else if (VertexDistances[i0] < 0 && VertexDistances[i1] < 0)
		{
			if (pBackWinding)
			{
				pBackWinding->Add(m_Vertices[i0]);
				pBackWinding->Add(m_Vertices[i1]);
			}
		}
		// Edge Cuts
		else
		{
			if (VertexDistances[i0] >= 0)
			{
				if (pFrontWinding)
					pFrontWinding->Add(m_Vertices[i0]);
			}
			else
			{
				if (pBackWinding)
					pBackWinding->Add(m_Vertices[i0]);
			}

			const FVector3<T> Edge = m_Vertices[i1] - m_Vertices[i0];
			const T Numerator = -FVector4<T>::Dot4(ClipPlaneCoff, FVector4<T>(m_Vertices[i0]));
			const T Denominator =  FVector4<T>::Dot4(ClipPlaneCoff, FVector4<T>(Edge, 0));
			const FVector3<T> p = m_Vertices[i0] + Edge * Numerator / Denominator;

			if (pFrontWinding)
				pFrontWinding->Add(p + EpsilonClip);
			if (pBackWinding)
				pBackWinding->Add(p - EpsilonClip);
		}
	}

	//if (pPositiveWinding.GetNum() < 3)
	//	pPositiveWinding.Invalidate();
	//if (pNegativeWinding.GetNum() < 3)
	//	pNegativeWinding.Invalidate();

#ifdef F_ENABLE_ASSERT
	if (pFrontWinding)
	{
//		F_ASSERT(pPositiveWinding.GetNum() == 0 || pPositiveWinding.GetNum() > 2);
		for (int i = pFrontWinding->GetNum(); i--;)
			F_ASSERT(FVector4<T>::Dot4(ClipPlaneCoff, FVector4<T>((*pFrontWinding)[i])) >= 0);
	}
	if (pBackWinding)
	{
//		F_ASSERT(pNegativeWinding.GetNum() == 0 || pNegativeWinding.GetNum() > 2);
		for (int i = pBackWinding->GetNum(); i--;)
			F_ASSERT(FVector4<T>::Dot4(ClipPlaneCoff, FVector4<T>((*pBackWinding)[i])) < 0);
	}
#endif
}
