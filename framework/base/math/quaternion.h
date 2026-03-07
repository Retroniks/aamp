// ----------------------------------------------------------------
// File: quaternion.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include "math.h"
#include "vec3.h"
#include "vec4.h"

#ifdef F_WITH_MATH_SIMD
#	include <framework/base/cpu/v128.h>
#	include <framework/base/cpu/v128util.h>
#endif

// ----------------------------------------------------------------
// Namespace:	FQuaternionInternal
// Description: N/A
// ----------------------------------------------------------------
namespace FQuaternionInternal
{
	// Check if type supports SIMD operations
	template <typename T>
#ifdef F_WITH_MATH_SIMD
	constexpr bool bSupportsSIMD = std::is_same_v<T, float32>;
#else
	constexpr bool bSupportsSIMD = false;
#endif

	// ----------------------------------------------------------------
	// Class:		LStorage
	// Description: Basic storage
	// ----------------------------------------------------------------
	template <typename T, bool bSupportsSIMD>
	struct LStorage
	{
		F_INLINE constexpr LStorage() : x(0), y(0), z(0), w(1) {}
		F_INLINE constexpr LStorage(const LStorage& s) : x(s.x), y(s.y), z(s.z), w(s.w) {}
		F_INLINE constexpr LStorage(T x, T y, T z, T w) : x(x), y(y), z(z), w(w) {}

		T x, y, z, w;
	};

#ifdef F_WITH_MATH_SIMD
	// ----------------------------------------------------------------
	// Class:		LStorage
	// Description: Storage with SIMD support
	// ----------------------------------------------------------------
	template <typename T>
	struct LStorage<T, true>
	{
		F_INLINE constexpr LStorage() : v(v128::Load(0.0f, 0.0f, 0.0f, 1.0f)) {}
		F_INLINE constexpr LStorage(const LStorage& s) : v(s.v) {}
		F_INLINE constexpr LStorage(v128 v2) : v(v2) {}
		F_INLINE constexpr LStorage(T x, T y, T z, T w) : v(v128::Load(x, y, z, w)) {}

		union
		{
			struct
			{
				T x, y, z, w;
			};
			v128 v;
		};
	};
#endif
}

// ----------------------------------------------------------------
// Class:		FQuaternion
// Description: Quaternion for representing rotations
// ----------------------------------------------------------------
template <typename T>
class alignas(16) FQuaternion : public FQuaternionInternal::LStorage<T, FQuaternionInternal::bSupportsSIMD<T>>
{
	static constexpr T SlerpThreshold = T(0.9995);

	using LStorageClass = FQuaternionInternal::LStorage<T, FQuaternionInternal::bSupportsSIMD<T>>;

public:
	using LStorageClass::x;
	using LStorageClass::y;
	using LStorageClass::z;
	using LStorageClass::w;

	// Construct identity quaternion
	F_INLINE constexpr FQuaternion() : LStorageClass() {  }
	// Construct a copy of another quaternion
	F_INLINE constexpr FQuaternion(const FQuaternion<T>& q) : LStorageClass(q) {}
	// Construct from components
	F_INLINE constexpr FQuaternion(T a, T b, T c, T d) : LStorageClass(a, b, c, d) {}
#ifdef F_WITH_MATH_SIMD
	// Construct from a SIMD vector
	F_INLINE FQuaternion(v128 v) { this->v = v; }
#endif

