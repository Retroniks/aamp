// ----------------------------------------------------------------
// File: mat4.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/base.h>
#include <framework/base/cpu/v128.h>
#include <framework/base/cpu/v128util.h>
#include "numericlimits.h"
#include "vec3.h"
#include "vec4.h"

// ----------------------------------------------------------------
// Class:		FMatrix4x4
// Description: 4x4 matrix stored as column major
// ----------------------------------------------------------------
template <typename T>
class FMatrix4x4
{
	// Check if type supports SIMD operations
	static constexpr bool bSupportsSIMD = std::is_same_v<T, float32>;

	// ----------------------------------------------------------------
	// Class:		LColumn
	// Description: Basic column storage
	// ----------------------------------------------------------------
	template <bool bSupportsSIMD>
	struct LColumn
	{
		T m[4];

		F_INLINE constexpr T& operator[](int i) { return m[i]; }
		F_INLINE constexpr const T& operator[](int i) const { return m[i]; }
	};

	// ----------------------------------------------------------------
	// Class:		LColumn
	// Description: Column storage with SIMD support
	// ----------------------------------------------------------------
	template <>
	struct alignas(16) LColumn<true>
	{
		union
		{
			T m[4];
			v128 v;
		};

		F_INLINE constexpr T& operator[](int i) { return m[i]; }
		F_INLINE constexpr const T& operator[](int i) const { return m[i]; }
	};

public:
	// Construct an uninitialized matrix
	constexpr FMatrix4x4() = default;
	// Construct from three column vectors
	constexpr FMatrix4x4(const FVector3<T>& X, const FVector3<T>& Y, const FVector3<T>& Z);
	// Construct from four column vectors
	constexpr FMatrix4x4(const FVector4<T>& X, const FVector4<T>& Y, const FVector4<T>& Z, const FVector4<T>& W);
	// Construct from pointer to 16 floats in column order
	constexpr explicit FMatrix4x4(const T* pMatrix);
	// Typecast a vector of another type
	template <typename T2> explicit FMatrix4x4(const FMatrix4x4<T2>&);

	// Set all elements to zero
	constexpr void ConstructZero();
	// Construct identity matrix
	constexpr void ConstructIdentity();
	// Construct a scaling matrix
	void ConstructScaling(const FVector3<T>& Scaling);
	// Construct a rotation matrix around the X-axis
	void ConstructRotationX(T Angle);
	// Construct a rotation matrix around the Y-axis
	void ConstructRotationY(T Angle);
	// Construct a rotation matrix around the Z-axis
	void ConstructRotationZ(T Angle);
	// Construct a rotation matrix around all three axises in that order
	void ConstructRotationXYZ(T AngleX, T AngleY, T AngleZ);
	// Construct a rotation matrix around an arbitrary axis
	void ConstructArbitraryRotation(const FVector3<T>& Origin, const FVector3<T>& Axis, T Angle);
	// Construct a translation matrix
	void ConstructTranslation(const FVector3<T>& Translation);

	// Performs T*M where T is a translation matrix and M is this
	void Translate(const FVector3<T>& Translation);
	// Performs R*M where R is a rotation matrix around X and M is this
	void RotateX(T Angle);
	// Performs R*M where R is a rotation matrix around Y and M is this
	void RotateY(T Angle);
	// Performs R*M where R is a rotation matrix around Z and M is this
	void RotateZ(T Angle);
	// Performs R*M where R is a rotation matrix and M is this
	void RotateArbitrary(const FVector3<T>& Origin, const FVector3<T>& Axis, T Angle);
	// Performs S*M where S is a scaling matrix and M is this
	void Scale(const FVector3<T>& Scaling);

	// Vector multiplication M*v where M is upper left 3x3 of this
	FVector3<T> VectorMultiply3x3(const FVector3<T>& v) const;
	// Vector multiplication v*M where M is upper left 3x3 of this
	FVector3<T> VectorMultiply3x3Transpose(const FVector3<T>& v) const;

	// Inverse and returns true if successful
	bool Inverse(T Epsilon = FNumericLimits<T>::GetEpsilonNormal());
	// Inverse an orthagonal matrix and returns true if successful (faster than Inverse)
	void InverseOrthogonal();
	// Transpose entire matrix
	void Transpose();
	// Transpose upper left 3x3 matrix
	void Transpose3x3();
	// Makes the upper 3x3 vectors normalized and orthogonal to each other
	void OrthoNormalize();
	// Returns true if this is an orthonormal matrix
	bool IsOrthonormal() const;

	// Returns the inverse
	FMatrix4x4<T> GetInverse() const;
	// Returns the inverse of an orthagonal matrix
	FMatrix4x4<T> GetInverseOrthogonal() const;
	// Returns the transpose
	FMatrix4x4<T> GetTranspose() const;
	// Returns the transpose of upper left 3x3
	FMatrix4x4<T> GetTranspose3x3() const;

