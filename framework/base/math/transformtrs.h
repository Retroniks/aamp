// ----------------------------------------------------------------
// File: transformtrs.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include "transformtr.h"

// ----------------------------------------------------------------
// Class:		FTransformTRS
// Description: Represents the position, orientation and uniform scale of a 3D object
// ----------------------------------------------------------------
template <typename T>
class FTransformTRS
{
public:
	// Construct identity transform (scale = 1)
	constexpr FTransformTRS();
	// Construct from position only (identity orientation, scale = 1)
	explicit constexpr FTransformTRS(const FVector4<T>& Position);
	// Construct from orientation only (zero position, scale = 1)
	explicit constexpr FTransformTRS(const FQuaternion<T>& Orientation);
	// Construct from scale only (zero position, identity orientation)
	explicit constexpr FTransformTRS(T Scale);
	// Construct from position, orientation, and scale
	constexpr FTransformTRS(const FVector4<T>& Position, const FQuaternion<T>& Orientation, T Scale = T(1));
	// Construct from a 4x4 matrix (extracts translation, rotation, and uniform scale; 3x3 must be orthogonal with uniform scale)
	explicit FTransformTRS(const FMatrix4x4<T>& Matrix);
	// Construct from a FTransformTR (scale = 1)
	explicit constexpr FTransformTRS(const FTransformTR<T>& Transform);
	// Copy constructor
	constexpr FTransformTRS(const FTransformTRS<T>& Other);

	// Assign transform
	const FTransformTRS<T>& operator = (const FTransformTRS<T>& Other);
	// Compose transforms: applies Other's scale+rotation+translation then this
	FTransformTRS<T> operator * (const FTransformTRS<T>& Other) const;
	// Compose and assign
	void operator *= (const FTransformTRS<T>& Other);
	// Compare equality
	bool operator == (const FTransformTRS<T>& Other) const;
	// Compare inequality
	bool operator != (const FTransformTRS<T>& Other) const;

	// Transform a 3D point (applies scale, rotation, then translation)
	FVector4<T> TransformPoint(const FVector4<T>& Point) const;
	// Transform a 3D direction (applies scale and rotation, ignores translation)
	FVector4<T> TransformDirection(const FVector4<T>& Direction) const;

	// Sets the position (preserves scale in w)
	F_INLINE void SetPosition(const FVector4<T>& Position) { m_PositionScale.x = Position.x; m_PositionScale.y = Position.y; m_PositionScale.z = Position.z; }
	// Sets the orientation
	F_INLINE void SetOrientation(const FQuaternion<T>& Orientation) { F_ASSERT(FQuaternion<T>::IsNormalized(Orientation)); m_Orientation = Orientation; }
	// Sets the uniform scale
	F_INLINE void SetScale(T Scale) { m_PositionScale.w = Scale; }
	// Returns the position (xyz from storage, w forced to 1)
	F_INLINE FVector4<T> GetPosition() const { return FVector4<T>(m_PositionScale.x, m_PositionScale.y, m_PositionScale.z, T(1)); }
	// Returns the uniform scale
	F_INLINE T GetScale() const { return m_PositionScale.w; }
	// Returns the raw position+scale vector (xyz = position, w = scale)
	F_INLINE const FVector4<T>& GetPositionScale() const { return m_PositionScale; }
	// Returns the orientation quaternion
	F_INLINE const FQuaternion<T>& GetOrientation() const { return m_Orientation; }

	// Returns the local X-axis (right vector, rotation only)
	FVector4<T> GetRightAxis() const;
	// Returns the local Y-axis (up vector, rotation only)
	FVector4<T> GetUpAxis() const;
	// Returns the local Z-axis (forward vector, rotation only)
	FVector4<T> GetForwardAxis() const;
	// Converts this transform to a 4x4 TRS matrix
	FMatrix4x4<T> ToMatrix() const;

