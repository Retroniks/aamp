// ----------------------------------------------------------------
// File: quaternion.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_MATH_QUATERNION
#define FRAMEWORK_MATH_QUATERNION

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
		TQuaternion(fp32 x, fp32 y, fp32 z, fp32 w)
		{
			xyz = TVector3<T>(x, y, z);
			this->w = w;
		}

		//
		TQuaternion(const TVector3<T> &v, fp32 w)
		{
			xyz = v;
			this->w = w;
		}

		//
		TQuaternion operator + (const TQuaternion &q) const { return TQuaternion(xyz + q.xyz, w + q.w); }
		TQuaternion operator - (const TQuaternion &q) const { return TQuaternion(xyz - q.xyz, w - q.w); }

		//
		TQuaternion operator * (const TQuaternion &q) const
		{
			return TQuaternion(	w*q.xyz.x + xyz.x*q.w		+ xyz.y*q.xyz.z - xyz.z*q.xyz.y,
								w*q.xyz.y + xyz.y*q.w		+ xyz.z*q.xyz.x - xyz.x*q.xyz.z,
								w*q.xyz.z + xyz.z*q.w		+ xyz.x*q.xyz.y - xyz.y*q.xyz.x,
								w*q.w     - xyz.x*q.xyz.x	- xyz.y*q.xyz.y - xyz.z*q.xyz.z);
		}

		//
		TVector3<T> operator * (const TVector3<T> &v) const
		{
			T VScale = 2 * xyz.Dot(v);
			T CScale = 2 * w;
			T PScale = CScale * w - 1;

			return TVector3<T>(	PScale*v.x + VScale*xyz.x + CScale*(xyz.y*v.z - xyz.z*v.y),
								PScale*v.y + VScale*xyz.y + CScale*(xyz.z*v.x - xyz.x*v.z),
								PScale*v.z + VScale*xyz.z + CScale*(xyz.x*v.y - xyz.y*v.x) );
		}

		//
		friend TQuaternion operator * (const TQuaternion &q, T v) { return TQuaternion(q.xyz * v, q.w * v); }
		friend TQuaternion operator * (T v, const TQuaternion &q) { return TQuaternion(q.xyz * v, q.w * v); }

		//
		void Build(const vec3 &Axis, fp32 Angle)
		{
			fp32 a = Angle * 0.5f;

			xyz = Axis * NFoo::sin(a);
			w = NFoo::cos(a);
		}

		//
		void LoadEuler(fp32 AngleX, fp32 AngleY, fp32 AngleZ)
		{
			fp32 a[3] = { AngleX*0.5f, AngleY*0.5f, AngleZ*0.5f };

			TQuaternion<T> x(vec3(NFoo::sin(a[0]), 0, 0), NFoo::cos(a[0]));
			TQuaternion<T> y(vec3(0, NFoo::sin(a[1]), 0), NFoo::cos(a[1]));
			TQuaternion<T> z(vec3(0, 0, NFoo::sin(a[2])), NFoo::cos(a[2]));

			*this = x*y*z;
		}

		//
		TQuaternion Conjugate() const
		{
			return TQuaternion(-xyz, w);
		}
		
		//
		T Dot(const TQuaternion &q) const
		{
			return xyz.x*q.xyz.x + xyz.y*q.xyz.y + xyz.z*q.xyz.z + w*q.w;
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