	// Set xyz in the specified row
	F_INLINE constexpr void SetRowV3(int i, const FVector3<T>& v) { F_ASSERT(i >= 0 && i < 4); m_c[0][i] = v.x; m_c[1][i] = v.y; m_c[2][i] = v.z; }
	// Set xyzw in the specified row
	F_INLINE constexpr void SetRowV4(int i, const FVector4<T>& v) { F_ASSERT(i >= 0 && i < 4); m_c[0][i] = v.x; m_c[1][i] = v.y; m_c[2][i] = v.z; m_c[3][i] = v.w; }
	// Set xyz in the specified column
	F_INLINE constexpr void SetColumnV3(int i, const FVector3<T>& v) { F_ASSERT(i >= 0 && i < 4); m_c[i][0] = v.x; m_c[i][1] = v.y; m_c[i][2] = v.z; }
	// Set xyzw in the specified column
	F_INLINE constexpr void SetColumnV4(int i, const FVector4<T>& v) { F_ASSERT(i >= 0 && i < 4); m_c[i][0] = v.x; m_c[i][1] = v.y; m_c[i][2] = v.z; m_c[i][3] = v.w; }
	// Set X-axis in a transformation matrix
	F_INLINE constexpr void SetXAxis(const FVector3<T>& v) { SetColumnV3(0, v); }
	// Set Y-axis in a transformation matrix
	F_INLINE constexpr void SetYAxis(const FVector3<T>& v) { SetColumnV3(1, v); }
	// Set Z-axis in a transformation matrix
	F_INLINE constexpr void SetZAxis(const FVector3<T>& v) { SetColumnV3(2, v); }
	// Set translation in a transformation matrix
	F_INLINE constexpr void SetTranslation(const FVector3<T>& v) { SetColumnV3(3, v); }

	// Returns a 3-dimensional vector of the specified row
	F_INLINE FVector3<T> GetRowV3(int i) const { return FVector3<T>(m_c[0][i], m_c[1][i], m_c[2][i]); }
	// Returns a 4-dimensional vector of the specified row
	F_INLINE FVector4<T> GetRowV4(int i) const { return FVector4<T>(m_c[0][i], m_c[1][i], m_c[2][i], m_c[3][i]); }
	// Returns a 3-dimensional vector of the specified column
	F_INLINE FVector3<T> GetColumnV3(int i) const { return FVector3<T>(m_c[i][0], m_c[i][1], m_c[i][2]); }
	// Returns a 4-dimensional vector of the specified column
	F_INLINE FVector4<T> GetColumnV4(int i) const { return FVector4<T>(m_c[i][0], m_c[i][1], m_c[i][2], m_c[i][3]); }
	// Returns the X axis of a transformation matrix
	F_INLINE FVector3<T> GetXAxis() const { return GetColumnV3(0); }
	// Returns the Y axis of a transformation matrix
	F_INLINE FVector3<T> GetYAxis() const { return GetColumnV3(1); }
	// Returns the Z axis of a transformation matrix
	F_INLINE FVector3<T> GetZAxis() const { return GetColumnV3(2); }
	// Returns the translation of a transformation matrix
	F_INLINE FVector3<T> GetTranslation() const { return GetColumnV3(3); }
	// Returns a pointer all 16 floats in column order
	F_INLINE T* GetPtr() { return &m_c[0][0]; }
	// Returns a const pointer all 16 floats in column order
	F_INLINE const T* GetPtr() const { return &m_c[0][0]; }

	// Returns a pointer to a column specified by an index
	F_INLINE T* operator [] (int i) { return &m_c[i][0]; }
	// Returns a const pointer to a column specified by an index
	F_INLINE const T* operator [] (int i) const { return &m_c[i][0]; }

	// Matrix multiplication M = M*N
	void operator *= (const FMatrix4x4<T>&);
	// Matrix multiplication M*M and returns the result
	FMatrix4x4<T> operator * (const FMatrix4x4<T>&) const;
	// Vector multiplication M*v with v.w = 1 and returns the result
	FVector3<T> operator * (const FVector3<T>&) const;
	// Vector multiplication M*v and returns the result
	FVector4<T> operator * (const FVector4<T>&) const;
	// Vector multiplication v*M with v.w = 1 and returns the result
	template <typename T2> friend FVector3<T2> operator * (const FVector3<T2>&, const FMatrix4x4<T2>&);
	// Vector multiplication v*M and returns the result
	template <typename T2> friend FVector4<T2> operator * (const FVector4<T2>&, const FMatrix4x4<T2>&);
	// operator ==
	bool operator == (const FMatrix4x4<T>& Other) const;
	// operator !=
	bool operator != (const FMatrix4x4<T>& Other) const;

	// Returns a matrix with all zeroes
	static constexpr FMatrix4x4<T> GetZero();
	// Returns the identity matrix
	static constexpr FMatrix4x4<T> GetIdentity();

private:
	LColumn<bSupportsSIMD> m_c[4];
};

// ----------------------------------------------------------------
// Function:	FMatrix4x4
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
F_INLINE constexpr FMatrix4x4<T>::FMatrix4x4(const FVector3<T>& X, const FVector3<T>& Y, const FVector3<T>& Z)
{
	ConstructIdentity();
	SetColumnV3(0, X);
	SetColumnV3(1, Y);
	SetColumnV3(2, Z);
}

// ----------------------------------------------------------------
// Function:	FMatrix4x4
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
F_INLINE constexpr FMatrix4x4<T>::FMatrix4x4(const FVector4<T>& X, const FVector4<T>& Y, const FVector4<T>& Z, const FVector4<T>& W)
{
	SetColumnV4(0, X);
	SetColumnV4(1, Y);
	SetColumnV4(2, Z);
	SetColumnV4(3, W);
}

// ----------------------------------------------------------------
// Function:	FMatrix4x4
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
F_INLINE constexpr FMatrix4x4<T>::FMatrix4x4(const T* pMatrix)
{
	for (int y = 0; y < 4; y++)
	{
		for (int x = 0; x < 4; x++)
		{
			m_c[y][x] = *pMatrix++;
		}
	}
}