	// Negate quaternion
	FQuaternion<T> operator - () const;
	// Add quaternions
	FQuaternion<T> operator + (const FQuaternion<T>&) const;
	// Subtract quaternions
	FQuaternion<T> operator - (const FQuaternion<T>&) const;
	// Multiply quaternions (concatenate rotations)
	FQuaternion<T> operator * (const FQuaternion<T>&) const;
	// Transform 3-component vector
	FVector3<T> operator * (const FVector3<T>&) const;
	// Transform 4-component vector (preserving w)
	FVector4<T> operator * (const FVector4<T>&) const;
	// Add and assign
	void operator += (const FQuaternion<T>&);
	// Subtract and assign
	void operator -= (const FQuaternion<T>&);
	// Multiply and assign (quaternion multiplication)
	void operator *= (const FQuaternion<T>&);
	// Multiply and assign by scalar
	void operator *= (T s);
	// Compare equality
	bool operator == (const FQuaternion<T>&) const;
	// Compare inequality
	bool operator != (const FQuaternion<T>&) const;
	// Assign quaternion
	const FQuaternion<T>& operator = (const FQuaternion<T>&);
	// Access component by index
	F_INLINE T& operator [] (int i) { F_ASSERT(i >= 0 && i < 4); return *(&x + i); }
	// Access component by index (const)
	F_INLINE const T& operator [] (int i) const { F_ASSERT(i >= 0 && i < 4); return *(&x + i); }

	// Returns identity quaternion
	static constexpr FQuaternion<T> ConstructIdentity();
	// Returns quaternion from axis and angle
	static FQuaternion<T> ConstructAxisAngle(const FVector3<T>& Axis, T Angle);
	// Returns quaternion from Euler angles
	static FQuaternion<T> ConstructEulerAngles(T AngleX, T AngleY, T AngleZ);
	// Returns quaternion from a 3x3 orthonormal rotation matrix given as column vectors
	static FQuaternion<T> ConstructFromRotationMatrix(const FVector3<T>& Col0, const FVector3<T>& Col1, const FVector3<T>& Col2);

	// Returns the dot product of two quaternions
	static T Dot(const FQuaternion<T>&, const FQuaternion<T>&);
	// Returns the magnitude
	static T Magnitude(const FQuaternion<T>&);
	// Returns the squared magnitude
	static T MagnitudeSqr(const FQuaternion<T>&);
	// Returns the normalized quaternion
	static FQuaternion<T> Normalize(const FQuaternion<T>&);
	// Returns the conjugate (inverse rotation)
	static FQuaternion<T> Conjugate(const FQuaternion<T>&);
	// Returns the inverse quaternion
	static FQuaternion<T> Inverse(const FQuaternion<T>&);
	// Returns linear interpolation between two quaternions
	static FQuaternion<T> Lerp(const FQuaternion<T>&, const FQuaternion<T>&, T t);
	// Returns spherical linear interpolation between two quaternions
	static FQuaternion<T> Slerp(const FQuaternion<T>&, const FQuaternion<T>&, T t);
	// Returns true if quaternion has unit magnitude (is normalized)
	static bool IsNormalized(const FQuaternion<T>& q, T Epsilon = FNumericLimits<T>::GetEpsilonNormal()) { return FMath::Abs(MagnitudeSqr(q) - T(1)) < Epsilon; }
};

// ----------------------------------------------------------------
// Function:	operator -
// Description: Negates quaternion
// ----------------------------------------------------------------
template <typename T>
F_INLINE FQuaternion<T> FQuaternion<T>::operator - () const
{
	return FQuaternion<T>(-x, -y, -z, -w);
}

// ----------------------------------------------------------------
// Function:	operator +
// Description: Adds two quaternions
// ----------------------------------------------------------------
template <typename T>
F_INLINE FQuaternion<T> FQuaternion<T>::operator + (const FQuaternion<T>& q) const
{
	return FQuaternion<T>(x + q.x, y + q.y, z + q.z, w + q.w);
}

// ----------------------------------------------------------------
// Function:	operator -
// Description: Subtracts two quaternions
// ----------------------------------------------------------------
template <typename T>
F_INLINE FQuaternion<T> FQuaternion<T>::operator - (const FQuaternion<T>& q) const
{
	return FQuaternion<T>(x - q.x, y - q.y, z - q.z, w - q.w);
}

// ----------------------------------------------------------------
// Function:	operator *
// Description: Multiplies two quaternions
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
// Description: Transform 3-component vector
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
// Function:	operator *
// Description: Transform 4-component vector (preserving w)
// ----------------------------------------------------------------
template <typename T>
F_INLINE FVector4<T> FQuaternion<T>::operator * (const FVector4<T>& v) const
{
	const T VScale = T(2) * (x*v.x + y*v.y + z*v.z);
	const T CScale = T(2) * w;
	const T PScale = CScale * w - T(1);

	return FVector4<T>(
		PScale*v.x + VScale*x + CScale*(y*v.z - z*v.y),
		PScale*v.y + VScale*y + CScale*(z*v.x - x*v.z),
		PScale*v.z + VScale*z + CScale*(x*v.y - y*v.x),
		v.w
	);
}

