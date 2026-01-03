// ----------------------------------------------------------------
// File: quaternion.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include "math.h"
#include "vec3.h"

// ----------------------------------------------------------------
// Class:		FQuaternion
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
class FQuaternion
{
public:
	// Construct identity
	F_INLINE constexpr FQuaternion() { ConstructIdentity();  }
	// Construct from components
	F_INLINE constexpr FQuaternion(T a, T b, T c, T d) : x(a), y(b), z(c), w(d) {}
	// Construct rotation around axis
	F_INLINE constexpr FQuaternion(const FVector3<T>& Axis, T Angle) { ConstructAxis(Axis, Angle); }

	// Construct identity
	constexpr void ConstructIdentity();
	// Construct rotation around axis
	constexpr void ConstructAxis(const FVector3<T>& Axis, T Angle);
	// Construct from X, Y and Z euler angles
	constexpr void ConstructEuler(T AngleX, T AngleY, T AngleZ);

	// Negate
	void Negate();
	// Normalize
	void Normalize();

	// Returns the magnitude
	F_INLINE T GetMagnitude() const { return FMath::Sqrt(x*x + y*y + z*z + w*w); }
	// Returns the conjugate
	F_INLINE FQuaternion<T> GetConjugate() const { return FQuaternion<T>(-x, -y, -z, w); }

	// Addition
	F_INLINE FQuaternion<T> operator + (const FQuaternion<T>& q) const { return FQuaternion<T>(x + q.x, y + q.y, z + q.z, w + q.w); }
	// Subtraction
	F_INLINE FQuaternion<T> operator - (const FQuaternion<T>& q) const { return FQuaternion<T>(x - q.x, y - q.y, z - q.z, w - q.w); }
	// Multiplication
	FQuaternion<T> operator * (const FQuaternion<T>&) const;
	// Transform a 3-component vector
	FVector3<T> operator * (const FVector3<T>&) const;

	// Scalar multiplication
	F_INLINE friend FQuaternion<T> operator * (const FQuaternion<T>& q, T v) { return FQuaternion<T>(q.x * v, q.y * v, q.z * v, q.w * v); }
	// Scalar multiplication
	F_INLINE friend FQuaternion<T> operator * (T v, const FQuaternion<T>& q) { return FQuaternion<T>(q.x * v, q.y * v, q.z * v, q.w * v); }

	// Dot product
	static T Dot(const FQuaternion<T>&, const FQuaternion<T>&);
	// Negate
	static FQuaternion<T> Negate(const FQuaternion<T>&);
	// Normalize
	static FQuaternion<T> Normalize(const FQuaternion<T>&);

public:
	T x,y,z,w;
};

// ----------------------------------------------------------------
// Function:	ConstructIdentity
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
F_INLINE constexpr void FQuaternion<T>::ConstructIdentity()
{
	x = y = z = 0;
	w = 1;
}

// ----------------------------------------------------------------
// Function:	ConstructAxis
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
F_INLINE constexpr void FQuaternion<T>::ConstructAxis(const FVector3<T>& Axis, T Angle)
{
	T Sin;
	T Cos;

	FMath::SinCos(Angle * T(0.5), Sin, Cos);

	x = Axis.x * Sin;
	y = Axis.y * Sin;
	z = Axis.z * Sin;
	w = Cos;
}

// ----------------------------------------------------------------
// Function:	ConstructEuler
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
F_INLINE constexpr void FQuaternion<T>::ConstructEuler(T AngleX, T AngleY, T AngleZ)
{
	const T a[3] = { AngleX * T(0.5), AngleY * T(0.5), AngleZ * T(0.5) };

	const FQuaternion<T> Rx(FMath::Sin(a[0]), 0, 0, FMath::Cos(a[0]));
	const FQuaternion<T> Ry(0, FMath::Sin(a[1]), 0, FMath::Cos(a[1]));
	const FQuaternion<T> Rz(0, 0, FMath::Sin(a[2]), FMath::Cos(a[2]));

	*this = Rx*Ry*Rz;
}

// ----------------------------------------------------------------
// Function:	Negate
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
F_INLINE void FQuaternion<T>::Negate()
{
	x = -x;
	y = -y;
	z = -z;
	w = -w;
}