	// Returns an identity transform
	static constexpr FTransformTRS<T> ConstructIdentity();
	// Constructs a transform from a 4x4 matrix (extracts translation, rotation, and uniform scale)
	static FTransformTRS<T> ConstructFromMatrix(const FMatrix4x4<T>& Matrix);
	// Returns the inverse transform
	static FTransformTRS<T> Inverse(const FTransformTRS<T>& Transform);
	// Linearly interpolates position and scale, Slerps orientation
	static FTransformTRS<T> Lerp(const FTransformTRS<T>& A, const FTransformTRS<T>& B, T t);

private:
	FVector4<T> m_PositionScale; // xyz = position, w = uniform scale
	FQuaternion<T> m_Orientation; // Unit quaternion representing orientation
};

// ----------------------------------------------------------------
// Function:	FTransformTRS
// Description: Construct identity transform
// ----------------------------------------------------------------
template <typename T>
F_INLINE constexpr FTransformTRS<T>::FTransformTRS()
	: m_PositionScale(T(0), T(0), T(0), T(1))
	, m_Orientation(FQuaternion<T>::ConstructIdentity())
{
}

// ----------------------------------------------------------------
// Function:	FTransformTRS
// Description: Construct from position only (scale = 1)
// ----------------------------------------------------------------
template <typename T>
F_INLINE constexpr FTransformTRS<T>::FTransformTRS(const FVector4<T>& Position)
	: m_PositionScale(Position.x, Position.y, Position.z, T(1))
	, m_Orientation(FQuaternion<T>::ConstructIdentity())
{
}

// ----------------------------------------------------------------
// Function:	FTransformTRS
// Description: Construct from orientation only
// ----------------------------------------------------------------
template <typename T>
F_INLINE constexpr FTransformTRS<T>::FTransformTRS(const FQuaternion<T>& Orientation)
	: m_PositionScale(T(0), T(0), T(0), T(1))
	, m_Orientation(Orientation)
{
}

// ----------------------------------------------------------------
// Function:	FTransformTRS
// Description: Construct from scale only
// ----------------------------------------------------------------
template <typename T>
F_INLINE constexpr FTransformTRS<T>::FTransformTRS(T Scale)
	: m_PositionScale(T(0), T(0), T(0), Scale)
	, m_Orientation(FQuaternion<T>::ConstructIdentity())
{
}

// ----------------------------------------------------------------
// Function:	FTransformTRS
// Description: Construct from position, orientation, and scale
// ----------------------------------------------------------------
template <typename T>
F_INLINE constexpr FTransformTRS<T>::FTransformTRS(const FVector4<T>& Position, const FQuaternion<T>& Orientation, T Scale)
	: m_PositionScale(Position.x, Position.y, Position.z, Scale)
	, m_Orientation(Orientation)
{
}

// ----------------------------------------------------------------
// Function:	FTransformTRS
// Description: Construct from a 4x4 matrix
// ----------------------------------------------------------------
template <typename T>
F_INLINE FTransformTRS<T>::FTransformTRS(const FMatrix4x4<T>& Matrix)
{
	*this = FTransformTRS<T>::ConstructFromMatrix(Matrix);
}

// ----------------------------------------------------------------
// Function:	FTransformTRS
// Description: Construct from a FTransformTR (scale = 1)
// ----------------------------------------------------------------
template <typename T>
F_INLINE constexpr FTransformTRS<T>::FTransformTRS(const FTransformTR<T>& Transform)
	: m_PositionScale(Transform.GetPosition().x, Transform.GetPosition().y, Transform.GetPosition().z, T(1))
	, m_Orientation(Transform.GetOrientation())
{
}

// ----------------------------------------------------------------
// Function:	FTransformTRS
// Description: Copy constructor
// ----------------------------------------------------------------
template <typename T>
F_INLINE constexpr FTransformTRS<T>::FTransformTRS(const FTransformTRS<T>& Other)
	: m_PositionScale(Other.m_PositionScale)
	, m_Orientation(Other.m_Orientation)
{
}

// ----------------------------------------------------------------
// Function:	operator =
// Description: Assignment
// ----------------------------------------------------------------
template <typename T>
F_INLINE const FTransformTRS<T>& FTransformTRS<T>::operator = (const FTransformTRS<T>& Other)
{
	m_PositionScale = Other.m_PositionScale;
	m_Orientation = Other.m_Orientation;
	return *this;
}