// ----------------------------------------------------------------
// Function:	operator *
// Description: Multiply quaternion by scalar
// ----------------------------------------------------------------
template <typename T>
F_INLINE FQuaternion<T> operator * (const FQuaternion<T>& q, T v)
{
	return FQuaternion<T>(q.x * v, q.y * v, q.z * v, q.w * v);
}

// ----------------------------------------------------------------
// Function:	operator *
// Description: Multiply scalar by quaternion
// ----------------------------------------------------------------
template <typename T>
F_INLINE FQuaternion<T> operator * (T v, const FQuaternion<T>& q)
{
	return FQuaternion<T>(q.x * v, q.y * v, q.z * v, q.w * v);
}

// ----------------------------------------------------------------
// Function:	operator +=
// Description: Add and assign
// ----------------------------------------------------------------
template <typename T>
F_INLINE void FQuaternion<T>::operator += (const FQuaternion<T>& q)
{
	x += q.x;
	y += q.y;
	z += q.z;
	w += q.w;
}

// ----------------------------------------------------------------
// Function:	operator -=
// Description: Subtract and assign
// ----------------------------------------------------------------
template <typename T>
F_INLINE void FQuaternion<T>::operator -= (const FQuaternion<T>& q)
{
	x -= q.x;
	y -= q.y;
	z -= q.z;
	w -= q.w;
}

// ----------------------------------------------------------------
// Function:	operator *=
// Description: Multiply and assign (quaternion multiplication)
// ----------------------------------------------------------------
template <typename T>
F_INLINE void FQuaternion<T>::operator *= (const FQuaternion<T>& q)
{
	*this = *this * q;
}

// ----------------------------------------------------------------
// Function:	operator *=
// Description: Multiply and assign by scalar
// ----------------------------------------------------------------
template <typename T>
F_INLINE void FQuaternion<T>::operator *= (T s)
{
	x *= s;
	y *= s;
	z *= s;
	w *= s;
}

// ----------------------------------------------------------------
// Function:	operator ==
// Description: Compare equality
// ----------------------------------------------------------------
template <typename T>
F_INLINE bool FQuaternion<T>::operator == (const FQuaternion<T>& q) const
{
	return (x == q.x && y == q.y && z == q.z && w == q.w);
}

// ----------------------------------------------------------------
// Function:	operator !=
// Description: Compare inequality
// ----------------------------------------------------------------
template <typename T>
F_INLINE bool FQuaternion<T>::operator != (const FQuaternion<T>& q) const
{
	return (x != q.x || y != q.y || z != q.z || w != q.w);
}

// ----------------------------------------------------------------
// Function:	operator =
// Description: Assign quaternion
// ----------------------------------------------------------------
template <typename T>
F_INLINE const FQuaternion<T>& FQuaternion<T>::operator = (const FQuaternion<T>& q)
{
	x = q.x;
	y = q.y;
	z = q.z;
	w = q.w;
	return *this;
}

// ----------------------------------------------------------------
// Function:	ConstructIdentity
// Description: Returns identity quaternion
// ----------------------------------------------------------------
template <typename T>
F_INLINE constexpr FQuaternion<T> FQuaternion<T>::ConstructIdentity()
{
	return FQuaternion<T>(T(0), T(0), T(0), T(1));
}

// ----------------------------------------------------------------
// Function:	ConstructAxisAngle
// Description: Returns quaternion from axis and angle
// ----------------------------------------------------------------
template <typename T>
F_INLINE FQuaternion<T> FQuaternion<T>::ConstructAxisAngle(const FVector3<T>& Axis, T Angle)
{
	T Sin;
	T Cos;
	FMath::SinCos(Angle * T(0.5), Sin, Cos);

	return FQuaternion<T>(Axis.x * Sin, Axis.y * Sin, Axis.z * Sin, Cos);
}

