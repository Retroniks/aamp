// ----------------------------------------------------------------
// File: transform.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include "quaternion.h"
#include "vec4.h"
#include "mat4.h"

// ----------------------------------------------------------------
// Class:		FTransform
// Description: Represents the position and orientation of a 3D object.
//				Stores a position as FVector4 (xyz = position, w = 1)
//				and an orientation as a unit FQuaternion.
// ----------------------------------------------------------------
template <typename T>
class FTransform
{
public:
	// Construct identity transform
	constexpr FTransform();
	// Construct from position only (identity orientation)
	explicit constexpr FTransform(const FVector4<T>& Position);
	// Construct from orientation only (zero position)
	explicit constexpr FTransform(const FQuaternion<T>& Orientation);
	// Construct from position and orientation
	constexpr FTransform(const FVector4<T>& Position, const FQuaternion<T>& Orientation);
	// Construct from a 4x4 matrix (extracts translation and rotation; matrix must be orthonormal)
	explicit FTransform(const FMatrix4x4<T>& Matrix);
	// Copy constructor
	constexpr FTransform(const FTransform<T>& Other);

	// Assign transform
	const FTransform<T>& operator = (const FTransform<T>& Other);
	// Compose transforms: applies Other's rotation then this rotation, combines translations
	FTransform<T> operator * (const FTransform<T>& Other) const;
	// Compose and assign
	void operator *= (const FTransform<T>& Other);
	// Compare equality
	bool operator == (const FTransform<T>& Other) const;
	// Compare inequality
	bool operator != (const FTransform<T>& Other) const;

	// Transform a 3D point (applies rotation then translation)
	FVector4<T> TransformPoint(const FVector4<T>& Point) const;
	// Transform a 3D direction (applies rotation only, ignores translation)
	FVector4<T> TransformDirection(const FVector4<T>& Direction) const;

	// Sets the position (w is forced to 1)
	F_INLINE void SetPosition(const FVector4<T>& Position) { m_Position = FVector4<T>::ReplaceW(Position, T(1)); }
	// Sets the orientation
	F_INLINE void SetOrientation(const FQuaternion<T>& Orientation) { F_ASSERT(FQuaternion<T>::IsNormalized(Orientation)); m_Orientation = Orientation; }
	// Returns the position
	F_INLINE const FVector4<T>& GetPosition() const { return m_Position; }
	// Returns the orientation quaternion
	F_INLINE const FQuaternion<T>& GetOrientation() const { return m_Orientation; }

	// Returns the local X-axis (right vector)
	FVector4<T> GetRightAxis() const;
	// Returns the local Y-axis (up vector)
	FVector4<T> GetUpAxis() const;
	// Returns the local Z-axis (forward vector)
	FVector4<T> GetForwardAxis() const;
	// Converts this transform to a 4x4 TRS matrix
	FMatrix4x4<T> ToMatrix() const;

	// Returns an identity transform
	static constexpr FTransform<T> ConstructIdentity();
	// Constructs a transform from a 4x4 matrix (extracts translation and rotation; matrix must be orthonormal)
	static FTransform<T> ConstructFromMatrix(const FMatrix4x4<T>& Matrix);
	// Returns the inverse transform (inverse rotation, negated and rotated position)
	static FTransform<T> Inverse(const FTransform<T>& Transform);
	// Linearly interpolates position and Slerps orientation
	static FTransform<T> Lerp(const FTransform<T>& A, const FTransform<T>& B, T t);

private:
	FVector4<T> m_Position; // Position (w = 1)
	FQuaternion<T> m_Orientation; // Unit quaternion representing orientation
};

// ----------------------------------------------------------------
// Function:	FTransform
// Description: Construct identity transform
// ----------------------------------------------------------------
template <typename T>
F_INLINE constexpr FTransform<T>::FTransform()
	: m_Position(T(0), T(0), T(0), T(1))
	, m_Orientation(FQuaternion<T>::ConstructIdentity())
{
}

// ----------------------------------------------------------------
// Function:	FTransform
// Description: Construct from position only
// ----------------------------------------------------------------
template <typename T>
F_INLINE constexpr FTransform<T>::FTransform(const FVector4<T>& Position)
	: m_Position(FVector4<T>::ReplaceW(Position, T(1)))
	, m_Orientation(FQuaternion<T>::ConstructIdentity())
{
}