// ----------------------------------------------------------------
// Function:	operator *
// Description: Compose two transforms.
//              Result = this * Other applies Other first, then this.
//              Position: this.Pos + this.Rot * (this.Scale * Other.Pos)
//              Orientation: this.Rot * Other.Rot
//              Scale: this.Scale * Other.Scale
// ----------------------------------------------------------------
template <typename T>
F_INLINE FTransformTRS<T> FTransformTRS<T>::operator * (const FTransformTRS<T>& Other) const
{
	const T Scale = m_PositionScale.w;
	const FVector4<T> RotatedOtherPos = m_Orientation * FVector4<T>(Other.m_PositionScale.x * Scale, Other.m_PositionScale.y * Scale, Other.m_PositionScale.z * Scale, T(0));
	return FTransformTRS<T>(
		FVector4<T>(
			m_PositionScale.x + RotatedOtherPos.x,
			m_PositionScale.y + RotatedOtherPos.y,
			m_PositionScale.z + RotatedOtherPos.z,
			T(1)
		),
		m_Orientation * Other.m_Orientation,
		Scale * Other.m_PositionScale.w
	);
}

// ----------------------------------------------------------------
// Function:	operator *=
// Description: Compose and assign
// ----------------------------------------------------------------
template <typename T>
F_INLINE void FTransformTRS<T>::operator *= (const FTransformTRS<T>& Other)
{
	const T Scale = m_PositionScale.w;
	const FVector4<T> RotatedOtherPos = m_Orientation * FVector4<T>(Other.m_PositionScale.x * Scale, Other.m_PositionScale.y * Scale, Other.m_PositionScale.z * Scale, T(0));
	m_PositionScale = FVector4<T>(m_PositionScale.x + RotatedOtherPos.x, m_PositionScale.y + RotatedOtherPos.y, m_PositionScale.z + RotatedOtherPos.z, Scale * Other.m_PositionScale.w);
	m_Orientation *= Other.m_Orientation;
}

// ----------------------------------------------------------------
// Function:	operator ==
// Description: Compare equality
// ----------------------------------------------------------------
template <typename T>
F_INLINE bool FTransformTRS<T>::operator == (const FTransformTRS<T>& Other) const
{
	return m_PositionScale == Other.m_PositionScale && m_Orientation == Other.m_Orientation;
}

// ----------------------------------------------------------------
// Function:	operator !=
// Description: Compare inequality
// ----------------------------------------------------------------
template <typename T>
F_INLINE bool FTransformTRS<T>::operator != (const FTransformTRS<T>& Other) const
{
	return m_PositionScale != Other.m_PositionScale || m_Orientation != Other.m_Orientation;
}

// ----------------------------------------------------------------
// Function:	TransformPoint
// Description: Scale, rotate, then translate a point
// ----------------------------------------------------------------
template <typename T>
F_INLINE FVector4<T> FTransformTRS<T>::TransformPoint(const FVector4<T>& Point) const
{
	const T Scale = m_PositionScale.w;
	const FVector4<T> Rotated = m_Orientation * FVector4<T>(Point.x * Scale, Point.y * Scale, Point.z * Scale, T(0));
	return FVector4<T>(
		Rotated.x + m_PositionScale.x,
		Rotated.y + m_PositionScale.y,
		Rotated.z + m_PositionScale.z,
		T(1)
	);
}

// ----------------------------------------------------------------
// Function:	TransformDirection
// Description: Scale and rotate a direction (no translation applied)
// ----------------------------------------------------------------
template <typename T>
F_INLINE FVector4<T> FTransformTRS<T>::TransformDirection(const FVector4<T>& Direction) const
{
	const T Scale = m_PositionScale.w;
	return m_Orientation * FVector4<T>(Direction.x * Scale, Direction.y * Scale, Direction.z * Scale, T(0));
}

// ----------------------------------------------------------------
// Function:	ToMatrix
// Description: Convert transform to a 4x4 column-major TRS matrix
// ----------------------------------------------------------------
template <typename T>
F_INLINE FMatrix4x4<T> FTransformTRS<T>::ToMatrix() const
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

	const T s = m_PositionScale.w;

	return FMatrix4x4<T>(
		FVector4<T>(s * (T(1) - (yy + zz)), s * (xy + wz),         s * (xz - wy),         T(0)),
		FVector4<T>(s * (xy - wz),          s * (T(1) - (xx + zz)), s * (yz + wx),         T(0)),
		FVector4<T>(s * (xz + wy),          s * (yz - wx),          s * (T(1) - (xx + yy)), T(0)),
		FVector4<T>(m_PositionScale.x, m_PositionScale.y, m_PositionScale.z, T(1))
	);
}