// ----------------------------------------------------------------
// Function:	ConstructEulerAngles
// Description: Returns quaternion from Euler angles
// ----------------------------------------------------------------
template <typename T>
F_INLINE FQuaternion<T> FQuaternion<T>::ConstructEulerAngles(T AngleX, T AngleY, T AngleZ)
{
	T SP, SY, SR;
	T CP, CY, CR;

	FMath::SinCos(AngleX * T(0.5), SR, CR);
	FMath::SinCos(AngleY * T(0.5), SP, CP);
	FMath::SinCos(AngleZ * T(0.5), SY, CY);

	return FQuaternion<T>(
		SR * CP * CY + CR * SP * SY,
		CR * SP * CY - SR * CP * SY,
		CR * CP * SY + SR * SP * CY,
		CR * CP * CY - SR * SP * SY
	);
}

// ----------------------------------------------------------------
// Function:	ConstructFromRotationMatrix
// Description: Extracts a unit quaternion from a pure rotation matrix (Shepperd's method)
// ----------------------------------------------------------------
template <typename T>
F_INLINE FQuaternion<T> FQuaternion<T>::ConstructFromRotationMatrix(const FVector3<T>& Col0, const FVector3<T>& Col1, const FVector3<T>& Col2)
{
	const T m00 = Col0.x, m01 = Col0.y, m02 = Col0.z;
	const T m10 = Col1.x, m11 = Col1.y, m12 = Col1.z;
	const T m20 = Col2.x, m21 = Col2.y, m22 = Col2.z;
	const T Trace = m00 + m11 + m22;

	FQuaternion<T> q;

	if (Trace > T(0))
	{
		const T s = FMath::Sqrt(Trace + T(1)) * T(2); // s = 4 * w
		const T sRcp = FMath::Rcp(s);
		q.w = s * T(0.25);
		q.x = (m12 - m21) * sRcp;
		q.y = (m20 - m02) * sRcp;
		q.z = (m01 - m10) * sRcp;
	}
	else if (m00 > m11 && m00 > m22)
	{
		const T s = FMath::Sqrt(T(1) + m00 - m11 - m22) * T(2); // s = 4 * x
		const T sRcp = FMath::Rcp(s);
		q.w = (m12 - m21) * sRcp;
		q.x = s * T(0.25);
		q.y = (m10 + m01) * sRcp;
		q.z = (m20 + m02) * sRcp;
	}
	else if (m11 > m22)
	{
		const T s = FMath::Sqrt(T(1) + m11 - m00 - m22) * T(2); // s = 4 * y
		const T sRcp = FMath::Rcp(s);
		q.w = (m20 - m02) * sRcp;
		q.x = (m10 + m01) * sRcp;
		q.y = s * T(0.25);
		q.z = (m21 + m12) * sRcp;
	}
	else
	{
		const T s = FMath::Sqrt(T(1) + m22 - m00 - m11) * T(2); // s = 4 * z
		const T sRcp = FMath::Rcp(s);
		q.w = (m01 - m10) * sRcp;
		q.x = (m20 + m02) * sRcp;
		q.y = (m21 + m12) * sRcp;
		q.z = s * T(0.25);
	}

	return FQuaternion<T>::Normalize(q);
}

// ----------------------------------------------------------------
// Function:	Dot
// Description: Computes dot product of two quaternions
// ----------------------------------------------------------------
template <typename T>
F_INLINE T FQuaternion<T>::Dot(const FQuaternion<T>& a, const FQuaternion<T>& b)
{
	return a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w;
}

// ----------------------------------------------------------------
// Function:	Magnitude
// Description: Returns the magnitude
// ----------------------------------------------------------------
template <typename T>
F_INLINE T FQuaternion<T>::Magnitude(const FQuaternion<T>& q)
{
	return FMath::Sqrt(q.x*q.x + q.y*q.y + q.z*q.z + q.w*q.w);
}