// ----------------------------------------------------------------
// Function:	FTransform
// Description: Construct from orientation only
// ----------------------------------------------------------------
template <typename T>
F_INLINE constexpr FTransform<T>::FTransform(const FQuaternion<T>& Orientation)
	: m_Position(T(0), T(0), T(0), T(1))
	, m_Orientation(Orientation)
{
}

// ----------------------------------------------------------------
// Function:	FTransform
// Description: Construct from position and orientation
// ----------------------------------------------------------------
template <typename T>
F_INLINE constexpr FTransform<T>::FTransform(const FVector4<T>& Position, const FQuaternion<T>& Orientation)
	: m_Position(FVector4<T>::ReplaceW(Position, T(1)))
	, m_Orientation(Orientation)
{
}

// ----------------------------------------------------------------
// Function:	FTransform
// Description: Construct from a 4x4 matrix (must be orthonormal rotation + translation)
// ----------------------------------------------------------------
template <typename T>
F_INLINE FTransform<T>::FTransform(const FMatrix4x4<T>& Matrix)
{
	*this = FTransform<T>::ConstructFromMatrix(Matrix);
}

// ----------------------------------------------------------------
// Function:	FTransform
// Description: Copy constructor
// ----------------------------------------------------------------
template <typename T>
F_INLINE constexpr FTransform<T>::FTransform(const FTransform<T>& Other)
	: m_Position(Other.m_Position)
	, m_Orientation(Other.m_Orientation)
{
}

// ----------------------------------------------------------------
// Function:	operator =
// Description: Assignment
// ----------------------------------------------------------------
template <typename T>
F_INLINE const FTransform<T>& FTransform<T>::operator = (const FTransform<T>& Other)
{
	m_Position = Other.m_Position;
	m_Orientation = Other.m_Orientation;
	return *this;
}

// ----------------------------------------------------------------
// Function:	operator *
// Description: Compose two transforms.
//              Result = this * Other applies Other first, then this.
//              Position: this.Pos + this.Rot * Other.Pos
//              Orientation: this.Rot * Other.Rot
// ----------------------------------------------------------------
template <typename T>
F_INLINE FTransform<T> FTransform<T>::operator * (const FTransform<T>& Other) const
{
	const FVector4<T> RotatedOtherPos = m_Orientation * Other.m_Position;
	return FTransform<T>(
		FVector4<T>(
			m_Position.x + RotatedOtherPos.x,
			m_Position.y + RotatedOtherPos.y,
			m_Position.z + RotatedOtherPos.z,
			T(1)
		),
		m_Orientation * Other.m_Orientation
	);
}

// ----------------------------------------------------------------
// Function:	operator *=
// Description: Compose and assign
// ----------------------------------------------------------------
template <typename T>
F_INLINE void FTransform<T>::operator *= (const FTransform<T>& Other)
{
	const FVector4<T> RotatedOtherPos = m_Orientation * Other.m_Position;
	m_Position = FVector4<T>(m_Position.x + RotatedOtherPos.x, m_Position.y + RotatedOtherPos.y, m_Position.z + RotatedOtherPos.z, T(1));
	m_Orientation *= Other.m_Orientation;
}

// ----------------------------------------------------------------
// Function:	operator ==
// Description: Compare equality
// ----------------------------------------------------------------
template <typename T>
F_INLINE bool FTransform<T>::operator == (const FTransform<T>& Other) const
{
	return m_Position == Other.m_Position && m_Orientation == Other.m_Orientation;
}

// ----------------------------------------------------------------
// Function:	operator !=
// Description: Compare inequality
// ----------------------------------------------------------------
template <typename T>
F_INLINE bool FTransform<T>::operator != (const FTransform<T>& Other) const
{
	return m_Position != Other.m_Position || m_Orientation != Other.m_Orientation;
}