// ----------------------------------------------------------------
// Function:	FMatrix4x4
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
template <typename T2>
F_INLINE FMatrix4x4<T>::FMatrix4x4(const FMatrix4x4<T2>& M)
{
	for (int y = 0; y < 4; y++)
	{
		for (int x = 0; x < 4; x++)
		{
			m_c[y][x] = (T)M[y][x];
		}
	}
}

// ----------------------------------------------------------------
// Function:	operator *=
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
F_INLINE void FMatrix4x4<T>::operator *= (const FMatrix4x4<T>& M)
{
	*this = *this * M;
}

// ----------------------------------------------------------------
// Function:	operator *
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
F_INLINE FMatrix4x4<T> FMatrix4x4<T>::operator * (const FMatrix4x4<T>& M) const
{
	FMatrix4x4<T> R;

	for (int i = 0; i < 4; i++)
	{
		for (int j = 0; j < 4; j++)
		{
			R.m_c[i][j] = 0;

			for (int a = 0; a < 4; a++)
				R.m_c[i][j] += m_c[a][j] * M.m_c[i][a];
		}
	}

	return R;
}

// ----------------------------------------------------------------
// Function:	operator *
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
F_INLINE FVector3<T> FMatrix4x4<T>::operator * (const FVector3<T>& v) const
{
	return FVector3<T>(
		v.x * m_c[0][0] + v.y * m_c[1][0] + v.z * m_c[2][0] + m_c[3][0],
		v.x * m_c[0][1] + v.y * m_c[1][1] + v.z * m_c[2][1] + m_c[3][1],
		v.x * m_c[0][2] + v.y * m_c[1][2] + v.z * m_c[2][2] + m_c[3][2]
	);
}

// ----------------------------------------------------------------
// Function:	operator *
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
F_INLINE FVector4<T> FMatrix4x4<T>::operator * (const FVector4<T>& v) const
{
	return FVector4<T>(
		v.x * m_c[0][0] + v.y * m_c[1][0] + v.z * m_c[2][0] + v.w * m_c[3][0],
		v.x * m_c[0][1] + v.y * m_c[1][1] + v.z * m_c[2][1] + v.w * m_c[3][1],
		v.x * m_c[0][2] + v.y * m_c[1][2] + v.z * m_c[2][2] + v.w * m_c[3][2],
		v.x * m_c[0][3] + v.y * m_c[1][3] + v.z * m_c[2][3] + v.w * m_c[3][3]
	);
}

// ----------------------------------------------------------------
// Function:	operator *
// Description: N/A
// ----------------------------------------------------------------
template <typename T2>
F_INLINE FVector3<T2> operator * (const FVector3<T2>& v, const FMatrix4x4<T2>& M)
{
	return FVector3<T2>(
		v.x * M.m_c[0][0] + v.y * M.m_c[0][1] + v.z * M.m_c[0][2] + M.m_c[0][3],
		v.x * M.m_c[1][0] + v.y * M.m_c[1][1] + v.z * M.m_c[1][2] + M.m_c[1][3],
		v.x * M.m_c[2][0] + v.y * M.m_c[2][1] + v.z * M.m_c[2][2] + M.m_c[2][3]
	);
}

// ----------------------------------------------------------------
// Function:	operator *
// Description: N/A
// ----------------------------------------------------------------
template <typename T2>
F_INLINE FVector4<T2> operator * (const FVector4<T2>& v, const FMatrix4x4<T2>& M)
{
	return FVector4<T2>(
		v.x * M.m_c[0][0] + v.y * M.m_c[0][1] + v.z * M.m_c[0][2] + v.w * M.m_c[0][3],
		v.x * M.m_c[1][0] + v.y * M.m_c[1][1] + v.z * M.m_c[1][2] + v.w * M.m_c[1][3],
		v.x * M.m_c[2][0] + v.y * M.m_c[2][1] + v.z * M.m_c[2][2] + v.w * M.m_c[2][3],
		v.x * M.m_c[3][0] + v.y * M.m_c[3][1] + v.z * M.m_c[3][2] + v.w * M.m_c[3][3]
	);
}

