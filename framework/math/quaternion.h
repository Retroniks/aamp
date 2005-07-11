// ----------------------------------------------------------------
// File: quaternion.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef _MATH_QUATERNION_
#define _MATH_QUATERNION_

#include <foo/base/base.h>
#include <foo/base/math.h>
#include "vector3.h"
#include "matrix3.h"

namespace NMath
{

	//
	// Quaternion
	//
	template <class T>
	class TQuaternion
	{
	public:
		//
		TQuaternion()
		{
			w = 1;
		}

		//
		TQuaternion(fp32 _x, fp32 _y, fp32 _z, fp32 _w)
		{
			xyz = TVector3<T>(_x,_y,_z);
			w = _w;
		}

		//
		TQuaternion(const TVector3<T> &_Vector, fp32 _w)
		{
			xyz = _Vector;
			w = _w;
		}

		//
		TQuaternion operator + (const TQuaternion &_Q) const { return TQuaternion(xyz + _Q.xyz, w + _Q.w); }
		TQuaternion operator - (const TQuaternion &_Q) const { return TQuaternion(xyz - _Q.xyz, w - _Q.w); }

		//
		TQuaternion operator * (const TQuaternion &_Q) const
		{
			return TQuaternion(	w*_Q.xyz.x + xyz.x*_Q.w		+ xyz.y*_Q.xyz.z - xyz.z*_Q.xyz.y,
								w*_Q.xyz.y + xyz.y*_Q.w		+ xyz.z*_Q.xyz.x - xyz.x*_Q.xyz.z,
								w*_Q.xyz.z + xyz.z*_Q.w		+ xyz.x*_Q.xyz.y - xyz.y*_Q.xyz.x,
								w*_Q.w     - xyz.x*_Q.xyz.x - xyz.y*_Q.xyz.y - xyz.z*_Q.xyz.z);
		}

		//
		TVector3<T> operator * (const TVector3<T> &_V) const
		{
			T VScale = 2 * xyz.Dot(_V);
			T CScale = 2 * w;
			T PScale = CScale * w - 1;

			return TVector3<T>(	PScale*_V.x + VScale*xyz.x + CScale*(xyz.y*_V.z - xyz.z*_V.y),
								PScale*_V.y + VScale*xyz.y + CScale*(xyz.z*_V.x - xyz.x*_V.z),
								PScale*_V.z + VScale*xyz.z + CScale*(xyz.x*_V.y - xyz.y*_V.x) );
		}

		//
		friend TQuaternion operator * (const TQuaternion &_Q, T _v) { return TQuaternion(_Q.xyz * _v, _Q.w * _v); }
		friend TQuaternion operator * (T _v, const TQuaternion &_Q) { return TQuaternion(_Q.xyz * _v, _Q.w * _v); }

		//
		void Build(const vec3 &_Axis, fp32 _Angle)
		{
			fp32 CosA = NFoo::cos(_Angle * 0.5f);
			fp32 SinA = NFoo::sin(_Angle * 0.5f);

			xyz = _Axis * SinA;
			w = CosA;
		}

		//
		TQuaternion Conjugate() const
		{
			return TQuaternion(-xyz, w);
		}
		
		//
		T Dot(const TQuaternion &_Q) const
		{
			return xyz.x*_Q.xyz.x + xyz.y*_Q.xyz.y + xyz.z*_Q.xyz.z + w*_Q.w;
		}

		//
		T Magnitude() const
		{
			return NFoo::sqrt(xyz.x*xyz.x + xyz.y*xyz.y + xyz.z*xyz.z + w*w);
		}

		//
		void Negate()
		{
			xyz = -xyz;
			w = -w;
		}

		//
		void Normalize()
		{
			fp32 InvMag = 1 / Magnitude();
			xyz *= InvMag;
			w *= InvMag;
		}

		//
		TQuaternion Normalized() const
		{
			TQuaternion Q = *this;
			Q.Normalize();
			return Q;
		}

		//
		TMatrix3<T> ToMatrix() const
		{
			T xx = xyz.x * xyz.x;
			T xy = xyz.x * xyz.y;
			T xz = xyz.x * xyz.z;
			T xw = xyz.x * w;
			T yy = xyz.y * xyz.y;
			T yz = xyz.y * xyz.z;
			T yw = xyz.y * w;
			T zz = xyz.z * xyz.z;
			T zw = xyz.z * w;

			TMatrix3<T> M;

			M.k[0][0] = 1 - 2 * ( yy + zz );
			M.k[1][0] =     2 * ( xy - zw );
			M.k[2][0] =     2 * ( xz + yw );
			M.k[0][1] =     2 * ( xy + zw );
			M.k[1][1] = 1 - 2 * ( xx + zz );
			M.k[2][1] =     2 * ( yz - xw );
			M.k[0][2] =     2 * ( xz - yw );
			M.k[1][2] =     2 * ( yz + xw );
			M.k[2][2] = 1 - 2 * ( xx + yy );

			return M;
		}

		TVector3<T>	xyz;
		T w;
	};

	// ----------------------------------------------------------------
	// Name:		Slerp
	// Description: None
	// ----------------------------------------------------------------
	template <typename T1, typename T2>
	TQuaternion<T1> Slerp(const TQuaternion<T1> &q0, const TQuaternion<T1> &_q1, T2 t)
	{
		TQuaternion<T1> q1 = _q1;
		T2 CosTheta = q0.Dot(q1);

		if (CosTheta > 0.9995)
		{
			// If the inputs are too close for comfort, linearly interpolate and normalize the result.
			TQuaternion<T1> Result = q0 + t * (q1 - q0);
			Result.Normalize();
			return Result;
		}
		
		if (CosTheta < 0.0f)
		{
			CosTheta = -CosTheta;
			q1.Negate();
		}

		CosTheta = Clamp(CosTheta, -1, 1);			// Robustness: Stay within domain of acos()
		T2 Theta = NFoo::acos(CosTheta) * t;		// Theta = angle between v0 and result 

		TQuaternion<T1> q2 = q1 - q0 * CosTheta;
		q2.Normalize();								// (v0, v2) is now an orthonormal basis

		return q0 * NFoo::cos(Theta) + q2 * NFoo::sin(Theta);
	}

}

typedef NMath::TQuaternion<fp32> quat;

#endif
