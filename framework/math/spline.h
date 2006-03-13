// ----------------------------------------------------------------
// File: spline.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_MATH_SPLINE
#define FRAMEWORK_MATH_SPLINE

#include <framework/func/vector.h>

namespace NMath
{
	using namespace NFramework;

	//
	// B-Spline
	//
	template <typename T>
	class TBSpline
	{
	public:
		static T Evaluate(fp32 t, const T &p0, const T &p1, const T &p2, const T &p3)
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
		static T Evaluate(fp32 t, const T &p0, const T &p1, const T &p2, const T &p3)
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

		void			AddControlPoint(const T &);
		void			Clear();
		int				NumControlPoints()												const	{ return m_ControlPoints.GetLength();				}
		T&				ControlPoint(int iControlPoint)										{ return m_ControlPoints[iControlPoint];		}
		const T&		ControlPoint(int iControlPoint)								const	{ return m_ControlPoints[iControlPoint];		}

	private:
		T				EvaluateArc(int, fp32)											const;

		TVector<T>		m_ControlPoints;
	};

	// ----------------------------------------------------------------
	// Name:		AddControlPoint
	// Description: None
	// ----------------------------------------------------------------
	template <typename TSPLINE, typename T>
	void TSpline<TSPLINE,T>::AddControlPoint(const T &ControlPoint)
	{
		m_ControlPoints.InsertLast(ControlPoint);
	}

	// ----------------------------------------------------------------
	// Name:		AddControlPoint
	// Description: None
	// ----------------------------------------------------------------
	template <typename TSPLINE, typename T>
	void TSpline<TSPLINE,T>::Clear()
	{
		m_ControlPoints.Clear();
	}

	// ----------------------------------------------------------------
	// Name:		EvaluateArc
	// Description: None
	// ----------------------------------------------------------------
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

	// ----------------------------------------------------------------
	// Name:		Evaluate
	// Description: None
	// ----------------------------------------------------------------
	template <typename TSPLINE, typename T>
	T TSpline<TSPLINE,T>::Evaluate(fp32 t) const
	{
		if (m_ControlPoints.GetLength() < 4)
			return T();

		int  i = (int)t;
		fp32 w = t - (fp32)i;

		return EvaluateArc(i, w);
	}

};


#endif