// ----------------------------------------------------------------
// Function:	TransformPoint
// Description: Rotate then translate a point
// ----------------------------------------------------------------
template <typename T>
F_INLINE FVector4<T> FTransform<T>::TransformPoint(const FVector4<T>& Point) const
{
	const FVector4<T> Rotated = m_Orientation * FVector4<T>::ReplaceW(Point, T(0));
	return FVector4<T>(
		Rotated.x + m_Position.x,
		Rotated.y + m_Position.y,
		Rotated.z + m_Position.z,
		T(1)
	);
}

// ----------------------------------------------------------------
// Function:	TransformDirection
// Description: Rotate a direction (no translation applied)
// ----------------------------------------------------------------
template <typename T>
F_INLINE FVector4<T> FTransform<T>::TransformDirection(const FVector4<T>& Direction) const
{
	return m_Orientation * FVector4<T>::ReplaceW(Direction, T(0));
}

// ----------------------------------------------------------------
// Function:	ToMatrix
// Description: Convert transform to a 4x4 column-major matrix
// ----------------------------------------------------------------
template <typename T>
F_INLINE FMatrix4x4<T> FTransform<T>::ToMatrix() const
{
	const T x = m_Orientation.x;
	const T y = m_Orientation.y;
	const T z = m_Orientation.z;
	const T w = m_Orientation.w;

	const T x2 = x + x;
	const T y2 = y + y;
	const T z2 = z + z;

	const T xx = x * x2;
	const T xy = x * y2;
	const T xz = x * z2;
	const T yy = y * y2;
	const T yz = y * z2;
	const T zz = z * z2;
	const T wx = w * x2;
	const T wy = w * y2;
	const T wz = w * z2;

	return FMatrix4x4<T>(
		FVector4<T>(T(1) - (yy + zz), xy + wz, xz - wy, T(0)),
		FVector4<T>(xy - wz, T(1) - (xx + zz),	yz + wx, T(0)),
		FVector4<T>(xz + wy, yz - wx, T(1) - (xx + yy),	T(0)),
		FVector4<T>(m_Position.x, m_Position.y, m_Position.z, T(1))
	);
}

// ----------------------------------------------------------------
// Function:	ConstructIdentity
// Description: Returns an identity transform
// ----------------------------------------------------------------
template <typename T>
F_INLINE constexpr FTransform<T> FTransform<T>::ConstructIdentity()
{
	return FTransform<T>();
}

// ----------------------------------------------------------------
// Function:	ConstructFromMatrix
// Description: Extracts position and orientation from a 4x4 matrix.
//              The upper-left 3x3 must be orthonormal (rotation only).
// ----------------------------------------------------------------
template <typename T>
F_INLINE FTransform<T> FTransform<T>::ConstructFromMatrix(const FMatrix4x4<T>& Matrix)
{
	F_ASSERT_MSG(Matrix.IsOrthonormal(), "Matrix 3x3 must be orthonormal (no scale or shear)");

	const FVector4<T> Position(Matrix.GetTranslation(), T(1));

	const T m00 = Matrix[0][0];
	const T m10 = Matrix[1][0];
	const T m20 = Matrix[2][0];
	const T m01 = Matrix[0][1];
	const T m11 = Matrix[1][1];
	const T m21 = Matrix[2][1];
	const T m02 = Matrix[0][2];
	const T m12 = Matrix[1][2];
	const T m22 = Matrix[2][2];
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

	return FTransform<T>(Position, FQuaternion<T>::Normalize(q));
}

// ----------------------------------------------------------------
// Function:	Inverse
// Description: Returns the inverse transform:
//              InvRot = Conjugate(Rot)
//              InvPos = -(InvRot * Pos)
// ----------------------------------------------------------------
template <typename T>
F_INLINE FTransform<T> FTransform<T>::Inverse(const FTransform<T>& Transform)
{
	const FQuaternion<T> InvRot = FQuaternion<T>::Conjugate(Transform.m_Orientation);
	const FVector4<T> InvPos = InvRot * FVector4<T>::ReplaceW(-Transform.m_Position, T(0));
	return FTransform<T>(FVector4<T>::ReplaceW(InvPos, T(1)), InvRot);
}

