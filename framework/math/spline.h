// ----------------------------------------------------------------
// File: spline.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef _MATH_SPLINE_
#define _MATH_SPLINE_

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
		static T Evaluate(fp32 _t, const T &_P0, const T &_P1, const T &_P2, const T &_P3)
		{
			fp32 t2 = _t * _t;
			fp32 t3 = _t * _t * _t;
			fp32 k1 = 1.0f - 3.0f * _t + 3.0f * t2 - t3;
			fp32 k2 = 4.0f - 6.0f * t2 + 3.0f * t3;
			fp32 k3 = 1.0f + 3.0f * _t + 3.0f * t2 - 3.0f * t3;

			return (1.0f / 6.0f) * (k1 * _P0 + k2 * _P1 + k3 * _P2 + t3 * _P3);
		}
	};

	//
	// Catmull-Rom Spline
	//
	template <typename T>
	class TCatmullRomSpline
	{
	public:
		static T Evaluate(fp32 _t, const T &_P0, const T &_P1, const T &_P2, const T &_P3)
		{
			fp32 t2 = _t * _t;
			fp32 t3 = _t * _t * _t;

			return 0.5f * (	2 * _P1 + 
							(-_P0 + _P2) * _t +
							(2 * _P0  - 5 * _P1 +
							4 * _P2 - _P3) * t2 +
							(-_P0 + 3 * _P1 -
							3 * _P2 + _P3) * t3);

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
		int				NumControlPoints()												const	{ return m_ControlPoints.Length();				}
		T&				ControlPoint(int _iControlPoint)										{ return m_ControlPoints[_iControlPoint];		}
		const T&		ControlPoint(int _iControlPoint)								const	{ return m_ControlPoints[_iControlPoint];		}

	private:
		T				EvaluateArc(int, fp32)											const;

		TVector<T>		m_ControlPoints;
	};

	// ----------------------------------------------------------------
	// Name:		AddControlPoint
	// Description: None
	// ----------------------------------------------------------------
	template <typename TSPLINE, typename T>
	void TSpline<TSPLINE,T>::AddControlPoint(const T &_ControlPoint)
	{
		m_ControlPoints.InsertLast(_ControlPoint);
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
	T TSpline<TSPLINE,T>::EvaluateArc(int _Arc, fp32 _t) const
	{
		int Len = m_ControlPoints.Length();

		return TSPLINE::Evaluate(_t,
								m_ControlPoints[Wrap(_Arc - 1, Len)],
								m_ControlPoints[Wrap(_Arc,     Len)],
								m_ControlPoints[Wrap(_Arc + 1, Len)],
								m_ControlPoints[Wrap(_Arc + 2, Len)]);
	}

	// ----------------------------------------------------------------
	// Name:		Evaluate
	// Description: None
	// ----------------------------------------------------------------
	template <typename TSPLINE, typename T>
	T TSpline<TSPLINE,T>::Evaluate(fp32 t) const
	{
		if (m_ControlPoints.Length() < 4)
			return T();

		int  i = (int)t;
		fp32 w = t - (fp32)i;

		return EvaluateArc(i, w);
	}

};


#endif