// ----------------------------------------------------------------
// Function:	ConstructIdentity
// Description: Returns an identity transform
// ----------------------------------------------------------------
template <typename T>
F_INLINE constexpr FTransformTRS<T> FTransformTRS<T>::ConstructIdentity()
{
	return FTransformTRS<T>();
}

// ----------------------------------------------------------------
// Function:	ConstructFromMatrix
// Description: Extracts position, uniform scale, and orientation from a 4x4 matrix.
//              The upper-left 3x3 must be orthogonal with uniform scale (no shear).
// ----------------------------------------------------------------
template <typename T>
F_INLINE FTransformTRS<T> FTransformTRS<T>::ConstructFromMatrix(const FMatrix4x4<T>& Matrix)
{
	const FVector4<T> Position(Matrix.GetTranslation(), T(1));
	const FVector3<T> Col0 = Matrix.GetColumn3(0);
	const FVector3<T> Col1 = Matrix.GetColumn3(1);
	const FVector3<T> Col2 = Matrix.GetColumn3(2);

	// Extract uniform scale from the length of the first column
	const T Scale = FVector3<T>::Length(Col0);
	F_ASSERT_MSG(Scale > T(0), "Matrix 3x3 must have non-zero scale");
	const T ScaleRcp = FMath::Rcp(Scale);

	// Normalize the 3x3 to obtain a pure rotation matrix
	return FTransformTRS<T>(Position, FQuaternion<T>::ConstructFromRotationMatrix(Col0 * ScaleRcp, Col1 * ScaleRcp, Col2 * ScaleRcp), Scale);
}

// ----------------------------------------------------------------
// Function:	Inverse
// Description: Returns the inverse transform:
// ----------------------------------------------------------------
template <typename T>
F_INLINE FTransformTRS<T> FTransformTRS<T>::Inverse(const FTransformTRS<T>& Transform)
{
	F_ASSERT_MSG(Transform.m_PositionScale.w != T(0), "Cannot invert a transform with zero scale");
	const FQuaternion<T> InvRot = FQuaternion<T>::Conjugate(Transform.m_Orientation);
	const FVector4<T> RotatedPos = InvRot * FVector4<T>(Transform.m_PositionScale.x, Transform.m_PositionScale.y, Transform.m_PositionScale.z, T(0));
	const T InvScale = FMath::Rcp(Transform.m_PositionScale.w);
	const T NegInvScale = -InvScale;
	return FTransformTRS<T>(
		FVector4<T>(RotatedPos.x * NegInvScale, RotatedPos.y * NegInvScale, RotatedPos.z * NegInvScale, T(1)),
		InvRot,
		InvScale
	);
}

// ----------------------------------------------------------------
// Function:	Lerp
// Description: Linearly interpolates position and scale, spherically interpolates orientation
// ----------------------------------------------------------------
template <typename T>
F_INLINE FTransformTRS<T> FTransformTRS<T>::Lerp(const FTransformTRS<T>& A, const FTransformTRS<T>& B, T t)
{
	const FVector4<T> Position(
		A.m_PositionScale.x + t * (B.m_PositionScale.x - A.m_PositionScale.x),
		A.m_PositionScale.y + t * (B.m_PositionScale.y - A.m_PositionScale.y),
		A.m_PositionScale.z + t * (B.m_PositionScale.z - A.m_PositionScale.z),
		T(1)
	);
	const T Scale = A.m_PositionScale.w + t * (B.m_PositionScale.w - A.m_PositionScale.w);
	const FQuaternion<T> Orientation = FQuaternion<T>::Slerp(A.m_Orientation, B.m_Orientation, t);
	return FTransformTRS<T>(Position, Orientation, Scale);
}

// ----------------------------------------------------------------
// Function:	GetRightAxis
// Description: Returns the local X-axis (right vector, rotation only)
// ----------------------------------------------------------------
template <typename T>
F_INLINE FVector4<T> FTransformTRS<T>::GetRightAxis() const
{
	return m_Orientation * FVector4<T>(T(1), T(0), T(0), T(0));
}