// ----------------------------------------------------------------
// Function:	operator ==
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
F_INLINE bool FMatrix4x4<T>::operator == (const FMatrix4x4<T>& M) const
{
	for (int i = 0; i < 4; i++)
	{
		for (int j = 0; j < 4; j++)
		{
			if (m_c[i][j] != M.m_c[i][j])
				return false;
		}
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	operator !=
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
F_INLINE bool FMatrix4x4<T>::operator != (const FMatrix4x4<T>& M) const
{
	return !(*this == M);
}

// ----------------------------------------------------------------
// Function:	VectorMultiply3x3
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
F_INLINE FVector3<T> FMatrix4x4<T>::VectorMultiply3x3(const FVector3<T>& v) const
{
	return FVector3<T>(
		v.x * m_c[0][0] + v.y * m_c[1][0] + v.z * m_c[2][0],
		v.x * m_c[0][1] + v.y * m_c[1][1] + v.z * m_c[2][1],
		v.x * m_c[0][2] + v.y * m_c[1][2] + v.z * m_c[2][2]
	);
}

// ----------------------------------------------------------------
// Function:	VectorMultiply3x3Transpose
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
F_INLINE FVector3<T> FMatrix4x4<T>::VectorMultiply3x3Transpose(const FVector3<T>& v) const
{
	return FVector3<T>(
		v.x * m_c[0][0] + v.y * m_c[0][1] + v.z * m_c[0][2],
		v.x * m_c[1][0] + v.y * m_c[1][1] + v.z * m_c[1][2],
		v.x * m_c[2][0] + v.y * m_c[2][1] + v.z * m_c[2][2]
	);
}

// ----------------------------------------------------------------
// Function:	ConstructZero
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
F_INLINE constexpr void FMatrix4x4<T>::ConstructZero()
{
	*this = GetZero();
}

// ----------------------------------------------------------------
// Function:	ConstructIdentity
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
F_INLINE constexpr void FMatrix4x4<T>::ConstructIdentity()
{
	*this = GetIdentity();
}

// ----------------------------------------------------------------
// Function:	ConstructScaling
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
F_INLINE void FMatrix4x4<T>::ConstructScaling(const FVector3<T>& Scaling)
{
	ConstructIdentity();

	m_c[0][0] = Scaling.x;
	m_c[1][1] = Scaling.y;
	m_c[2][2] = Scaling.z;
}

// ----------------------------------------------------------------
// Function:	ConstructRotationX
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
F_INLINE void FMatrix4x4<T>::ConstructRotationX(T Angle)
{
	T Sin;
	T Cos;
	FMath::SinCos(Angle, Sin, Cos);

	ConstructIdentity();

	m_c[1][1] = Cos; m_c[2][1] = -Sin;
	m_c[1][2] = Sin; m_c[2][2] = Cos;
}

// ----------------------------------------------------------------
// Function:	ConstructRotationY
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
F_INLINE void FMatrix4x4<T>::ConstructRotationY(T Angle)
{
	T Sin;
	T Cos;
	FMath::SinCos(Angle, Sin, Cos);

	ConstructIdentity();

	m_c[0][0] = Cos; m_c[0][2] = -Sin;
	m_c[2][0] = Sin; m_c[2][2] = Cos;
}

// ----------------------------------------------------------------
// Function:	ConstructRotationZ
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
F_INLINE void FMatrix4x4<T>::ConstructRotationZ(T Angle)
{
	T Sin;
	T Cos;
	FMath::SinCos(Angle, Sin, Cos);


	ConstructIdentity();

	m_c[0][0] = Cos; m_c[1][0] = -Sin;
	m_c[0][1] = Sin; m_c[1][1] = Cos;
}

// ----------------------------------------------------------------
// Function:	ConstructRotationXYZ
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
F_INLINE void FMatrix4x4<T>::ConstructRotationXYZ(T AngleX, T AngleY, T AngleZ)
{
	ConstructRotationX(AngleX);
	RotateY(AngleY);
	RotateZ(AngleZ);
}

// ----------------------------------------------------------------
// Function:	ConstructArbitraryRotation
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
void FMatrix4x4<T>::ConstructArbitraryRotation(const FVector3<T>& Origin, const FVector3<T>& Axis, T Angle)
{
	FVector3<T> NormalizedAxis = Axis;
	NormalizedAxis.Normalize();

	T Sin;
	T Cos;
	FMath::SinCos(Angle, Sin, Cos);

	const T OneMinusCos = T(1) - Cos;
	const T x = NormalizedAxis.x;
	const T y = NormalizedAxis.y;
	const T z = NormalizedAxis.z;

	m_c[0][0] = Cos + x * x * OneMinusCos;
	m_c[0][1] = x * y * OneMinusCos + z * Sin;
	m_c[0][2] = x * z * OneMinusCos - y * Sin;
	m_c[0][3] = T(0);

	m_c[1][0] = y * x * OneMinusCos - z * Sin;
	m_c[1][1] = Cos + y * y * OneMinusCos;
	m_c[1][2] = y * z * OneMinusCos + x * Sin;
	m_c[1][3] = T(0);

	m_c[2][0] = z * x * OneMinusCos + y * Sin;
	m_c[2][1] = z * y * OneMinusCos - x * Sin;
	m_c[2][2] = Cos + z * z * OneMinusCos;
	m_c[2][3] = T(0);

	const FVector3<T> RotatedOrigin = VectorMultiply3x3(Origin);
	const FVector3<T> Translation = Origin - RotatedOrigin;

	m_c[3][0] = Translation.x;
	m_c[3][1] = Translation.y;
	m_c[3][2] = Translation.z;
	m_c[3][3] = T(1);
}

// ----------------------------------------------------------------
// Function:	ConstructTranslation
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
F_INLINE void FMatrix4x4<T>::ConstructTranslation(const FVector3<T>& Translation)
{
	ConstructIdentity();
	SetTranslation(Translation);
}

// ----------------------------------------------------------------
// Function:	Translate
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
F_INLINE void FMatrix4x4<T>::Translate(const FVector3<T>& Translation)
{
	m_c[3][0] += m_c[0][0] * Translation.x + m_c[1][0] * Translation.y + m_c[2][0] * Translation.z;
	m_c[3][1] += m_c[0][1] * Translation.x + m_c[1][1] * Translation.y + m_c[2][1] * Translation.z;
	m_c[3][2] += m_c[0][2] * Translation.x + m_c[1][2] * Translation.y + m_c[2][2] * Translation.z;
	m_c[3][3] += m_c[0][3] * Translation.x + m_c[1][3] * Translation.y + m_c[2][3] * Translation.z;
}

// ----------------------------------------------------------------
// Function:	Scale
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
F_INLINE void FMatrix4x4<T>::Scale(const FVector3<T>& Scaling)
{
	m_c[0][0] *= Scaling.x; m_c[0][1] *= Scaling.x; m_c[0][2] *= Scaling.x; m_c[0][3] *= Scaling.x;
	m_c[1][0] *= Scaling.y; m_c[1][1] *= Scaling.y; m_c[1][2] *= Scaling.y; m_c[1][3] *= Scaling.y;
	m_c[2][0] *= Scaling.z; m_c[2][1] *= Scaling.z; m_c[2][2] *= Scaling.z; m_c[2][3] *= Scaling.z;
}

// ----------------------------------------------------------------
// Function:	RotateX
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
F_INLINE void FMatrix4x4<T>::RotateX(T Angle)
{
	FMatrix4x4<T> M;
	M.ConstructRotationX(Angle);

	*this = *this * M;
}

// ----------------------------------------------------------------
// Function:	RotateY
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
F_INLINE void FMatrix4x4<T>::RotateY(T Angle)
{
	FMatrix4x4<T> M;
	M.ConstructRotationY(Angle);

	*this = *this * M;
}

// ----------------------------------------------------------------
// Function:	RotateZ
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
F_INLINE void FMatrix4x4<T>::RotateZ(T Angle)
{
	FMatrix4x4<T> M;
	M.ConstructRotationZ(Angle);

	*this = *this * M;
}

// ----------------------------------------------------------------
// Function:	RotateArbitrary
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
void FMatrix4x4<T>::RotateArbitrary(const FVector3<T>& Origin, const FVector3<T>& Axis, T Angle)
{
	FMatrix4x4<T> M;
	M.ConstructArbitraryRotation(Origin, Axis, Angle);

	*this = M * *this;
}

// ----------------------------------------------------------------
// Function:	Inverse
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
bool FMatrix4x4<T>::Inverse(T Epsilon)
{
	// 2x2 sub-determinants required to calculate 4x4 determinant
	const T det2_01_01 = m_c[0][0] * m_c[1][1] - m_c[0][1] * m_c[1][0];
	const T det2_01_02 = m_c[0][0] * m_c[1][2] - m_c[0][2] * m_c[1][0];
	const T det2_01_03 = m_c[0][0] * m_c[1][3] - m_c[0][3] * m_c[1][0];
	const T det2_01_12 = m_c[0][1] * m_c[1][2] - m_c[0][2] * m_c[1][1];
	const T det2_01_13 = m_c[0][1] * m_c[1][3] - m_c[0][3] * m_c[1][1];
	const T det2_01_23 = m_c[0][2] * m_c[1][3] - m_c[0][3] * m_c[1][2];

	// 3x3 sub-determinants required to calculate 4x4 determinant
	const T det3_201_012 = m_c[2][0] * det2_01_12 - m_c[2][1] * det2_01_02 + m_c[2][2] * det2_01_01;
	const T det3_201_013 = m_c[2][0] * det2_01_13 - m_c[2][1] * det2_01_03 + m_c[2][3] * det2_01_01;
	const T det3_201_023 = m_c[2][0] * det2_01_23 - m_c[2][2] * det2_01_03 + m_c[2][3] * det2_01_02;
	const T det3_201_123 = m_c[2][1] * det2_01_23 - m_c[2][2] * det2_01_13 + m_c[2][3] * det2_01_12;

	const T Determinant = (-det3_201_123 * m_c[3][0] + det3_201_023 * m_c[3][1] - det3_201_013 * m_c[3][2] + det3_201_012 * m_c[3][3]);

	if (FMath::Abs(Determinant) < Epsilon) {
		return false;
	}

	const T DeterminantRcp = T(1) / Determinant;

	// remaining 2x2 sub-determinants
	const T det2_03_01 = m_c[0][0] * m_c[3][1] - m_c[0][1] * m_c[3][0];
	const T det2_03_02 = m_c[0][0] * m_c[3][2] - m_c[0][2] * m_c[3][0];
	const T det2_03_03 = m_c[0][0] * m_c[3][3] - m_c[0][3] * m_c[3][0];
	const T det2_03_12 = m_c[0][1] * m_c[3][2] - m_c[0][2] * m_c[3][1];
	const T det2_03_13 = m_c[0][1] * m_c[3][3] - m_c[0][3] * m_c[3][1];
	const T det2_03_23 = m_c[0][2] * m_c[3][3] - m_c[0][3] * m_c[3][2];

	const T det2_13_01 = m_c[1][0] * m_c[3][1] - m_c[1][1] * m_c[3][0];
	const T det2_13_02 = m_c[1][0] * m_c[3][2] - m_c[1][2] * m_c[3][0];
	const T det2_13_03 = m_c[1][0] * m_c[3][3] - m_c[1][3] * m_c[3][0];
	const T det2_13_12 = m_c[1][1] * m_c[3][2] - m_c[1][2] * m_c[3][1];
	const T det2_13_13 = m_c[1][1] * m_c[3][3] - m_c[1][3] * m_c[3][1];
	const T det2_13_23 = m_c[1][2] * m_c[3][3] - m_c[1][3] * m_c[3][2];

	// remaining 3x3 sub-determinants
	const T det3_203_013 = m_c[2][0] * det2_03_13 - m_c[2][1] * det2_03_03 + m_c[2][3] * det2_03_01;
	const T det3_203_012 = m_c[2][0] * det2_03_12 - m_c[2][1] * det2_03_02 + m_c[2][2] * det2_03_01;
	const T det3_203_023 = m_c[2][0] * det2_03_23 - m_c[2][2] * det2_03_03 + m_c[2][3] * det2_03_02;
	const T det3_203_123 = m_c[2][1] * det2_03_23 - m_c[2][2] * det2_03_13 + m_c[2][3] * det2_03_12;

	const T det3_213_012 = m_c[2][0] * det2_13_12 - m_c[2][1] * det2_13_02 + m_c[2][2] * det2_13_01;
	const T det3_213_013 = m_c[2][0] * det2_13_13 - m_c[2][1] * det2_13_03 + m_c[2][3] * det2_13_01;
	const T det3_213_023 = m_c[2][0] * det2_13_23 - m_c[2][2] * det2_13_03 + m_c[2][3] * det2_13_02;
	const T det3_213_123 = m_c[2][1] * det2_13_23 - m_c[2][2] * det2_13_13 + m_c[2][3] * det2_13_12;

	const T det3_301_012 = m_c[3][0] * det2_01_12 - m_c[3][1] * det2_01_02 + m_c[3][2] * det2_01_01;
	const T det3_301_013 = m_c[3][0] * det2_01_13 - m_c[3][1] * det2_01_03 + m_c[3][3] * det2_01_01;
	const T det3_301_023 = m_c[3][0] * det2_01_23 - m_c[3][2] * det2_01_03 + m_c[3][3] * det2_01_02;
	const T det3_301_123 = m_c[3][1] * det2_01_23 - m_c[3][2] * det2_01_13 + m_c[3][3] * det2_01_12;

	m_c[0][0] = -det3_213_123 * DeterminantRcp;
	m_c[1][0] = +det3_213_023 * DeterminantRcp;
	m_c[2][0] = -det3_213_013 * DeterminantRcp;
	m_c[3][0] = +det3_213_012 * DeterminantRcp;

	m_c[0][1] = +det3_203_123 * DeterminantRcp;
	m_c[1][1] = -det3_203_023 * DeterminantRcp;
	m_c[2][1] = +det3_203_013 * DeterminantRcp;
	m_c[3][1] = -det3_203_012 * DeterminantRcp;

	m_c[0][2] = +det3_301_123 * DeterminantRcp;
	m_c[1][2] = -det3_301_023 * DeterminantRcp;
	m_c[2][2] = +det3_301_013 * DeterminantRcp;
	m_c[3][2] = -det3_301_012 * DeterminantRcp;

	m_c[0][3] = -det3_201_123 * DeterminantRcp;
	m_c[1][3] = +det3_201_023 * DeterminantRcp;
	m_c[2][3] = -det3_201_013 * DeterminantRcp;
	m_c[3][3] = +det3_201_012 * DeterminantRcp;

	return true;
}

// ----------------------------------------------------------------
// Function:	InverseOrthogonal
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
void FMatrix4x4<T>::InverseOrthogonal()
{
	FVector3<T> Translation = GetTranslation();
	FVector3<T> NewTranslation(
		-FVector3<T>::Dot(Translation, GetColumnV3(0)),
		-FVector3<T>::Dot(Translation, GetColumnV3(1)),
		-FVector3<T>::Dot(Translation, GetColumnV3(2))
	);

	Transpose3x3();
	SetTranslation(NewTranslation);
}

// ----------------------------------------------------------------
// Function:	Transpose
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
void FMatrix4x4<T>::Transpose()
{
	T Tmp;

	for (int i = 0; i < 4; i++)
	{
		for (int j = i + 1; j < 4; j++)
		{
			Tmp = m_c[i][j];
			m_c[i][j] = m_c[j][i];
			m_c[j][i] = Tmp;
		}
	}
}

// ----------------------------------------------------------------
// Function:	Transpose3x3
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
void FMatrix4x4<T>::Transpose3x3()
{
	T Tmp;

	for (int i = 0; i < 3; i++)
	{
		for (int j = i + 1; j < 3; j++)
		{
			Tmp = m_c[i][j];
			m_c[i][j] = m_c[j][i];
			m_c[j][i] = Tmp;
		}
	}
}
// ----------------------------------------------------------------
// Function:	OrthoNormalize
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
void FMatrix4x4<T>::OrthoNormalize()
{
	FVector3<T> x = GetXAxis();
	FVector3<T> y = GetYAxis();
	FVector3<T> z = GetZAxis();

	x.Normalize();
	y = FVector3<T>::OrthoNormalize(y, x);
	z = FVector3<T>::Cross(x, y);

	SetXAxis(x);
	SetYAxis(y);
	SetZAxis(z);
}

// ----------------------------------------------------------------
// Function:	IsOrthonormal
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
bool FMatrix4x4<T>::IsOrthonormal() const
{
	const FVector3<T> x = GetXAxis();
	const FVector3<T> y = GetYAxis();
	const FVector3<T> z = GetZAxis();

	if (!x.IsNormalized() || !y.IsNormalized() || !z.IsNormalized())
		return false;

	if (!x.IsOrthogonal(y))
		return false;
	if (!x.IsOrthogonal(z))
		return false;
	if (!y.IsOrthogonal(z))
		return false;

	return true;
}

// ----------------------------------------------------------------
// Function:	GetInverse
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
FMatrix4x4<T> FMatrix4x4<T>::GetInverse() const
{
	FMatrix4x4<T> M = *this;
	F_VERIFY(M.Inverse());
	return M;
}

// ----------------------------------------------------------------
// Function:	GetInverseOrthogonal
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
FMatrix4x4<T> FMatrix4x4<T>::GetInverseOrthogonal() const
{
	FMatrix4x4<T> M = *this;
	M.InverseOrthogonal();
	return M;
}

// ----------------------------------------------------------------
// Function:	GetTranspose
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
FMatrix4x4<T> FMatrix4x4<T>::GetTranspose() const
{
	FMatrix4x4<T> M;

	for (int i = 0; i < 4; i++)
	{
		for (int j = 0; j < 4; j++)
		{
			M.m_c[i][j] = m_c[j][i];
		}
	}

	return M;
}

// ----------------------------------------------------------------
// Function:	GetTranspose3x3
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
FMatrix4x4<T> FMatrix4x4<T>::GetTranspose3x3() const
{
	FMatrix4x4<T> M = *this;
	M.Transpose3x3();
	return M;
}

// ----------------------------------------------------------------
// Function:	GetZero
// Description: N/A
// ----------------------------------------------------------------
template<typename T>
F_INLINE constexpr FMatrix4x4<T> FMatrix4x4<T>::GetZero()
{
	return FMatrix4x4<T>(FVector4<T>(0, 0, 0, 0), FVector4<T>(0, 0, 0, 0), FVector4<T>(0, 0, 0, 0), FVector4<T>(0, 0, 0, 0));
}

// ----------------------------------------------------------------
// Function:	GetIdentity
// Description: N/A
// ----------------------------------------------------------------
template<typename T>
F_INLINE constexpr FMatrix4x4<T> FMatrix4x4<T>::GetIdentity()
{
	return FMatrix4x4<T>(FVector4<T>(1, 0, 0, 0), FVector4<T>(0, 1, 0, 0), FVector4<T>(0, 0, 1, 0), FVector4<T>(0, 0, 0, 1));
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// SIMD Specialization for float32

// ----------------------------------------------------------------
// Function:	operator *
// Description: Matrix multiplication M*N using SIMD
// ----------------------------------------------------------------
template <>
F_INLINE FMatrix4x4<float32> FMatrix4x4<float32>::operator * (const FMatrix4x4<float32>& M) const
{
	FMatrix4x4<float32> R;

	v128util::MatrixMultiplyColumns(
		m_c[0].v, m_c[1].v, m_c[2].v, m_c[3].v,
		M.m_c[0].v, M.m_c[1].v, M.m_c[2].v, M.m_c[3].v,
		R.m_c[0].v, R.m_c[1].v, R.m_c[2].v, R.m_c[3].v
	);

	return R;
}

// ----------------------------------------------------------------
// Function:	operator *
// Description: Matrix-vector multiplication M*v using SIMD
// ----------------------------------------------------------------
template <>
F_INLINE FVector4<float32> FMatrix4x4<float32>::operator * (const FVector4<float32>& v) const
{
	const v128 Result = v128util::TransformTransposed(m_c[0].v, m_c[1].v, m_c[2].v, m_c[3].v, v.v);
	return FVector4<float32>(Result);
}

// ----------------------------------------------------------------
// Function:	operator *
// Description: Row vector-matrix multiplication v*M using SIMD
// ----------------------------------------------------------------
template <>
F_INLINE FVector4<float32> operator * (const FVector4<float32>& v, const FMatrix4x4<float32>& M)
{
	const v128 Result = v128util::Transform(M.m_c[0].v, M.m_c[1].v, M.m_c[2].v, M.m_c[3].v, v.v);
	return FVector4<float32>(Result);
}

// ----------------------------------------------------------------
// Function:	operator ==
// Description: Matrix equality comparison using SIMD
// ----------------------------------------------------------------
template <>
F_INLINE bool FMatrix4x4<float32>::operator == (const FMatrix4x4<float32>& M) const
{
	const v128 Cmp0 = v128::CompareEQ(m_c[0].v, M.m_c[0].v);
	const v128 Cmp1 = v128::CompareEQ(m_c[1].v, M.m_c[1].v);
	const v128 Cmp2 = v128::CompareEQ(m_c[2].v, M.m_c[2].v);
	const v128 Cmp3 = v128::CompareEQ(m_c[3].v, M.m_c[3].v);
	const v128 Result = v128::And(v128::And(Cmp0, Cmp1), v128::And(Cmp2, Cmp3));

	alignas(16) int32 aResult[4];
	v128::Store_i32(Result, aResult);

	return (aResult[0] & aResult[1] & aResult[2] & aResult[3]) == ~0;
}

// ----------------------------------------------------------------
// Function:	Transpose
// Description: Transpose matrix using SIMD
// ----------------------------------------------------------------
template <>
F_INLINE void FMatrix4x4<float32>::Transpose()
{
	v128util::Transpose(m_c[0].v, m_c[1].v, m_c[2].v, m_c[3].v);
}

// ----------------------------------------------------------------
// Function:	GetTranspose
// Description: Get transposed matrix using SIMD
// ----------------------------------------------------------------
template <>
F_INLINE FMatrix4x4<float32> FMatrix4x4<float32>::GetTranspose() const
{
	FMatrix4x4<float32> M;
	v128util::Transpose(m_c[0].v, m_c[1].v, m_c[2].v, m_c[3].v, M.m_c[0].v, M.m_c[1].v, M.m_c[2].v, M.m_c[3].v);
	return M;
}

// ----------------------------------------------------------------
// Function:	Inverse
// Description: Matrix inverse using SIMD for float32
//				Reference: https://lxjk.github.io/2017/09/03/Fast-4x4-Matrix-Inverse-with-SSE-SIMD-Explained.html#_appendix_2
// ----------------------------------------------------------------
template <>
F_INLINE bool FMatrix4x4<float32>::Inverse(float32 Epsilon)
{
	// Block matrix method for computing 4x4 matrix inverse
	// Matrix decomposition: M = | A  B |  where A, B, C, D are 2x2 sub-matrices
	//                           | C  D |

	// Helper lambdas for 2x2 matrix operations (column major storage)
	const auto Mat2Mul = [](v128 Vec1, v128 Vec2) -> v128
	{
		return v128::Add(
			v128::Mul(Vec1, v128::Shuffle1(Vec2, 0, 0, 3, 3)),
			v128::Mul(v128::Shuffle1(Vec1, 2, 3, 0, 1), v128::Shuffle1(Vec2, 1, 1, 2, 2))
		);
	};

	const auto Mat2AdjMul = [](v128 Vec1, v128 Vec2) -> v128
	{
		return v128::Sub(
			v128::Mul(v128::Shuffle1(Vec1, 3, 0, 3, 0), Vec2),
			v128::Mul(v128::Shuffle1(Vec1, 2, 1, 2, 1), v128::Shuffle1(Vec2, 1, 0, 3, 2))
		);
	};

	const auto Mat2MulAdj = [](v128 Vec1, v128 Vec2) -> v128
	{
		return v128::Sub(
			v128::Mul(Vec1, v128::Shuffle1(Vec2, 3, 3, 0, 0)),
			v128::Mul(v128::Shuffle1(Vec1, 2, 3, 0, 1), v128::Shuffle1(Vec2, 1, 1, 2, 2))
		);
	};

	// Extract 2x2 sub-matrices from columns
	const v128 SubA = v128::MuxLow(m_c[0].v, m_c[1].v);
	const v128 SubC = v128::MuxHigh(m_c[0].v, m_c[1].v);
	const v128 SubB = v128::MuxLow(m_c[2].v, m_c[3].v);
	const v128 SubD = v128::MuxHigh(m_c[2].v, m_c[3].v);

	// Calculate determinants of 2x2 sub-matrices: (|A|, |C|, |B|, |D|)
	const v128 DetSub = v128::Sub(
		v128::Mul(
			v128::Shuffle2(m_c[0].v, m_c[2].v, 0, 2, 0, 2),
			v128::Shuffle2(m_c[1].v, m_c[3].v, 1, 3, 1, 3)
		),
		v128::Mul(
			v128::Shuffle2(m_c[0].v, m_c[2].v, 1, 3, 1, 3),
			v128::Shuffle2(m_c[1].v, m_c[3].v, 0, 2, 0, 2)
		)
	);
	const v128 DetA = v128::Splat(DetSub, 0);
	const v128 DetC = v128::Splat(DetSub, 1);
	const v128 DetB = v128::Splat(DetSub, 2);
	const v128 DetD = v128::Splat(DetSub, 3);

	// Compute intermediate products: D#C and A#B (adjugate multiplications)
	const v128 DC = Mat2AdjMul(SubD, SubC);
	const v128 AB = Mat2AdjMul(SubA, SubB);

	// Compute unnormalized inverse sub-matrices
	// X# = |D|A - B(D#C)
	v128 X = v128::Sub(v128::Mul(DetD, SubA), Mat2Mul(SubB, DC));
	// W# = |A|D - C(A#B)
	v128 W = v128::Sub(v128::Mul(DetA, SubD), Mat2Mul(SubC, AB));
	// Y# = |B|C - D(A#B)#
	v128 Y = v128::Sub(v128::Mul(DetB, SubC), Mat2MulAdj(SubD, AB));
	// Z# = |C|B - A(D#C)#
	v128 Z = v128::Sub(v128::Mul(DetC, SubB), Mat2MulAdj(SubA, DC));

	// Calculate determinant: |M| = |A|*|D| + |B|*|C| - tr((A#B)(D#C))
	v128 Det = v128::Mul(DetA, DetD);
	Det = v128::Add(Det, v128::Mul(DetB, DetC));

	// Compute trace: tr((A#B)(D#C))
	v128 Trace = v128::Mul(AB, v128::Shuffle1(DC, 0, 2, 1, 3));
	Trace = v128::Add(Trace, v128::RotateL(Trace));
	Trace = v128::Add(Trace, v128::RotateL2(Trace));
	Det = v128::Sub(Det, Trace);

	// Check if matrix is invertible (determinant not near zero)
	const v128 bDetTooSmall = v128::CompareL(v128::Abs(Det), v128::Scalar(Epsilon));
	if (v128::Extract_i32(bDetTooSmall, 0) != 0)
		return false;

	// Apply adjugate sign pattern and reciprocal determinant
	const v128 AdjSignMask = v128::Load(1.f, -1.f, -1.f, 1.f);
	const v128 DetRcp = v128::Div(AdjSignMask, Det);

	X = v128::Mul(X, DetRcp);
	Y = v128::Mul(Y, DetRcp);
	Z = v128::Mul(Z, DetRcp);
	W = v128::Mul(W, DetRcp);

	// Store result with adjugate shuffle combined
	m_c[0].v = v128::Shuffle2(X, Z, 3, 1, 3, 1);
	m_c[1].v = v128::Shuffle2(X, Z, 2, 0, 2, 0);
	m_c[2].v = v128::Shuffle2(Y, W, 3, 1, 3, 1);
	m_c[3].v = v128::Shuffle2(Y, W, 2, 0, 2, 0);

	return true;
}

// Type definitions for common vector types using GLSL style names
using mat4 = FMatrix4x4<fp32>;
