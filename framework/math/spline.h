// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: spline.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_SPLINE_H
#define FRAMEWORK_SPLINE_H

#include <framework/base/array.h>
#include <framework/math/vec3.h>

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FSplineRN
// Description: Rounded Non-Uniform Spline (Game Programming Gems 4)
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FSplineRN
{
	struct LNode
	{
		vec3 m_Position;
		vec3 m_Velocity;
		fp32 m_Distance;
	};

public:
	FSplineRN() : m_MaxDistance(0.0f) { }
	~FSplineRN() { }

	void Begin();
	void AddNode(const vec3& Position);
	void End();

	vec3 Evaluate(fp32 Time);
	void Evaluate(fp32 Time, vec3* pPosition, vec3* pTangent);

	int GetNumNodes() const { return m_Nodes.GetSize(); }
	fp32 GetApproxLength() const { return m_MaxDistance; }

private:
	vec3 GetStartVelocity(int iNode);
	vec3 GetEndVelocity(int iNode);

	FArrayPOD<LNode> m_Nodes;
	fp32 m_MaxDistance;
};

#if 0
#include <framework/func/vector.h>

//
// B-Spline
//
template <typename T>
class TBSpline
{
public:
	static T Evaluate(fp32 t, const T& p0, const T& p1, const T& p2, const T& p3)
	{
		fp32 t2 = t * t;
		fp32 t3 = t2 * t;
		fp32 k1 = 1.0f - 3.0f * t + 3.0f * t2 - t3;
		fp32 k2 = 4.0f - 6.0f * t2 + 3.0f * t3;
		fp32 k3 = 1.0f + 3.0f * t + 3.0f * t2 - 3.0f * t3;

		return (1.0f / 6.0f) * (k1 * p0 + k2 * p1 + k3 * p2 + t3 * p3);
	}
};

//
// Catmull-Rom Spline
//
template <typename T>
class TCatmullRomSpline
{
public:
	static T Evaluate(fp32 t, const T& p0, const T& p1, const T& p2, const T& p3)
	{
		fp32 t2 = t * t;
		fp32 t3 = t2 * t;

		return 0.5f * (	2 * p1 +
		                (-p0 + p2) * t +
		                (2 * p0  - 5 * p1 +
		                 4 * p2 - p3) * t2 +
		                (-p0 + 3 * p1 -
		                 3 * p2 + p3) * t3);

	}
};

//
// Spline Container
//
template <typename TSPLINE, typename T>
class TSpline
{
public:
	T				Evaluate(fp32)													const;

	void			AddControlPoint(const T&);
	void			Clear();
	int				GetNumControlPoints()											const	{ return m_ControlPoints.GetLength(); }
	const T&		GetControlPoint(int i)											const	{ return m_ControlPoints[i]; }
	T&				GetControlPoint(int i)													{ return m_ControlPoints[i]; }

private:
	T				EvaluateArc(int, fp32)											const;

	TVector<T>		m_ControlPoints;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AddControlPoint
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename TSPLINE, typename T>
void TSpline<TSPLINE,T>::AddControlPoint(const T& ControlPoint)
{
	m_ControlPoints.PushBack(ControlPoint);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AddControlPoint
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename TSPLINE, typename T>
void TSpline<TSPLINE,T>::Clear()
{
	m_ControlPoints.Clear();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	EvaluateArc
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename TSPLINE, typename T>
T TSpline<TSPLINE,T>::EvaluateArc(int Arc, fp32 t) const
{
	int Len = m_ControlPoints.GetLength();

	return TSPLINE::Evaluate(t,
	                         m_ControlPoints[Wrap(Arc - 1, Len)],
	                         m_ControlPoints[Wrap(Arc,     Len)],
	                         m_ControlPoints[Wrap(Arc + 1, Len)],
	                         m_ControlPoints[Wrap(Arc + 2, Len)]);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Evaluate
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename TSPLINE, typename T>
T TSpline<TSPLINE,T>::Evaluate(fp32 t) const
{
	if (m_ControlPoints.GetLength() < 4)
		return T();

	int  i = (int)t;
	fp32 w = t - (fp32)i;

	return EvaluateArc(i, w);
}
#endif

#endif
