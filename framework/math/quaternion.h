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
			x = y = z = 0;
			w = 1;
		}

		//
		TQuaternion(fp32 x, fp32 y, fp32 z, fp32 w)
		{
			this->x = x;
			this->y = y;
			this->z = z;
			this->w = w;
		}

		//
		TQuaternion(const TVector3<T> &v, fp32 w)
		{
			x = v.x;
			y = v.y;
			z = v.z;
			this->w = w;
		}

		//
		TQuaternion operator + (const TQuaternion &q) const { return TQuaternion(x+q.x, y+q.y, z+q.z, w+q.w); }
		TQuaternion operator - (const TQuaternion &q) const { return TQuaternion(x-q.x, y-q.y, z-q.z, w-q.w); }

		//
		TQuaternion operator * (const TQuaternion &q) const
		{
			return TQuaternion(	w*q.x + x*q.w	+ y*q.z - z*q.y,
								w*q.y + y*q.w	+ z*q.x - x*q.z,
								w*q.z + z*q.w	+ x*q.y - y*q.x,
								w*q.w - x*q.x	- y*q.y - z*q.z);
		}

		//
		TVector3<T> operator * (const TVector3<T> &v) const
		{
			T VScale = 2 * (x*v.x + y*v.y + z*v.z);
			T CScale = 2 * w;
			T PScale = CScale * w - 1;

			return TVector3<T>(	PScale*v.x + VScale*x + CScale*(y*v.z - z*v.y),
								PScale*v.y + VScale*y + CScale*(z*v.x - x*v.z),
								PScale*v.z + VScale*z + CScale*(x*v.y - y*v.x) );
		}

		//
		friend TQuaternion operator * (const TQuaternion &q, T v) { return TQuaternion(q.x*v, q.y*v, q.z*v, q.w*v); }
		friend TQuaternion operator * (T v, const TQuaternion &q) { return TQuaternion(q.x*v, q.y*v, q.z*v, q.w*v); }

		//
		void Build(const vec3 &Axis, fp32 Angle)
		{
			fp32 a = Angle * 0.5f;
			fp32 sina = NFoo::sin(a);
			fp32 cosa = NFoo::cos(a);

			x = Axis.x * sina;
			y = Axis.y * sina;
			z = Axis.z * sina;
			w = cosa;
		}

		//
		void LoadEuler(fp32 AngleX, fp32 AngleY, fp32 AngleZ)
		{
			fp32 a[3] = { AngleX*0.5f, AngleY*0.5f, AngleZ*0.5f };

			TQuaternion<T> Rx(NFoo::sin(a[0]), 0, 0, NFoo::cos(a[0]));
			TQuaternion<T> Ry(0, NFoo::sin(a[1]), 0, NFoo::cos(a[1]));
			TQuaternion<T> Rz(0, 0, NFoo::sin(a[2]), NFoo::cos(a[2]));

			*this = Rx*Ry*Rz;
		}

		//
		T Dot(const TQuaternion &q) const
		{
			return x*q.x + y*q.y + z*q.z + w*q.w;
		}

		//
		TQuaternion GetConjugate() const
		{
			return TQuaternion(-x, -y, -z, w);
		}

		//
		T GetMagnitude() const
		{
			return NFoo::sqrt(x*x + y*y + z*z + w*w);
		}

		//
		void Negate()
		{
			x = -x;
			y = -y;
			z = -z;
			w = -w;
		}

		//
		void Normalize()
		{
			fp32 InvMag = 1 / Magnitude();
			x *= InvMag;
			y *= InvMag;
			z *= InvMag;
			w *= InvMag;
		}

		//
		TQuaternion GetNormalized() const
		{
			TQuaternion Q = *this;
			Q.Normalize();
			return Q;
		}

		//
		TMatrix3<T> GetMatrix() const
		{
			T xx = x * x;
			T xy = x * y;
			T xz = x * z;
			T xw = x * w;
			T yy = y * y;
			T yz = y * z;
			T yw = y * w;
			T zz = z * z;
			T zw = z * w;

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

		T x,y,z,w;
	};

	// ----------------------------------------------------------------
	// Name:		Slerp
	// Description: None
	// ----------------------------------------------------------------
	template <typename T1, typename T2>
	TQuaternion<T1> Slerp(const TQuaternion<T1> &q0, TQuaternion<T1> q1, T2 t)
	{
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

	template <typename T>
	void Slerp( const TQuaternion<T> &q0, const TQuaternion<T> &q1, fp32 t, TQuaternion<T> &result ) { 
		float cosom, absCosom, sinom, sinSqr, omega, scale0, scale1; 
	 
		cosom = q0.Dot(q1) 
		absCosom = fabs( cosom ); 
		if ( ( 1.0f - absCosom ) > 1e-6f ) { 
			sinSqr = 1.0f - absCosom * absCosom; 
			sinom = 1.0f / sqrt( sinSqr ); 
			omega = atan2( sinSqr * sinom, absCosom ); 
			scale0 = sin( ( 1.0f - t ) * omega ) * sinom; 
			scale1 = sin( t * omega ) * sinom; 
		} else { 
			scale0 = 1.0f - t; 
			scale1 = t; 
		} 
		scale1 = ( cosom >= 0.0f ) ? scale1 : -scale1; 
		result.x = scale0 * from.x + scale1 * to.x; 
		result.y = scale0 * from.y + scale1 * to.y; 
		result.z = scale0 * from.z + scale1 * to.z; 
		result.w = scale0 * from.w + scale1 * to.w; 
	}

}

typedef NMath::TQuaternion<fp32> quat;

#endif