// ----------------------------------------------------------------
// Function:	Lerp
// Description: Linearly interpolates position and spherically interpolates orientation
// ----------------------------------------------------------------
template <typename T>
F_INLINE FTransform<T> FTransform<T>::Lerp(const FTransform<T>& A, const FTransform<T>& B, T t)
{
	const FVector4<T> Position(
		A.m_Position.x + t * (B.m_Position.x - A.m_Position.x),
		A.m_Position.y + t * (B.m_Position.y - A.m_Position.y),
		A.m_Position.z + t * (B.m_Position.z - A.m_Position.z),
		T(1)
	);
	const FQuaternion<T> Orientation = FQuaternion<T>::Slerp(A.m_Orientation, B.m_Orientation, t);
	return FTransform<T>(Position, Orientation);
}

// ----------------------------------------------------------------
// Function:	GetRightAxis
// Description: Returns the local X-axis (right vector)
// ----------------------------------------------------------------
template <typename T>
F_INLINE FVector4<T> FTransform<T>::GetRightAxis() const
{
	return m_Orientation * FVector4<T>(T(1), T(0), T(0), T(0));
}

// ----------------------------------------------------------------
// Function:	GetUpAxis
// Description: Returns the local Y-axis (up vector)
// ----------------------------------------------------------------
template <typename T>
F_INLINE FVector4<T> FTransform<T>::GetUpAxis() const
{
	return m_Orientation * FVector4<T>(T(0), T(1), T(0), T(0));
}

// ----------------------------------------------------------------
// Function:	GetForwardAxis
// Description: Returns the local Z-axis (forward vector)
// ----------------------------------------------------------------
template <typename T>
F_INLINE FVector4<T> FTransform<T>::GetForwardAxis() const
{
	return m_Orientation * FVector4<T>(T(0), T(0), T(1), T(0));
}

// Type definitions for common transform types
using transform = FTransform<float32>;

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#ifdef F_WITH_MATH_SIMD

// ----------------------------------------------------------------
// Function:	operator *
// Description: N/A
// ----------------------------------------------------------------
template <>
F_INLINE FTransform<float32> FTransform<float32>::operator * (const FTransform<float32>& Other) const
{
	const FVector4<T> RotatedOtherPos = m_Orientation * Other.m_Position;
	return FTransform<T>(
		m_Position = FVector4<T>::ReplaceW(m_Position + RotatedOtherPos, T(1)),
		m_Orientation * Other.m_Orientation
	);
}

// ----------------------------------------------------------------
// Function:	operator *=
// Description: N/A
// ----------------------------------------------------------------
template <>
F_INLINE void FTransform<float32>::operator *= (const FTransform<float32>& Other)
{
	const FVector4<T> RotatedOtherPos = m_Orientation * Other.m_Position;
	m_Position = FVector4<T>::ReplaceW(m_Position + RotatedOtherPos, T(1));
	m_Orientation *= Other.m_Orientation;
}

// ----------------------------------------------------------------
// Function:	TransformPoint
// Description: N/A
// ----------------------------------------------------------------
template <>
F_INLINE FVector4<float32> FTransform<float32>::TransformPoint(const FVector4<float32>& Point) const
{
	const FVector4<float32> PointDir(FVector4<float32>::ReplaceW(Point, 0.0f));
	const FVector4<float32> Rotated = m_Orientation * PointDir;
	return FVector4<float32>::ReplaceW(Rotated + m_Position, 1.0f);
}

// ----------------------------------------------------------------
// Function:	Lerp
// Description: SIMD-optimized lerp: position lerp + orientation Slerp
// ----------------------------------------------------------------
template <>
F_INLINE FTransform<float32> FTransform<float32>::Lerp(const FTransform<float32>& A, const FTransform<float32>& B, float32 t)
{
	const v128 LerpPosition = v128::MulAdd(v128::Sub(B.m_Position.v, A.m_Position.v), v128::Scalar(t), A.m_Position.v);
	const v128 Position = v128::ReplaceW(LerpPosition, v128::Scalar(1.0f));
	const FQuaternion<float32> Orientation = FQuaternion<float32>::Slerp(A.m_Orientation, B.m_Orientation, t);
	return FTransform<float32>(Position, Orientation);
}

