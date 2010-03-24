// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: quaternion.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_MATH_QUATERNION
#define FRAMEWORK_MATH_QUATERNION

#include <framework/base/libc.h>
#include "vec3.h"
#include "mat4.h"

// TODO:: Needs refactoring

namespace NFramework
{
	// Quaternion
	class CQuaternion
	{
	public:
		//
		CQuaternion()
		{
			x = y = z = 0;
			w = 1;
		}

		//
		CQuaternion(fp32 x, fp32 y, fp32 z, fp32 w)
		{
			this->x = x;
			this->y = y;
			this->z = z;
			this->w = w;
		}

		//
		CQuaternion(const vec3 &Axis, fp32 Angle)
		{
			Build(Axis, Angle);
		}

		//
		CQuaternion operator + (const CQuaternion &q) const { return CQuaternion(x+q.x, y+q.y, z+q.z, w+q.w); }
		CQuaternion operator - (const CQuaternion &q) const { return CQuaternion(x-q.x, y-q.y, z-q.z, w-q.w); }

		//
		CQuaternion operator * (const CQuaternion &q) const
		{
			return CQuaternion(	w*q.x + x*q.w	+ y*q.z - z*q.y,
								w*q.y + y*q.w	+ z*q.x - x*q.z,
								w*q.z + z*q.w	+ x*q.y - y*q.x,
								w*q.w - x*q.x	- y*q.y - z*q.z);
		}

		//
		vec3 operator * (const vec3 &v) const
		{
			fp32 VScale = 2 * (x*v.x + y*v.y + z*v.z);
			fp32 CScale = 2 * w;
			fp32 PScale = CScale * w - 1;

			return vec3(	PScale*v.x + VScale*x + CScale*(y*v.z - z*v.y),
								PScale*v.y + VScale*y + CScale*(z*v.x - x*v.z),
								PScale*v.z + VScale*z + CScale*(x*v.y - y*v.x) );
		}

		//
		friend CQuaternion operator * (const CQuaternion &q, fp32 v) { return CQuaternion(q.x*v, q.y*v, q.z*v, q.w*v); }
		friend CQuaternion operator * (fp32 v, const CQuaternion &q) { return CQuaternion(q.x*v, q.y*v, q.z*v, q.w*v); }

		//
		void Build(const vec3 &Axis, fp32 Angle)
		{
			fp32 a = Angle * 0.5f;
			fp32 sina = FSin(a);
			fp32 cosa = FCos(a);

			x = Axis.x * sina;
			y = Axis.y * sina;
			z = Axis.z * sina;
			w = cosa;
		}

		//
		void LoadEuler(fp32 AngleX, fp32 AngleY, fp32 AngleZ)
		{
			fp32 a[3] = { AngleX*0.5f, AngleY*0.5f, AngleZ*0.5f };

			CQuaternion Rx(FSin(a[0]), 0, 0, FCos(a[0]));
			CQuaternion Ry(0, FSin(a[1]), 0, FCos(a[1]));
			CQuaternion Rz(0, 0, FSin(a[2]), FCos(a[2]));

			*this = Rx*Ry*Rz;
		}

		//
		fp32 Dot(const CQuaternion &q) const
		{
			return x*q.x + y*q.y + z*q.z + w*q.w;
		}

		//
		CQuaternion GetConjugate() const
		{
			return CQuaternion(-x, -y, -z, w);
		}

		//
		fp32 GetMagnitude() const
		{
			return FSqrt(x*x + y*y + z*z + w*w);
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
			fp32 InvMag = 1 / GetMagnitude();
			x *= InvMag;
			y *= InvMag;
			z *= InvMag;
			w *= InvMag;
		}

		//
		CQuaternion GetNormalized() const
		{
			CQuaternion Q = *this;
			Q.Normalize();
			return Q;
		}

		//
		mat4 GetMatrix() const
		{
			fp32 xx = x * x;
			fp32 xy = x * y;
			fp32 xz = x * z;
			fp32 xw = x * w;
			fp32 yy = y * y;
			fp32 yz = y * z;
			fp32 yw = y * w;
			fp32 zz = z * z;
			fp32 zw = z * w;

			mat4 M;

			M[0][0] = 1 - 2 * ( yy + zz );
			M[1][0] =     2 * ( xy - zw );
			M[2][0] =     2 * ( xz + yw );
			M[3][0] = 0;
			M[0][1] =     2 * ( xy + zw );
			M[1][1] = 1 - 2 * ( xx + zz );
			M[2][1] =     2 * ( yz - xw );
			M[3][1] = 0;
			M[0][2] =     2 * ( xz - yw );
			M[1][2] =     2 * ( yz + xw );
			M[2][2] = 1 - 2 * ( xx + yy );
			M[3][2] = 0;
			M[0][3] = 0;
			M[1][3] = 0;
			M[2][3] = 0;
			M[3][3] = 1;

			return M;
		}

		fp32 x,y,z,w;
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	Slerp
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	inline CQuaternion Slerp(const CQuaternion &q0, CQuaternion q1, fp32 t)
	{
		fp32 CosTheta = q0.Dot(q1);

		if (CosTheta > 0.9995f)
		{
			// If the inputs are too close for comfort, linearly interpolate and normalize the result.
			CQuaternion Result = q0 + t * (q1 - q0);
			Result.Normalize();
			return Result;
		}
		
		if (CosTheta < 0.0f)
		{
			CosTheta = -CosTheta;
			q1.Negate();
		}

		CosTheta = Clamp(CosTheta, -1, 1);			// Robustness: Stay within domain of acos()
		fp32 Theta = FArcCos(CosTheta) * t;			// Theta = angle between v0 and result 

		CQuaternion q2 = q1 - q0 * CosTheta;
		q2.Normalize();								// (v0, v2) is now an orthonormal basis

		return q0 * FCos(Theta) + q2 * FSin(Theta);
	}

	inline void Slerp( const CQuaternion &q0, const CQuaternion &q1, fp32 t, CQuaternion &result )
	{ 
		fp32 cosom, absCosom, sinom, sinSqr, omega, scale0, scale1; 
	 
		cosom = q0.Dot(q1);
		absCosom = FAbs( cosom ); 
		if ( ( 1.0f - absCosom ) > 1e-6f ) { 
			sinSqr = 1.0f - absCosom * absCosom; 
			sinom = 1.0f / FSqrt( sinSqr ); 
			omega = FArcTan2( sinSqr * sinom, absCosom ); 
			scale0 = FSin( ( 1.0f - t ) * omega ) * sinom; 
			scale1 = FSin( t * omega ) * sinom; 
		} else { 
			scale0 = 1.0f - t; 
			scale1 = t; 
		} 
		scale1 = ( cosom >= 0.0f ) ? scale1 : -scale1; 
		result.x = scale0 * q0.x + scale1 * q1.x; 
		result.y = scale0 * q0.y + scale1 * q1.y; 
		result.z = scale0 * q0.z + scale1 * q1.z; 
		result.w = scale0 * q0.w + scale1 * q1.w; 
	}
}

typedef NFramework::CQuaternion quat;

#endif