// ----------------------------------------------------------------
// Function:	Normalize
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
F_INLINE void FQuaternion<T>::Normalize()
{
	const T MagnitudeRcp = T(1) / GetMagnitude();
	F_ASSERT(MagnitudeRcp > T(0));

	x *= MagnitudeRcp;
	y *= MagnitudeRcp;
	z *= MagnitudeRcp;
	w *= MagnitudeRcp;
}

// ----------------------------------------------------------------
// Function:	operator *
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
F_INLINE FQuaternion<T> FQuaternion<T>::operator * (const FQuaternion<T>& q) const
{
	return FQuaternion<T>(
		w*q.x + x*q.w + y*q.z - z*q.y,
		w*q.y + y*q.w + z*q.x - x*q.z,
		w*q.z + z*q.w + x*q.y - y*q.x,
		w*q.w - x*q.x - y*q.y - z*q.z
	);
}

// ----------------------------------------------------------------
// Function:	operator *
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
F_INLINE FVector3<T> FQuaternion<T>::operator * (const FVector3<T>& v) const
{
	const T VScale = T(2) * (x*v.x + y*v.y + z*v.z);
	const T CScale = T(2) * w;
	const T PScale = CScale * w - T(1);

	return FVector3<T>(
		PScale*v.x + VScale*x + CScale*(y*v.z - z*v.y),
		PScale*v.y + VScale*y + CScale*(z*v.x - x*v.z),
		PScale*v.z + VScale*z + CScale*(x*v.y - y*v.x)
	);
}

// ----------------------------------------------------------------
// Function:	Dot
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
F_INLINE T FQuaternion<T>::Dot(const FQuaternion<T>& a, const FQuaternion<T>& b)
{
	return a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w;
}

// ----------------------------------------------------------------
// Function:	Negate
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
F_INLINE FQuaternion<T> FQuaternion<T>::Negate(const FQuaternion<T>& q)
{
	auto Temp = q;
	Temp.Negate();
	return Temp;
}

// ----------------------------------------------------------------
// Function:	Normalize
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
F_INLINE FQuaternion<T> FQuaternion<T>::Normalize(const FQuaternion<T>& q)
{
	auto Temp = q;
	Temp.Normalize();
	return Temp;
}


// Saved for reference when Slerp functionality is needed
#if 0
// ----------------------------------------------------------------
// Function:	Slerp
// Description: N/A
// ----------------------------------------------------------------
inline FQuaternion Slerp(const FQuaternion& q0, FQuaternion q1, T t)
{
	T CosTheta = q0.Dot(q1);

	if (CosTheta > 0.9995f)
	{
		// If the inputs are too close for comfort, linearly interpolate and normalize the result.
		FQuaternion Result = q0 + t * (q1 - q0);
		Result.Normalize();
		return Result;
	}

	if (CosTheta < 0.0f)
	{
		CosTheta = -CosTheta;
		q1.Negate();
	}

	CosTheta = FClamp(CosTheta, -1, 1);			// Robustness: Stay within domain of acos()
	T Theta = FMath::ACos(CosTheta) * t;		// Theta = angle between v0 and result

	FQuaternion q2 = q1 - q0 * CosTheta;
	q2.Normalize();								// (v0, v2) is now an orthonormal basis

	return q0 * FMath::Cos(Theta) + q2 * FMath::Sin(Theta);
}

inline void Slerp( const FQuaternion& q0, const FQuaternion& q1, T t, FQuaternion& result )
{
	T cosom, absCosom, sinom, sinSqr, omega, scale0, scale1;

	cosom = q0.Dot(q1);
	absCosom = FMath::Abs( cosom );
	if ( ( 1.0f - absCosom ) > 1e-6f ) {
		sinSqr = 1.0f - absCosom * absCosom;
		sinom = 1.0f / FMath::Sqrt( sinSqr );
		omega = FMath::ATan2( sinSqr * sinom, absCosom );
		scale0 = FMath::Sin( ( 1.0f - t ) * omega ) * sinom;
		scale1 = FMath::Sin( t * omega ) * sinom;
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
#endif