// ----------------------------------------------------------------
// Function:	MagnitudeSqr
// Description: Returns the squared magnitude
// ----------------------------------------------------------------
template <typename T>
F_INLINE T FQuaternion<T>::MagnitudeSqr(const FQuaternion<T>& q)
{
	return q.x*q.x + q.y*q.y + q.z*q.z + q.w*q.w;
}

// ----------------------------------------------------------------
// Function:	Normalize
// Description: Returns normalized quaternion
// ----------------------------------------------------------------
template <typename T>
F_INLINE FQuaternion<T> FQuaternion<T>::Normalize(const FQuaternion<T>& q)
{
	const T MagnitudeSqr = q.x*q.x + q.y*q.y + q.z*q.z + q.w*q.w;
	F_ASSERT(MagnitudeSqr > T(0));
	const T MagnitudeRcp = FMath::SqrtRcp(MagnitudeSqr);

	return FQuaternion<T>(
		q.x * MagnitudeRcp,
		q.y * MagnitudeRcp,
		q.z * MagnitudeRcp,
		q.w * MagnitudeRcp
	);
}

// ----------------------------------------------------------------
// Function:	Conjugate
// Description: Returns the conjugate (inverse rotation)
// ----------------------------------------------------------------
template <typename T>
F_INLINE FQuaternion<T> FQuaternion<T>::Conjugate(const FQuaternion<T>& q)
{
	return FQuaternion<T>(-q.x, -q.y, -q.z, q.w);
}

// ----------------------------------------------------------------
// Function:	Inverse
// Description: Returns inverse quaternion
// ----------------------------------------------------------------
template <typename T>
F_INLINE FQuaternion<T> FQuaternion<T>::Inverse(const FQuaternion<T>& q)
{
	// For unit quaternions, inverse is equal to conjugate
	// For non-unit quaternions: q^-1 = conjugate(q) / |q|^2
	const T MagSqr = FQuaternion<T>::MagnitudeSqr(q);
	F_ASSERT(MagSqr > T(0));
	const T Scale = FMath::Rcp(MagSqr);

	return FQuaternion<T>(
		-q.x * Scale,
		-q.y * Scale,
		-q.z * Scale,
		q.w * Scale
	);
}

// ----------------------------------------------------------------
// Function:	Lerp
// Description: Linear interpolation between quaternions
// ----------------------------------------------------------------
template <typename T>
F_INLINE FQuaternion<T> FQuaternion<T>::Lerp(const FQuaternion<T>& q0, const FQuaternion<T>& q1, T t)
{
	// Choose the shortest path
	const T CosTheta = Dot(q0, q1);
	const FQuaternion<T> q1Adjusted = (CosTheta < T(0)) ? -q1 : q1;

	// Linear interpolation
	return FQuaternion<T>::Normalize({
		q0.x + t * (q1Adjusted.x - q0.x),
		q0.y + t * (q1Adjusted.y - q0.y),
		q0.z + t * (q1Adjusted.z - q0.z),
		q0.w + t * (q1Adjusted.w - q0.w)
	});
}