// ----------------------------------------------------------------
// Function:	GetUpAxis
// Description: Returns the local Y-axis (up vector, rotation only)
// ----------------------------------------------------------------
template <typename T>
F_INLINE FVector4<T> FTransformTRS<T>::GetUpAxis() const
{
	return m_Orientation * FVector4<T>(T(0), T(1), T(0), T(0));
}

// ----------------------------------------------------------------
// Function:	GetForwardAxis
// Description: Returns the local Z-axis (forward vector, rotation only)
// ----------------------------------------------------------------
template <typename T>
F_INLINE FVector4<T> FTransformTRS<T>::GetForwardAxis() const
{
	return m_Orientation * FVector4<T>(T(0), T(0), T(1), T(0));
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#ifdef F_WITH_MATH_SIMD

// ----------------------------------------------------------------
// Function:	operator *
// Description: N/A
// ----------------------------------------------------------------
template <>
F_INLINE FTransformTRS<float32> FTransformTRS<float32>::operator * (const FTransformTRS<float32>& Other) const
{
	const v128 Scale = v128::Splat<3>(m_PositionScale.v);
	const v128 OtherPosDir = v128::ReplaceW(Other.m_PositionScale.v, v128::Zero());
	const FVector4<float32> RotatedScaledOtherPos = m_Orientation * FVector4<float32>(v128::Mul(OtherPosDir, Scale));
	const v128 NewPosXYZ = v128::Add(m_PositionScale.v, RotatedScaledOtherPos.v);
	const v128 NewScale = v128::Mul(Scale, v128::Splat<3>(Other.m_PositionScale.v));
	FTransformTRS<float32> Result;
	Result.m_PositionScale.v = v128::ReplaceW(NewPosXYZ, NewScale);
	Result.m_Orientation = m_Orientation * Other.m_Orientation;
	return Result;
}

// ----------------------------------------------------------------
// Function:	operator *=
// Description: N/A
// ----------------------------------------------------------------
template <>
F_INLINE void FTransformTRS<float32>::operator *= (const FTransformTRS<float32>& Other)
{
	const v128 Scale = v128::Splat<3>(m_PositionScale.v);
	const v128 OtherPosDir = v128::ReplaceW(Other.m_PositionScale.v, v128::Zero());
	const FVector4<float32> RotatedScaledOtherPos = m_Orientation * FVector4<float32>(v128::Mul(OtherPosDir, Scale));
	const v128 NewPosXYZ = v128::Add(m_PositionScale.v, RotatedScaledOtherPos.v);
	const v128 NewScale = v128::Mul(Scale, v128::Splat<3>(Other.m_PositionScale.v));
	m_PositionScale.v = v128::ReplaceW(NewPosXYZ, NewScale);
	m_Orientation *= Other.m_Orientation;
}

// ----------------------------------------------------------------
// Function:	TransformPoint
// Description: N/A
// ----------------------------------------------------------------
template <>
F_INLINE FVector4<float32> FTransformTRS<float32>::TransformPoint(const FVector4<float32>& Point) const
{
	const v128 Scale = v128::Splat<3>(m_PositionScale.v);
	const v128 ScaledPointDir = v128::Mul(v128::ReplaceW(Point.v, v128::Zero()), Scale);
	const FVector4<float32> Rotated = m_Orientation * FVector4<float32>(ScaledPointDir);
	return FVector4<float32>(v128::ReplaceW(v128::Add(Rotated.v, m_PositionScale.v), v128::Scalar(1.0f)));
}

// ----------------------------------------------------------------
// Function:	TransformDirection
// Description: N/A
// ----------------------------------------------------------------
template <>
F_INLINE FVector4<float32> FTransformTRS<float32>::TransformDirection(const FVector4<float32>& Direction) const
{
	const v128 Scale = v128::Splat<3>(m_PositionScale.v);
	const v128 ScaledDirection = v128::Mul(v128::ReplaceW(Direction.v, v128::Zero()), Scale);
	return m_Orientation * FVector4<float32>(ScaledDirection);
}

// ----------------------------------------------------------------
// Function:	Lerp
// Description: N/A
// ----------------------------------------------------------------
template <>
F_INLINE FTransformTRS<float32> FTransformTRS<float32>::Lerp(const FTransformTRS<float32>& A, const FTransformTRS<float32>& B, float32 t)
{
	// Lerp all four components: xyz = position, w = scale
	const v128 Lerped = v128::MulAdd(v128::Sub(B.m_PositionScale.v, A.m_PositionScale.v), v128::Scalar(t), A.m_PositionScale.v);
	const FQuaternion<float32> Orientation = FQuaternion<float32>::Slerp(A.m_Orientation, B.m_Orientation, t);
	FTransformTRS<float32> Result;
	Result.m_PositionScale.v = Lerped;
	Result.m_Orientation = Orientation;
	return Result;
}

// ----------------------------------------------------------------
// Function:	ToMatrix
// Description: SIMD-optimized conversion to 4x4 column-major TRS matrix.
// ----------------------------------------------------------------
template <>
F_INLINE FMatrix4x4<float32> FTransformTRS<float32>::ToMatrix() const
{
	const v128 q = m_Orientation.v;
	const v128 Two = v128::Scalar(2.0f);
	const v128 One = v128::Scalar(1.0f);
	const v128 Zero = v128::Zero();

	const v128 Qx2 = v128::Mul(q, v128::Mul(v128::Splat<0>(q), Two));
	const v128 Qy2 = v128::Mul(q, v128::Mul(v128::Splat<1>(q), Two));
	const v128 Qz2 = v128::Mul(q, v128::Mul(v128::Splat<2>(q), Two));
	const v128 Qw2 = v128::Mul(q, v128::Mul(v128::Splat<3>(q), Two));

	const v128 SumD_A = v128::ReplaceW(v128::Shuffle2<1,2,2,0>(Qx2, Qy2), Zero);
	const v128 SumD_B = v128::ReplaceW(v128::Shuffle2<2,1,0,0>(Qw2, Qw2), Zero);
	const v128 SumD = v128::Add(SumD_A, SumD_B);
	const v128 DifD = v128::Sub(SumD_A, SumD_B);

	const v128 CL = v128::ConcatLow(SumD, DifD);
	const v128 CH = v128::ConcatHigh(SumD, DifD);

	const v128 DiagProds = v128::ReplaceW(
		v128::Select<0,0,1,0>(v128::Select<0,1,0,0>(Qx2, Qy2), Qz2), Zero);

	const v128 ShufA    = v128::ReplaceW(v128::Shuffle1<1,0,0,0>(DiagProds), Zero);
	const v128 ShufB    = v128::ReplaceW(v128::Shuffle1<2,2,1,0>(DiagProds), Zero);
	const v128 DiagSums = v128::Add(ShufA, ShufB);
	const v128 DiagOnes = v128::Sub(One, DiagSums);

	const v128 C0_base = v128::ReplaceW(v128::Shuffle1<0,0,3,0>(CL), Zero);
	const v128 Col0    = v128::Select<1,0,0,0>(C0_base, DiagOnes);

	const v128 C1_base = v128::ReplaceW(v128::Shuffle2<2,2,0,0>(CL, CH), Zero);
	const v128 Col1    = v128::Select<0,1,0,0>(C1_base, DiagOnes);

	const v128 C2_S1  = v128::Shuffle1<1,1,1,0>(CL);
	const v128 C2_S2  = v128::Shuffle1<2,2,2,0>(CH);
	const v128 C2_AB  = v128::Select<0,1,0,0>(C2_S1, C2_S2);
	const v128 C2_fix = v128::Select<0,0,1,0>(C2_AB, DiagOnes);
	const v128 Col2   = v128::ReplaceW(C2_fix, Zero);

	// Scale the rotation columns by the uniform scale
	const v128 Scale = v128::Splat<3>(m_PositionScale.v);
	const v128 Col3  = v128::ReplaceW(m_PositionScale.v, One);

	return FMatrix4x4<float32>(
		v128::Mul(Col0, Scale),
		v128::Mul(Col1, Scale),
		v128::Mul(Col2, Scale),
		Col3
	);
}

#endif // F_WITH_MATH_SIMD

// Type definitions for common transform types
using transforms = FTransformTRS<float32>;