// ----------------------------------------------------------------
// Function:	ToMatrix
// Description: SIMD-optimized conversion to 4x4 column-major matrix.
//              Builds all four columns as v128 registers with no scalar extraction.
//              Off-diagonal sums/differences and diagonal terms are computed via
//              Shuffle/Select/ConcatLow/ConcatHigh into final column vectors.
// ----------------------------------------------------------------
template <>
F_INLINE FMatrix4x4<float32> FTransform<float32>::ToMatrix() const
{
	const v128 q    = m_Orientation.v;
	const v128 Two  = v128::Scalar(2.0f);
	const v128 One  = v128::Scalar(1.0f);
	const v128 Zer  = v128::Zero();

	// Product vectors: q[i] * q * 2
	// Qx2 = (xx, xy, xz, wx)*2,  Qy2 = (xy, yy, yz, wy)*2
	// Qz2 = (xz, yz, zz, wz)*2,  Qw2 = (wx, wy, wz, ww)*2
	const v128 Qx2 = v128::Mul(q, v128::Mul(v128::Splat<0>(q), Two));
	const v128 Qy2 = v128::Mul(q, v128::Mul(v128::Splat<1>(q), Two));
	const v128 Qz2 = v128::Mul(q, v128::Mul(v128::Splat<2>(q), Two));
	const v128 Qw2 = v128::Mul(q, v128::Mul(v128::Splat<3>(q), Two));

	// SumD_A = (xy, xz, yz, 0),  SumD_B = (wz, wy, wx, 0)
	const v128 SumD_A = v128::ReplaceW(v128::Shuffle2<1,2,2,0>(Qx2, Qy2), Zer);
	const v128 SumD_B = v128::ReplaceW(v128::Shuffle2<2,1,0,0>(Qw2, Qw2), Zer);
	// SumD = (xy+wz, xz+wy, yz+wx, 0),  DifD = (xy-wz, xz-wy, yz-wx, 0)
	const v128 SumD = v128::Add(SumD_A, SumD_B);
	const v128 DifD = v128::Sub(SumD_A, SumD_B);

	// CL = (xy+wz, xz+wy, xy-wz, xz-wy),  CH = (yz+wx, 0, yz-wx, 0)
	const v128 CL = v128::ConcatLow(SumD, DifD);
	const v128 CH = v128::ConcatHigh(SumD, DifD);

	// DiagProds = (xx, yy, zz, 0)
	const v128 DiagProds = v128::ReplaceW(
		v128::Select<0,0,1,0>(v128::Select<0,1,0,0>(Qx2, Qy2), Qz2), Zer);

	// DiagSums = (yy+zz, xx+zz, xx+yy, 0),  DiagOnes = (1-yy-zz, 1-xx-zz, 1-xx-yy, 1)
	const v128 ShufA    = v128::ReplaceW(v128::Shuffle1<1,0,0,0>(DiagProds), Zer);
	const v128 ShufB    = v128::ReplaceW(v128::Shuffle1<2,2,1,0>(DiagProds), Zer);
	const v128 DiagSums = v128::Add(ShufA, ShufB);
	const v128 DiagOnes = v128::Sub(One, DiagSums);

	// Col0 = (1-yy-zz, xy+wz, xz-wy, 0)
	const v128 C0_base = v128::ReplaceW(v128::Shuffle1<0,0,3,0>(CL), Zer);
	const v128 Col0    = v128::Select<1,0,0,0>(C0_base, DiagOnes);

	// Col1 = (xy-wz, 1-xx-zz, yz+wx, 0)
	const v128 C1_base = v128::ReplaceW(v128::Shuffle2<2,2,0,0>(CL, CH), Zer);
	const v128 Col1    = v128::Select<0,1,0,0>(C1_base, DiagOnes);

	// Col2 = (xz+wy, yz-wx, 1-xx-yy, 0)
	const v128 C2_S1  = v128::Shuffle1<1,1,1,0>(CL);
	const v128 C2_S2  = v128::Shuffle1<2,2,2,0>(CH);
	const v128 C2_AB  = v128::Select<0,1,0,0>(C2_S1, C2_S2);
	const v128 C2_fix = v128::Select<0,0,1,0>(C2_AB, DiagOnes);
	const v128 Col2   = v128::ReplaceW(C2_fix, Zer);

	return FMatrix4x4<float32>(Col0, Col1, Col2, m_Position.v);
}

#endif // F_WITH_MATH_SIMD