// ----------------------------------------------------------------
// Function:	Slerp
// Description: Spherical linear interpolation between quaternions
// ----------------------------------------------------------------
template <typename T>
F_INLINE FQuaternion<T> FQuaternion<T>::Slerp(const FQuaternion<T>& q0, const FQuaternion<T>& q1, T t)
{
	// Choose the shortest path
	T CosTheta = Dot(q0, q1);
	FQuaternion<T> q1Adjusted = q1;
	if (CosTheta < T(0))
	{
		q1Adjusted = -q1Adjusted;
		CosTheta = -CosTheta;
	}

	// If the quaternions are very close, fall back to linear interpolation
	if (CosTheta > SlerpThreshold)
	{
		return FQuaternion<T>::Normalize({
			q0.x + t * (q1Adjusted.x - q0.x),
			q0.y + t * (q1Adjusted.y - q0.y),
			q0.z + t * (q1Adjusted.z - q0.z),
			q0.w + t * (q1Adjusted.w - q0.w)
		});
	}

	// Spherical linear interpolation
	// 1.0 / Sin(Angle) = 1.0 / Sqrt(1 - Cos^2)
	const T Angle = FMath::ACos(CosTheta);
	const T InvSinAngle = FMath::SqrtRcp(T(1) - CosTheta * CosTheta);

	T SinTA, CosTA;
	FMath::SinCos(Angle * t, SinTA, CosTA);

	const T Scale1 = SinTA * InvSinAngle;
	const T Scale0 = CosTA - CosTheta * Scale1;

	return FQuaternion<T>(
		q0.x * Scale0 + q1Adjusted.x * Scale1,
		q0.y * Scale0 + q1Adjusted.y * Scale1,
		q0.z * Scale0 + q1Adjusted.z * Scale1,
		q0.w * Scale0 + q1Adjusted.w * Scale1
	);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#ifdef F_WITH_MATH_SIMD

// ----------------------------------------------------------------
// Function:	operator -
// Description: SIMD-optimized negation
// ----------------------------------------------------------------
template <>
F_INLINE FQuaternion<float32> FQuaternion<float32>::operator - () const
{
	return v128::Negate(v);
}

// ----------------------------------------------------------------
// Function:	operator +
// Description: SIMD-optimized addition
// ----------------------------------------------------------------
template <>
F_INLINE FQuaternion<float32> FQuaternion<float32>::operator + (const FQuaternion<float32>& q) const
{
	return v128::Add(v, q.v);
}

// ----------------------------------------------------------------
// Function:	operator -
// Description: SIMD-optimized subtraction
// ----------------------------------------------------------------
template <>
F_INLINE FQuaternion<float32> FQuaternion<float32>::operator - (const FQuaternion<float32>& q) const
{
	return v128::Sub(v, q.v);
}

// ----------------------------------------------------------------
// Function:	operator *
// Description: SIMD-optimized quaternion multiplication
// ----------------------------------------------------------------
template <>
F_INLINE FQuaternion<float32> FQuaternion<float32>::operator * (const FQuaternion<float32>& q) const
{
	const v128 q0 = v;
	const v128 q0_wwww = v128::Splat<3>(q0);
	const v128 q0_xxxx = v128::Splat<0>(q0);
	const v128 q0_yyyy = v128::Splat<1>(q0);
	const v128 q0_zzzz = v128::Splat<2>(q0);

	const v128 q1 = q.v;
	const v128 q1_wzyx = v128::Shuffle1<3, 2, 1, 0>(q1);
	const v128 q1_zwxy = v128::Shuffle1<2, 3, 0, 1>(q1);
	const v128 q1_yxwz = v128::Shuffle1<1, 0, 3, 2>(q1);
	const v128 q1_wzyx_signed = v128::Negate<0, 1, 0, 1>(q1_wzyx);
	const v128 q1_zwxy_signed = v128::Negate<0, 0, 1, 1>(q1_zwxy);
	const v128 q1_yxwz_signed = v128::Negate<1, 0, 0, 1>(q1_yxwz);

	const v128 t0 = v128::MulAdd(q0_xxxx, q1_wzyx_signed, v128::Mul(q0_wwww, q1));
	const v128 t1 = v128::MulAdd(q0_zzzz, q1_yxwz_signed, v128::Mul(q0_yyyy, q1_zwxy_signed));
	return v128::Add(t0, t1);
}

// ----------------------------------------------------------------
// Function:	operator *
// Description: SIMD-optimized 3D vector rotation
// ----------------------------------------------------------------
template <>
F_INLINE FVector3<float32> FQuaternion<float32>::operator * (const FVector3<float32>& Vector3) const
{
	const v128 q = v;
	const v128 q_w = v128::Splat<3>(q);
	const v128 Vector = v128::Load(Vector3.x, Vector3.y, Vector3.z, 0.0f);
	const v128 Cross1 = v128Util::Cross3(q, Vector);
	const v128 Cross2 = v128Util::Cross3(q, Cross1);
	const v128 Result = v128::Add(v128::Add(Vector, v128::Mul(v128::Add(q_w, q_w), Cross1)), v128::Add(Cross2, Cross2));

	return FVector3<float32>(
		v128::Extract<0>(Result),
		v128::Extract<1>(Result),
		v128::Extract<2>(Result)
	);
}

// ----------------------------------------------------------------
// Function:	operator *
// Description: SIMD-optimized 4D vector rotation
// ----------------------------------------------------------------
template <>
F_INLINE FVector4<float32> FQuaternion<float32>::operator * (const FVector4<float32>& Vector4) const
{
	const v128 q = v;
	const v128 q_w = v128::Splat<3>(q);
	const v128 Vector = Vector4.v;
	const v128 Cross1 = v128Util::Cross3(q, Vector);
	const v128 Cross2 = v128Util::Cross3(q, Cross1);
	return v128::ReplaceW(v128::Add(v128::Add(Vector, v128::Mul(v128::Add(q_w, q_w), Cross1)), v128::Add(Cross2, Cross2)), Vector);
}

// ----------------------------------------------------------------
// Function:	operator *
// Description: SIMD-optimized quaternion * scalar
// ----------------------------------------------------------------
template <>
F_INLINE FQuaternion<float32> operator * (const FQuaternion<float32>& q, float32 v)
{
	return v128::Mul(q.v, v128::Scalar(v));
}

// ----------------------------------------------------------------
// Function:	operator *
// Description: SIMD-optimized scalar * quaternion
// ----------------------------------------------------------------
template <>
F_INLINE FQuaternion<float32> operator * (float32 v, const FQuaternion<float32>& q)
{
	return v128::Mul(q.v, v128::Scalar(v));
}

// ----------------------------------------------------------------
// Function:	operator +=
// Description: SIMD-optimized add and assign
// ----------------------------------------------------------------
template <>
F_INLINE void FQuaternion<float32>::operator += (const FQuaternion<float32>& q)
{
	v = v128::Add(v, q.v);
}

// ----------------------------------------------------------------
// Function:	operator -=
// Description: SIMD-optimized subtract and assign
// ----------------------------------------------------------------
template <>
F_INLINE void FQuaternion<float32>::operator -= (const FQuaternion<float32>& q)
{
	v = v128::Sub(v, q.v);
}

// ----------------------------------------------------------------
// Function:	operator *=
// Description: SIMD-optimized multiply and assign by scalar
// ----------------------------------------------------------------
template <>
F_INLINE void FQuaternion<float32>::operator *= (float32 s)
{
	v = v128::Mul(v, v128::Scalar(s));
}

// ----------------------------------------------------------------
// Function:	operator ==
// Description: SIMD-optimized equality comparison
// ----------------------------------------------------------------
template <>
F_INLINE bool FQuaternion<float32>::operator == (const FQuaternion<float32>& q) const
{
	return v128::All(v128::CompareEQ(v, q.v));
}

// ----------------------------------------------------------------
// Function:	operator !=
// Description: SIMD-optimized inequality comparison
// ----------------------------------------------------------------
template <>
F_INLINE bool FQuaternion<float32>::operator != (const FQuaternion<float32>& q) const
{
	return v128::Any(v128::CompareNEQ(v, q.v));
}

// ----------------------------------------------------------------
// Function:	operator =
// Description: SIMD-optimized assignment
// ----------------------------------------------------------------
template <>
F_INLINE const FQuaternion<float32>& FQuaternion<float32>::operator = (const FQuaternion<float32>& q)
{
	v = q.v;
	return *this;
}

// ----------------------------------------------------------------
// Function:	Dot
// Description: SIMD-optimized dot product
// ----------------------------------------------------------------
template <>
F_INLINE float32 FQuaternion<float32>::Dot(const FQuaternion<float32>& a, const FQuaternion<float32>& b)
{
	return v128::Extract<0>(v128::Dot4(a.v, b.v));
}

// ----------------------------------------------------------------
// Function:	Magnitude
// Description: SIMD-optimized magnitude
// ----------------------------------------------------------------
template <>
F_INLINE float32 FQuaternion<float32>::Magnitude(const FQuaternion<float32>& q)
{
	return FMath::Sqrt(v128::Extract<0>(v128::Dot4(q.v, q.v)));
}

// ----------------------------------------------------------------
// Function:	MagnitudeSqr
// Description: SIMD-optimized squared magnitude
// ----------------------------------------------------------------
template <>
F_INLINE float32 FQuaternion<float32>::MagnitudeSqr(const FQuaternion<float32>& q)
{
	return v128::Extract<0>(v128::Dot4(q.v, q.v));
}

// ----------------------------------------------------------------
// Function:	Normalize
// Description: SIMD-optimized normalization
// ----------------------------------------------------------------
template <>
F_INLINE FQuaternion<float32> FQuaternion<float32>::Normalize(const FQuaternion<float32>& q)
{
	return v128Util::Normalize(q.v);
}

// ----------------------------------------------------------------
// Function:	Conjugate
// Description: SIMD-optimized conjugate
// ----------------------------------------------------------------
template <>
F_INLINE FQuaternion<float32> FQuaternion<float32>::Conjugate(const FQuaternion<float32>& q)
{
	return v128::Negate<1,1,1,0>(q.v);
}

// ----------------------------------------------------------------
// Function:	Inverse
// Description: SIMD-optimized inverse
// ----------------------------------------------------------------
template <>
F_INLINE FQuaternion<float32> FQuaternion<float32>::Inverse(const FQuaternion<float32>& q)
{
	const v128 MagnitudeSqr = v128::Dot4(q.v, q.v);
	const v128 Conjugate = v128::Negate<1,1,1,0>(q.v);
	return v128::Mul(Conjugate, v128::RcpEst(MagnitudeSqr));
}

// ----------------------------------------------------------------
// Function:	Lerp
// Description: SIMD-optimized linear interpolation
// ----------------------------------------------------------------
template <>
F_INLINE FQuaternion<float32> FQuaternion<float32>::Lerp(const FQuaternion<float32>& q0, const FQuaternion<float32>& q1, float32 t)
{
	const v128 IsNegative = v128::CompareL(v128::Dot4(q0.v, q1.v), v128::Zero());
	const v128 q1Adjusted = v128::Select(q1.v, v128::Negate(q1.v), IsNegative);
	const v128 Result = v128::MulAdd(v128::Sub(q1Adjusted, q0.v), v128::Scalar(t), q0.v);
	return v128Util::Normalize(Result);
}

// ----------------------------------------------------------------
// Function:	Slerp
// Description: SIMD-optimized spherical linear interpolation
// ----------------------------------------------------------------
template <>
F_INLINE FQuaternion<float32> FQuaternion<float32>::Slerp(const FQuaternion<float32>& q0, const FQuaternion<float32>& q1, float32 t)
{
	// Choose the shortest path
	float32 CosTheta = Dot(q0, q1);
	v128 q1Adjusted = q1.v;
	if (CosTheta < 0.0f)
	{
		q1Adjusted = v128::Negate(q1Adjusted);
		CosTheta = -CosTheta;
	}

	// If the quaternions are very close, fall back to linear interpolation
	if (CosTheta > SlerpThreshold)
		return v128Util::Normalize(v128::MulAdd(v128::Sub(q1Adjusted, q0.v), v128::Scalar(t), q0.v));

	// Spherical linear interpolation
	// 1.0 / Sin(Angle) = 1.0 / Sqrt(1 - Cos^2)
	const float32 Angle = FMath::ACos(CosTheta);
	const float32 InvSinAngle = FMath::SqrtRcp(1.0f - CosTheta * CosTheta);

	float32 SinTA, CosTA;
	FMath::SinCos(Angle * t, SinTA, CosTA);

	const float32 Scale1 = SinTA * InvSinAngle;
	const float32 Scale0 = CosTA - CosTheta * Scale1;

	v128 Result;
	Result = v128::Mul(q0.v, v128::Scalar(Scale0));
	Result = v128::MulAdd(q1Adjusted, v128::Scalar(Scale1), Result);
	return Result;
}

#endif // F_WITH_MATH_SIMD

// Type definitions for common quaternion types
using quat = FQuaternion<float32>;
