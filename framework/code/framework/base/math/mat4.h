// ----------------------------------------------------------------
// File: mat4.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/cpu/numericlimits.h>
#include "vec3.h"
#include "vec4.h"

#ifdef F_WITH_MATH_SIMD
#	include <framework/base/cpu/v128.h>
#	include <framework/base/cpu/v128util.h>
#endif

// ----------------------------------------------------------------
// Namespace:	FMatrix4x4Internal
// Description:	N/A
// ----------------------------------------------------------------
namespace FMatrix4x4Internal
{
	// ----------------------------------------------------------------
	// Class:		LColumn
	// Description:	Basic storage
	// ----------------------------------------------------------------
	template <typename T, bool bSupportsSIMD>
	struct LColumn
	{
		T m[4];

		F_INLINE T& operator[](int i) { return m[i]; }
		F_INLINE const T& operator[](int i) const { return m[i]; }
	};

#ifdef F_WITH_MATH_SIMD
	// ----------------------------------------------------------------
	// Class:		LColumn
	// Description:	Storage with SIMD support
	// ----------------------------------------------------------------
	template <typename T>
	struct LColumn<T, true>
	{
		union
		{
			T m[4];
			v128 v;
		};

		F_INLINE T& operator[](int i) { return m[i]; }
		F_INLINE const T& operator[](int i) const { return m[i]; }
	};
#endif
}

// ----------------------------------------------------------------
// Class:		FMatrix4x4
// Description:	4x4 column-major matrix
// ----------------------------------------------------------------
template <typename T>
class alignas(16) FMatrix4x4
{
	// Check if type supports SIMD operations
#ifdef F_WITH_MATH_SIMD
	static constexpr bool bSupportsSIMD = std::is_same_v<T, float32>;
#else
	static constexpr bool bSupportsSIMD = false;
#endif

public:
	// Construct uninitialized matrix
	constexpr FMatrix4x4() = default;
	// Copy constructor
	constexpr FMatrix4x4(const FMatrix4x4<T>& Other);
	// Construct from three 3D column vectors
	constexpr FMatrix4x4(const FVector3<T>& X, const FVector3<T>& Y, const FVector3<T>& Z);
	// Construct from four 4D column vectors
	constexpr FMatrix4x4(const FVector4<T>& X, const FVector4<T>& Y, const FVector4<T>& Z, const FVector4<T>& W);
	// Construct from pointer to 16 floats in column order
	constexpr explicit FMatrix4x4(const T* pMatrix);
	// Typecast from another matrix type
	template <typename T2> explicit FMatrix4x4(const FMatrix4x4<T2>&);

	// Apply translation (T*M)
	void Translate(const FVector3<T>& Translation);
	// Apply translation (T*M)
	void Translate(const FVector4<T>& Translation);
	// Apply scaling (S*M)
	void Scale(const FVector3<T>& Scaling);
	// Apply scaling (S*M)
	void Scale(const FVector4<T>& Scaling);

	// Invert this matrix (returns true if successful)
	bool Inverse(T Epsilon = FNumericLimits<T>::GetEpsilonNormal());
	// Invert orthogonal matrix (faster than Inverse)
	void InverseOrthogonal();
	// Transpose entire matrix
	void Transpose();
	// Transpose upper-left 3x3
	void Transpose3x3();
	// Orthonormalize upper-left 3x3
	void OrthoNormalize();
	// Returns true if upper-left 3x3 is orthonormal
	bool IsOrthonormal() const;

	// Transform vector by upper-left 3x3 (M*v)
	FVector3<T> Transform3x3(const FVector3<T>& v) const;
	// Transform vector by upper-left 3x3 (M*v)
	FVector4<T> Transform3x3(const FVector4<T>& v) const;
	// Transform vector by transposed 3x3 (v*M)
	FVector3<T> TransformTransposed3x3(const FVector3<T>& v) const;
	// Transform vector by transposed 3x3 (v*M)
	FVector4<T> TransformTransposed3x3(const FVector4<T>& v) const;

	// Matrix multiplication (M*M)
	FMatrix4x4<T> operator * (const FMatrix4x4<T>&) const;
	// Transform 3D vector (M*v with w=1)
	FVector3<T> operator * (const FVector3<T>&) const;
	// Transform 4D vector (M*v)
	FVector4<T> operator * (const FVector4<T>&) const;
	// Transform 3D vector (v*M with w=1)
	template <typename T2> friend FVector3<T2> operator * (const FVector3<T2>&, const FMatrix4x4<T2>&);
	// Transform 4D vector (v*M)
	template <typename T2> friend FVector4<T2> operator * (const FVector4<T2>&, const FMatrix4x4<T2>&);
	// Matrix multiply and assign
	void operator *= (const FMatrix4x4<T>&);
	// Compare equality
	bool operator == (const FMatrix4x4<T>& Other) const;
	// Compare inequality
	bool operator != (const FMatrix4x4<T>& Other) const;
	// Assignment operator
	const FMatrix4x4<T>& operator = (const FMatrix4x4<T>&);
	// Access column by index
	F_INLINE T* operator [] (int i) { return &m_c[i][0]; }
	// Access column by index (const)
	F_INLINE const T* operator [] (int i) const { return &m_c[i][0]; }

	// Set xyzw components of column
	F_INLINE constexpr void SetColumn(int i, const FVector4<T>& v) { F_ASSERT(i >= 0 && i < 4); m_c[i][0] = v.x; m_c[i][1] = v.y; m_c[i][2] = v.z; m_c[i][3] = v.w; }
	// Set xyz components of column
	F_INLINE constexpr void SetColumn3(int i, const FVector3<T>& v) { F_ASSERT(i >= 0 && i < 4); m_c[i][0] = v.x; m_c[i][1] = v.y; m_c[i][2] = v.z; }
	// Set xyzw components of row
	F_INLINE constexpr void SetRow(int i, const FVector4<T>& v) { F_ASSERT(i >= 0 && i < 4); m_c[0][i] = v.x; m_c[1][i] = v.y; m_c[2][i] = v.z; m_c[3][i] = v.w; }
	// Set xyz components of row
	F_INLINE constexpr void SetRow3(int i, const FVector3<T>& v) { F_ASSERT(i >= 0 && i < 4); m_c[0][i] = v.x; m_c[1][i] = v.y; m_c[2][i] = v.z; }
	// Set X-axis of transformation matrix
	F_INLINE constexpr void SetXAxis(const FVector3<T>& v) { SetColumn3(0, v); }
	// Set Y-axis of transformation matrix
	F_INLINE constexpr void SetYAxis(const FVector3<T>& v) { SetColumn3(1, v); }
	// Set Z-axis of transformation matrix
	F_INLINE constexpr void SetZAxis(const FVector3<T>& v) { SetColumn3(2, v); }
	// Set translation of transformation matrix
	F_INLINE constexpr void SetTranslation(const FVector3<T>& v) { SetColumn3(3, v); }

	// Returns xyzw components of column as FVector4
	F_INLINE FVector4<T> GetColumn(int i) const { return FVector4<T>(m_c[i][0], m_c[i][1], m_c[i][2], m_c[i][3]); }
	// Returns xyz components of column as FVector3
	F_INLINE FVector3<T> GetColumn3(int i) const { return FVector3<T>(m_c[i][0], m_c[i][1], m_c[i][2]); }
	// Returns xyzw components of row as FVector4
	F_INLINE FVector4<T> GetRow(int i) const { return FVector4<T>(m_c[0][i], m_c[1][i], m_c[2][i], m_c[3][i]); }
	// Returns xyz components of row as FVector3
	F_INLINE FVector3<T> GetRow3(int i) const { return FVector3<T>(m_c[0][i], m_c[1][i], m_c[2][i]); }
	// Returns X-axis of transformation matrix
	F_INLINE FVector3<T> GetXAxis() const { return GetColumn3(0); }
	// Returns Y-axis of transformation matrix
	F_INLINE FVector3<T> GetYAxis() const { return GetColumn3(1); }
	// Returns Z-axis of transformation matrix
	F_INLINE FVector3<T> GetZAxis() const { return GetColumn3(2); }
	// Returns translation of transformation matrix
	F_INLINE FVector3<T> GetTranslation() const { return GetColumn3(3); }
	// Returns pointer to 16 floats in column order
	F_INLINE T* GetPtr() { return &m_c[0][0]; }
	// Returns const pointer to 16 floats in column order
	F_INLINE const T* GetPtr() const { return &m_c[0][0]; }

	// Constructs a zero matrix
	static constexpr FMatrix4x4<T> ConstructZero();
	// Constructs an identity matrix
	static constexpr FMatrix4x4<T> ConstructIdentity();
	// Constructs a translation matrix
	static FMatrix4x4<T> ConstructTranslation(const FVector3<T>& Translation);
	// Constructs a rotation matrix around X-axis
	static FMatrix4x4<T> ConstructRotationX(T Angle);
	// Constructs a rotation matrix around Y-axis
	static FMatrix4x4<T> ConstructRotationY(T Angle);
	// Constructs a rotation matrix around Z-axis
	static FMatrix4x4<T> ConstructRotationZ(T Angle);
	// Constructs a rotation matrix
	static FMatrix4x4<T> ConstructRotationXYZ(T AngleX, T AngleY, T AngleZ);
	// Constructs a rotation matrix around arbitrary axis
	static FMatrix4x4<T> ConstructArbitraryRotation(const FVector3<T>& Origin, const FVector3<T>& Axis, T Angle);
	// Constructs a scaling matrix
	static FMatrix4x4<T> ConstructScaling(const FVector3<T>& Scaling);

	// Returns the determinant
	static T Determinant(const FMatrix4x4<T>& M);
	// Returns the inverse matrix
	static FMatrix4x4<T> Inverse(const FMatrix4x4<T>& M, T Epsilon = FNumericLimits<T>::GetEpsilonNormal());
	// Returns the inverse of orthogonal matrix
	static FMatrix4x4<T> InverseOrthogonal(const FMatrix4x4<T>& M);
	// Returns the transposed matrix
	static FMatrix4x4<T> Transpose(const FMatrix4x4<T>& M);
	// Returns matrix with transposed 3x3
	static FMatrix4x4<T> Transpose3x3(const FMatrix4x4<T>& M);

private:
	FMatrix4x4Internal::LColumn<T, bSupportsSIMD> m_c[4];
};

// ----------------------------------------------------------------
// Function:	FMatrix4x4
// Description:	Copy constructor
// ----------------------------------------------------------------
template <typename T>
F_INLINE constexpr FMatrix4x4<T>::FMatrix4x4(const FMatrix4x4<T>& Other)
{
	m_c[0] = Other.m_c[0];
	m_c[1] = Other.m_c[1];
	m_c[2] = Other.m_c[2];
	m_c[3] = Other.m_c[3];
}

// ----------------------------------------------------------------
// Function:	FMatrix4x4
// Description:	Constructs from three 3D vectors
// ----------------------------------------------------------------
template <typename T>
F_INLINE constexpr FMatrix4x4<T>::FMatrix4x4(const FVector3<T>& X, const FVector3<T>& Y, const FVector3<T>& Z)
{
	SetColumn(0, FVector4<T>(X, T(0)));
	SetColumn(1, FVector4<T>(Y, T(0)));
	SetColumn(2, FVector4<T>(Z, T(0)));
	SetColumn(3, FVector4<T>(T(0), T(0), T(0), T(1)));
}

// ----------------------------------------------------------------
// Function:	FMatrix4x4
// Description:	Constructs from four 4D vectors
// ----------------------------------------------------------------
template <typename T>
F_INLINE constexpr FMatrix4x4<T>::FMatrix4x4(const FVector4<T>& X, const FVector4<T>& Y, const FVector4<T>& Z, const FVector4<T>& W)
{
	SetColumn(0, X);
	SetColumn(1, Y);
	SetColumn(2, Z);
	SetColumn(3, W);
}

// ----------------------------------------------------------------
// Function:	FMatrix4x4
// Description:	Constructs from pointer to 16 floats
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
// Description:	Typecast constructor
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
// Function:	Translate
// Description:	Applies translation transformation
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
// Function:	Translate
// Description:	Applies translation transformation
// ----------------------------------------------------------------
template <typename T>
F_INLINE void FMatrix4x4<T>::Translate(const FVector4<T>& Translation)
{
	m_c[3][0] += m_c[0][0] * Translation.x + m_c[1][0] * Translation.y + m_c[2][0] * Translation.z;
	m_c[3][1] += m_c[0][1] * Translation.x + m_c[1][1] * Translation.y + m_c[2][1] * Translation.z;
	m_c[3][2] += m_c[0][2] * Translation.x + m_c[1][2] * Translation.y + m_c[2][2] * Translation.z;
	m_c[3][3] += m_c[0][3] * Translation.x + m_c[1][3] * Translation.y + m_c[2][3] * Translation.z;
}

// ----------------------------------------------------------------
// Function:	Scale
// Description:	Applies scaling transformation
// ----------------------------------------------------------------
template <typename T>
F_INLINE void FMatrix4x4<T>::Scale(const FVector3<T>& Scaling)
{
	m_c[0][0] *= Scaling.x; m_c[0][1] *= Scaling.x; m_c[0][2] *= Scaling.x; m_c[0][3] *= Scaling.x;
	m_c[1][0] *= Scaling.y; m_c[1][1] *= Scaling.y; m_c[1][2] *= Scaling.y; m_c[1][3] *= Scaling.y;
	m_c[2][0] *= Scaling.z; m_c[2][1] *= Scaling.z; m_c[2][2] *= Scaling.z; m_c[2][3] *= Scaling.z;
}

// ----------------------------------------------------------------
// Function:	Scale
// Description:	Applies scaling transformation
// ----------------------------------------------------------------
template <typename T>
F_INLINE void FMatrix4x4<T>::Scale(const FVector4<T>& Scaling)
{
	m_c[0][0] *= Scaling.x; m_c[0][1] *= Scaling.x; m_c[0][2] *= Scaling.x; m_c[0][3] *= Scaling.x;
	m_c[1][0] *= Scaling.y; m_c[1][1] *= Scaling.y; m_c[1][2] *= Scaling.y; m_c[1][3] *= Scaling.y;
	m_c[2][0] *= Scaling.z; m_c[2][1] *= Scaling.z; m_c[2][2] *= Scaling.z; m_c[2][3] *= Scaling.z;
}

// ----------------------------------------------------------------
// Function:	Inverse
// Description:	Inverts matrix in-place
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

	const T DeterminantRcp = FMath::Rcp(Determinant);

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
// Description:	Inverts orthogonal matrix in-place
// ----------------------------------------------------------------
template <typename T>
void FMatrix4x4<T>::InverseOrthogonal()
{
	FVector3<T> Translation = GetTranslation();
	FVector3<T> NewTranslation(
		-FVector3<T>::Dot(Translation, GetColumn3(0)),
		-FVector3<T>::Dot(Translation, GetColumn3(1)),
		-FVector3<T>::Dot(Translation, GetColumn3(2))
	);

	Transpose3x3();
	SetTranslation(NewTranslation);
}

// ----------------------------------------------------------------
// Function:	Transpose
// Description:	Transposes entire matrix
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
// Description:	Transposes upper-left 3x3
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
// Description:	Orthonormalizes upper-left 3x3
// ----------------------------------------------------------------
template <typename T>
void FMatrix4x4<T>::OrthoNormalize()
{
	FVector3<T> x = GetXAxis();
	FVector3<T> y = GetYAxis();
	FVector3<T> z = GetZAxis();

	x = FVector3<T>::Normalize(x);
	y = FVector3<T>::OrthoNormalize(y, x);
	z = FVector3<T>::Cross(x, y);

	SetXAxis(x);
	SetYAxis(y);
	SetZAxis(z);
}

// ----------------------------------------------------------------
// Function:	IsOrthonormal
// Description:	Checks if upper-left 3x3 submatrix is orthonormal
// ----------------------------------------------------------------
template <typename T>
bool FMatrix4x4<T>::IsOrthonormal() const
{
	const FVector3<T> x = GetXAxis();
	const FVector3<T> y = GetYAxis();
	const FVector3<T> z = GetZAxis();

	if (!FVector3<T>::IsNormalized(x) || !FVector3<T>::IsNormalized(y) || !FVector3<T>::IsNormalized(z))
		return false;

	if (!FVector3<T>::IsOrthogonal(x, y))
		return false;
	if (!FVector3<T>::IsOrthogonal(x, z))
		return false;
	if (!FVector3<T>::IsOrthogonal(y, z))
		return false;

	return true;
}

// ----------------------------------------------------------------
// Function:	Transform3x3
// Description:	Transforms vector by 3x3 submatrix
// ----------------------------------------------------------------
template <typename T>
F_INLINE FVector3<T> FMatrix4x4<T>::Transform3x3(const FVector3<T>& v) const
{
	return FVector3<T>(
		v.x * m_c[0][0] + v.y * m_c[1][0] + v.z * m_c[2][0],
		v.x * m_c[0][1] + v.y * m_c[1][1] + v.z * m_c[2][1],
		v.x * m_c[0][2] + v.y * m_c[1][2] + v.z * m_c[2][2]
	);
}

// ----------------------------------------------------------------
// Function:	Transform3x3
// Description:	Transforms vector by 3x3 submatrix and preserves w
// ----------------------------------------------------------------
template <typename T>
F_INLINE FVector4<T> FMatrix4x4<T>::Transform3x3(const FVector4<T>& v) const
{
	return FVector4<T>(
		v.x * m_c[0][0] + v.y * m_c[1][0] + v.z * m_c[2][0],
		v.x * m_c[0][1] + v.y * m_c[1][1] + v.z * m_c[2][1],
		v.x * m_c[0][2] + v.y * m_c[1][2] + v.z * m_c[2][2],
		v.w
	);
}

// ----------------------------------------------------------------
// Function:	TransformTransposed3x3
// Description:	Transforms vector by transposed 3x3
// ----------------------------------------------------------------
template <typename T>
F_INLINE FVector3<T> FMatrix4x4<T>::TransformTransposed3x3(const FVector3<T>& v) const
{
	return FVector3<T>(
		v.x * m_c[0][0] + v.y * m_c[0][1] + v.z * m_c[0][2],
		v.x * m_c[1][0] + v.y * m_c[1][1] + v.z * m_c[1][2],
		v.x * m_c[2][0] + v.y * m_c[2][1] + v.z * m_c[2][2]
	);
}

// ----------------------------------------------------------------
// Function:	TransformTransposed3x3
// Description:	Transforms vector by transposed 3x3 and preserves w
// ----------------------------------------------------------------
template <typename T>
F_INLINE FVector4<T> FMatrix4x4<T>::TransformTransposed3x3(const FVector4<T>& v) const
{
	return FVector4<T>(
		v.x * m_c[0][0] + v.y * m_c[0][1] + v.z * m_c[0][2],
		v.x * m_c[1][0] + v.y * m_c[1][1] + v.z * m_c[1][2],
		v.x * m_c[2][0] + v.y * m_c[2][1] + v.z * m_c[2][2],
		v.w
	);
}

// ----------------------------------------------------------------
// Function:	operator *
// Description:	Matrix multiplication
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
// Description:	Transform vector (w=1)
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
// Description:	Transform vector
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
// Description:	Transform vector (v*M with w=1)
// ----------------------------------------------------------------
template <typename T>
F_INLINE FVector3<T> operator * (const FVector3<T>& v, const FMatrix4x4<T>& M)
{
	return FVector3<T>(
		v.x * M.m_c[0][0] + v.y * M.m_c[0][1] + v.z * M.m_c[0][2] + M.m_c[0][3],
		v.x * M.m_c[1][0] + v.y * M.m_c[1][1] + v.z * M.m_c[1][2] + M.m_c[1][3],
		v.x * M.m_c[2][0] + v.y * M.m_c[2][1] + v.z * M.m_c[2][2] + M.m_c[2][3]
	);
}

// ----------------------------------------------------------------
// Function:	operator *
// Description:	Transform vector (v*M)
// ----------------------------------------------------------------
template <typename T>
F_INLINE FVector4<T> operator * (const FVector4<T>& v, const FMatrix4x4<T>& M)
{
	return FVector4<T>(
		v.x * M.m_c[0][0] + v.y * M.m_c[0][1] + v.z * M.m_c[0][2] + v.w * M.m_c[0][3],
		v.x * M.m_c[1][0] + v.y * M.m_c[1][1] + v.z * M.m_c[1][2] + v.w * M.m_c[1][3],
		v.x * M.m_c[2][0] + v.y * M.m_c[2][1] + v.z * M.m_c[2][2] + v.w * M.m_c[2][3],
		v.x * M.m_c[3][0] + v.y * M.m_c[3][1] + v.z * M.m_c[3][2] + v.w * M.m_c[3][3]
	);
}

// ----------------------------------------------------------------
// Function:	operator *=
// Description:	Multiply and assign
// ----------------------------------------------------------------
template <typename T>
F_INLINE void FMatrix4x4<T>::operator *= (const FMatrix4x4<T>& M)
{
	*this = *this * M;
}

// ----------------------------------------------------------------
// Function:	operator ==
// Description:	Compare equality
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
// Description:	Compare inequality
// ----------------------------------------------------------------
template <typename T>
F_INLINE bool FMatrix4x4<T>::operator != (const FMatrix4x4<T>& M) const
{
	return !(*this == M);
}

// ----------------------------------------------------------------
// Function:	operator =
// Description:	Assignment operator
// ----------------------------------------------------------------
template <typename T>
F_INLINE const FMatrix4x4<T>& FMatrix4x4<T>::operator = (const FMatrix4x4<T>& M)
{
	m_c[0] = M.m_c[0];
	m_c[1] = M.m_c[1];
	m_c[2] = M.m_c[2];
	m_c[3] = M.m_c[3];
	return *this;
}

// ----------------------------------------------------------------
// Function:	ConstructZero
// Description:	Constructs a zero matrix
// ----------------------------------------------------------------
template <typename T>
F_INLINE constexpr FMatrix4x4<T> FMatrix4x4<T>::ConstructZero()
{
	return FMatrix4x4<T>(FVector4<T>(0, 0, 0, 0), FVector4<T>(0, 0, 0, 0), FVector4<T>(0, 0, 0, 0), FVector4<T>(0, 0, 0, 0));
}

// ----------------------------------------------------------------
// Function:	ConstructIdentity
// Description:	Constructs an identity matrix
// ----------------------------------------------------------------
template <typename T>
F_INLINE constexpr FMatrix4x4<T> FMatrix4x4<T>::ConstructIdentity()
{
	return FMatrix4x4<T>(FVector4<T>(1, 0, 0, 0), FVector4<T>(0, 1, 0, 0), FVector4<T>(0, 0, 1, 0), FVector4<T>(0, 0, 0, 1));
}

// ----------------------------------------------------------------
// Function:	ConstructTranslation
// Description:	Constructs a translation matrix
// ----------------------------------------------------------------
template <typename T>
F_INLINE FMatrix4x4<T> FMatrix4x4<T>::ConstructTranslation(const FVector3<T>& Translation)
{
	FMatrix4x4<T> m = ConstructIdentity();
	m.SetTranslation(Translation);
	return m;
}

// ----------------------------------------------------------------
// Function:	ConstructRotationX
// Description:	Constructs a rotation matrix around X-axis
// ----------------------------------------------------------------
template <typename T>
F_INLINE FMatrix4x4<T> FMatrix4x4<T>::ConstructRotationX(T Angle)
{
	T sx, cx;
	FMath::SinCos(Angle, sx, cx);

	return FMatrix4x4<T>(
		FVector4<T>(T(1), T(0), T(0), T(0)),
		FVector4<T>(T(0), cx, sx, T(0)),
		FVector4<T>(T(0), -sx, cx, T(0)),
		FVector4<T>(T(0), T(0), T(0), T(1))
	);
}

// ----------------------------------------------------------------
// Function:	ConstructRotationY
// Description:	Constructs a rotation matrix around Y-axis
// ----------------------------------------------------------------
template <typename T>
F_INLINE FMatrix4x4<T> FMatrix4x4<T>::ConstructRotationY(T Angle)
{
	T sy, cy;
	FMath::SinCos(Angle, sy, cy);

	return FMatrix4x4<T>(
		FVector4<T>(cy, T(0), -sy, T(0)),
		FVector4<T>(T(0), T(1), T(0), T(0)),
		FVector4<T>(sy, T(0), cy, T(0)),
		FVector4<T>(T(0), T(0), T(0), T(1))
	);
}

// ----------------------------------------------------------------
// Function:	ConstructRotationZ
// Description:	Constructs a rotation matrix around Z-axis
// ----------------------------------------------------------------
template <typename T>
F_INLINE FMatrix4x4<T> FMatrix4x4<T>::ConstructRotationZ(T Angle)
{
	T sz, cz;
	FMath::SinCos(Angle, sz, cz);

	return FMatrix4x4<T>(
		FVector4<T>(cz, sz, T(0), T(0)),
		FVector4<T>(-sz, cz, T(0), T(0)),
		FVector4<T>(T(0), T(0), T(1), T(0)),
		FVector4<T>(T(0), T(0), T(0), T(1))
	);
}

// ----------------------------------------------------------------
// Function:	ConstructRotationXYZ
// Description:	Constructs a rotation matrix (XYZ order)
// ----------------------------------------------------------------
template <typename T>
F_INLINE FMatrix4x4<T> FMatrix4x4<T>::ConstructRotationXYZ(T AngleX, T AngleY, T AngleZ)
{
	T sx, cx, sy, cy, sz, cz;
	FMath::SinCos(AngleX, sx, cx);
	FMath::SinCos(AngleY, sy, cy);
	FMath::SinCos(AngleZ, sz, cz);

	return FMatrix4x4<T>(
		FVector4<T>(cy * cz, cx * sz + sx * sy * cz, sx * sz - cx * sy * cz, T(0)),
		FVector4<T>(-cy * sz, cx * cz - sx * sy * sz, sx * cz + cx * sy * sz, T(0)),
		FVector4<T>(sy, -sx * cy, cx * cy, T(0)),
		FVector4<T>(T(0), T(0), T(0), T(1))
	);
}

// ----------------------------------------------------------------
// Function:	ConstructArbitraryRotation
// Description:	Constructs a rotation around arbitrary axis
// ----------------------------------------------------------------
template <typename T>
FMatrix4x4<T> FMatrix4x4<T>::ConstructArbitraryRotation(const FVector3<T>& Origin, const FVector3<T>& Axis, T Angle)
{
	T sa, ca;
	FMath::SinCos(Angle, sa, ca);

	const FVector3<T> a = FVector3<T>::Normalize(Axis);
	const T ca2 = T(1) - ca;

	// Rotation matrix elements (Rodrigues' rotation formula)
	const T m00 = ca + a.x * a.x * ca2;
	const T m01 = a.x * a.y * ca2 + a.z * sa;
	const T m02 = a.x * a.z * ca2 - a.y * sa;

	const T m10 = a.y * a.x * ca2 - a.z * sa;
	const T m11 = ca + a.y * a.y * ca2;
	const T m12 = a.y * a.z * ca2 + a.x * sa;

	const T m20 = a.z * a.x * ca2 + a.y * sa;
	const T m21 = a.z * a.y * ca2 - a.x * sa;
	const T m22 = ca + a.z * a.z * ca2;

	// Translation: Origin - R * Origin
	const T tx = Origin.x - (Origin.x * m00 + Origin.y * m10 + Origin.z * m20);
	const T ty = Origin.y - (Origin.x * m01 + Origin.y * m11 + Origin.z * m21);
	const T tz = Origin.z - (Origin.x * m02 + Origin.y * m12 + Origin.z * m22);

	return FMatrix4x4<T>(
		FVector4<T>(m00, m01, m02, T(0)),
		FVector4<T>(m10, m11, m12, T(0)),
		FVector4<T>(m20, m21, m22, T(0)),
		FVector4<T>(tx, ty, tz, T(1))
	);
}

// ----------------------------------------------------------------
// Function:	ConstructScaling
// Description:	Constructs a scaling matrix
// ----------------------------------------------------------------
template <typename T>
F_INLINE FMatrix4x4<T> FMatrix4x4<T>::ConstructScaling(const FVector3<T>& Scaling)
{
	return FMatrix4x4<T>(
		FVector4<T>(Scaling.x, T(0), T(0), T(0)),
		FVector4<T>(T(0), Scaling.y, T(0), T(0)),
		FVector4<T>(T(0), T(0), Scaling.z, T(0)),
		FVector4<T>(T(0), T(0), T(0), T(1))
	);
}

// ----------------------------------------------------------------
// Function:	Determinant
// Description:	Calculates determinant using cofactor expansion
// ----------------------------------------------------------------
template <typename T>
F_INLINE T FMatrix4x4<T>::Determinant(const FMatrix4x4<T>& M)
{
	// Calculate 2x2 sub-determinants required for 4x4 determinant
	const T det2_01_01 = M.m_c[0][0] * M.m_c[1][1] - M.m_c[0][1] * M.m_c[1][0];
	const T det2_01_02 = M.m_c[0][0] * M.m_c[1][2] - M.m_c[0][2] * M.m_c[1][0];
	const T det2_01_03 = M.m_c[0][0] * M.m_c[1][3] - M.m_c[0][3] * M.m_c[1][0];
	const T det2_01_12 = M.m_c[0][1] * M.m_c[1][2] - M.m_c[0][2] * M.m_c[1][1];
	const T det2_01_13 = M.m_c[0][1] * M.m_c[1][3] - M.m_c[0][3] * M.m_c[1][1];
	const T det2_01_23 = M.m_c[0][2] * M.m_c[1][3] - M.m_c[0][3] * M.m_c[1][2];

	// Calculate 3x3 sub-determinants required for 4x4 determinant
	const T det3_201_012 = M.m_c[2][0] * det2_01_12 - M.m_c[2][1] * det2_01_02 + M.m_c[2][2] * det2_01_01;
	const T det3_201_013 = M.m_c[2][0] * det2_01_13 - M.m_c[2][1] * det2_01_03 + M.m_c[2][3] * det2_01_01;
	const T det3_201_023 = M.m_c[2][0] * det2_01_23 - M.m_c[2][2] * det2_01_03 + M.m_c[2][3] * det2_01_02;
	const T det3_201_123 = M.m_c[2][1] * det2_01_23 - M.m_c[2][2] * det2_01_13 + M.m_c[2][3] * det2_01_12;

	// Calculate final 4x4 determinant using cofactor expansion
	return (-det3_201_123 * M.m_c[3][0] + det3_201_023 * M.m_c[3][1] - det3_201_013 * M.m_c[3][2] + det3_201_012 * M.m_c[3][3]);
}

// ----------------------------------------------------------------
// Function:	Inverse
// Description:	Returns inverse matrix
// ----------------------------------------------------------------
template <typename T>
FMatrix4x4<T> FMatrix4x4<T>::Inverse(const FMatrix4x4<T>& M, T Epsilon)
{
	FMatrix4x4<T> Result = M;
	F_VERIFY(Result.Inverse(Epsilon));
	return Result;
}

// ----------------------------------------------------------------
// Function:	InverseOrthogonal
// Description:	Returns inverse of orthogonal matrix
// ----------------------------------------------------------------
template <typename T>
FMatrix4x4<T> FMatrix4x4<T>::InverseOrthogonal(const FMatrix4x4<T>& M)
{
	FMatrix4x4<T> Result = M;
	Result.InverseOrthogonal();
	return Result;
}

// ----------------------------------------------------------------
// Function:	Transpose
// Description:	Returns transposed matrix
// ----------------------------------------------------------------
template <typename T>
FMatrix4x4<T> FMatrix4x4<T>::Transpose(const FMatrix4x4<T>& M)
{
	FMatrix4x4<T> Result = M;
	Result.Transpose();
	return Result;
}

// ----------------------------------------------------------------
// Function:	Transpose3x3
// Description:	Returns matrix with transposed 3x3
// ----------------------------------------------------------------
template <typename T>
FMatrix4x4<T> FMatrix4x4<T>::Transpose3x3(const FMatrix4x4<T>& M)
{
	FMatrix4x4<T> Result = M;
	Result.Transpose3x3();
	return Result;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#ifdef F_WITH_MATH_SIMD

// ----------------------------------------------------------------
// Function:	FMatrix4x4
// Description:	SIMD-optimized copy constructor
// ----------------------------------------------------------------
template <>
F_INLINE constexpr FMatrix4x4<float32>::FMatrix4x4(const FMatrix4x4<float32>& Other)
{
	m_c[0].v = Other.m_c[0].v;
	m_c[1].v = Other.m_c[1].v;
	m_c[2].v = Other.m_c[2].v;
	m_c[3].v = Other.m_c[3].v;
}

// ----------------------------------------------------------------
// Function:	Translate
// Description:	SIMD-optimized translation
// ----------------------------------------------------------------
template <>
F_INLINE void FMatrix4x4<float32>::Translate(const FVector3<float32>& Translation)
{
	const v128 Tx = v128::Scalar(Translation.x);
	const v128 Ty = v128::Scalar(Translation.y);
	const v128 Tz = v128::Scalar(Translation.z);

	v128 Tmp;
	Tmp = v128::Mul(m_c[0].v, Tx);
	Tmp = v128::MulAdd(m_c[1].v, Ty, Tmp);
	Tmp = v128::MulAdd(m_c[2].v, Tz, Tmp);
	m_c[3].v = v128::Add(m_c[3].v, Tmp);
}

// ----------------------------------------------------------------
// Function:	Translate
// Description:	SIMD-optimized translation
// ----------------------------------------------------------------
template <>
F_INLINE void FMatrix4x4<float32>::Translate(const FVector4<float32>& Translation)
{
	const v128 Tx = v128::Splat<0>(Translation.v);
	const v128 Ty = v128::Splat<1>(Translation.v);
	const v128 Tz = v128::Splat<2>(Translation.v);

	v128 Tmp;
	Tmp = v128::Mul(m_c[0].v, Tx);
	Tmp = v128::MulAdd(m_c[1].v, Ty, Tmp);
	Tmp = v128::MulAdd(m_c[2].v, Tz, Tmp);
	m_c[3].v = v128::Add(m_c[3].v, Tmp);
}

// ----------------------------------------------------------------
// Function:	Scale
// Description:	SIMD-optimized scaling
// ----------------------------------------------------------------
template <>
F_INLINE void FMatrix4x4<float32>::Scale(const FVector3<float32>& Scaling)
{
	m_c[0].v = v128::Mul(m_c[0].v, v128::Scalar(Scaling.x));
	m_c[1].v = v128::Mul(m_c[1].v, v128::Scalar(Scaling.y));
	m_c[2].v = v128::Mul(m_c[2].v, v128::Scalar(Scaling.z));
}

// ----------------------------------------------------------------
// Function:	Scale
// Description:	SIMD-optimized scaling
// ----------------------------------------------------------------
template <>
F_INLINE void FMatrix4x4<float32>::Scale(const FVector4<float32>& Scaling)
{
	m_c[0].v = v128::Mul(m_c[0].v, Scaling.v);
	m_c[1].v = v128::Mul(m_c[1].v, Scaling.v);
	m_c[2].v = v128::Mul(m_c[2].v, Scaling.v);
}

// ----------------------------------------------------------------
// Function:	Inverse
// Description:	SIMD-optimized matrix inversion
// ----------------------------------------------------------------
template <>
F_INLINE bool FMatrix4x4<float32>::Inverse(float32 Epsilon)
{
	return v128Util::ColumnMajor::MatrixInverse(
		m_c[0].v, m_c[1].v, m_c[2].v, m_c[3].v,
		m_c[0].v, m_c[1].v, m_c[2].v, m_c[3].v,
		v128::Scalar(Epsilon)
	);
}

// ----------------------------------------------------------------
// Function:	InverseOrthogonal
// Description:	SIMD-optimized orthogonal matrix inversion
// ----------------------------------------------------------------
template <>
F_INLINE void FMatrix4x4<float32>::InverseOrthogonal()
{
	v128Util::ColumnMajor::MatrixInverseOrthogonal(
		m_c[0].v, m_c[1].v, m_c[2].v, m_c[3].v,
		m_c[0].v, m_c[1].v, m_c[2].v, m_c[3].v
	);
}

// ----------------------------------------------------------------
// Function:	Transpose
// Description:	SIMD-optimized transpose
// ----------------------------------------------------------------
template <>
F_INLINE void FMatrix4x4<float32>::Transpose()
{
	v128Util::Transpose(m_c[0].v, m_c[1].v, m_c[2].v, m_c[3].v);
}

// ----------------------------------------------------------------
// Function:	Transpose3x3
// Description:	SIMD-optimized 3x3 transpose
// ----------------------------------------------------------------
template <>
F_INLINE void FMatrix4x4<float32>::Transpose3x3()
{
	v128Util::Transpose3x3(m_c[0].v, m_c[1].v, m_c[2].v);
}

// ----------------------------------------------------------------
// Function:	OrthoNormalize
// Description:	SIMD-optimized orthonormalization
// ----------------------------------------------------------------
template <>
F_INLINE void FMatrix4x4<float32>::OrthoNormalize()
{
	// Normalize X axis
	m_c[0].v = v128Util::Normalize3(m_c[0].v);

	// Orthogonalize Y against X: Y = Y - X * dot(Y, X)
	const v128 Projection = v128::Mul(m_c[0].v, v128::Dot3(m_c[0].v, m_c[1].v));
	const v128 Orthogonal = v128Util::Normalize3(v128::Sub(m_c[1].v, Projection));
	m_c[1].v = v128::ReplaceW(Orthogonal, m_c[1].v);

	// Z = Cross(X, Y)
	m_c[2].v = v128::ReplaceW(v128Util::Cross3(m_c[0].v, m_c[1].v), m_c[2].v);
}

// ----------------------------------------------------------------
// Function:	IsOrthonormal
// Description:	SIMD-optimized orthonormality check
// ----------------------------------------------------------------
template <>
F_INLINE bool FMatrix4x4<float32>::IsOrthonormal() const
{
	const v128 Epsilon = v128::Scalar(FNumericLimits<float32>::GetEpsilonNormal());
	const v128 One = v128::Scalar(1.0f);

	// Check if all axes are normalized
	const v128 LenSqX = v128Util::HSum3(v128::Mul(m_c[0].v, m_c[0].v));
	const v128 LenSqY = v128Util::HSum3(v128::Mul(m_c[1].v, m_c[1].v));
	const v128 LenSqZ = v128Util::HSum3(v128::Mul(m_c[2].v, m_c[2].v));

	if (v128::Any(v128::CompareGE(v128::Abs(v128::Sub(LenSqX, One)), Epsilon)))
		return false;
	if (v128::Any(v128::CompareGE(v128::Abs(v128::Sub(LenSqY, One)), Epsilon)))
		return false;
	if (v128::Any(v128::CompareGE(v128::Abs(v128::Sub(LenSqZ, One)), Epsilon)))
		return false;

	// Check orthogonality
	const v128 DotXY = v128Util::HSum3(v128::Mul(m_c[0].v, m_c[1].v));
	const v128 DotXZ = v128Util::HSum3(v128::Mul(m_c[0].v, m_c[2].v));
	const v128 DotYZ = v128Util::HSum3(v128::Mul(m_c[1].v, m_c[2].v));

	if (v128::Any(v128::CompareGE(v128::Abs(DotXY), Epsilon)))
		return false;
	if (v128::Any(v128::CompareGE(v128::Abs(DotXZ), Epsilon)))
		return false;
	if (v128::Any(v128::CompareGE(v128::Abs(DotYZ), Epsilon)))
		return false;

	return true;
}

// ----------------------------------------------------------------
// Function:	Transform3x3
// Description:	SIMD-optimized 3x3 transformation
// ----------------------------------------------------------------
template <>
F_INLINE FVector4<float32> FMatrix4x4<float32>::Transform3x3(const FVector4<float32>& v) const
{
	return v128Util::ColumnMajor::Transform3x3(m_c[0].v, m_c[1].v, m_c[2].v, v.v);
}

// ----------------------------------------------------------------
// Function:	TransformTransposed3x3
// Description:	SIMD-optimized transposed 3x3 transformation
// ----------------------------------------------------------------
template <>
F_INLINE FVector4<float32> FMatrix4x4<float32>::TransformTransposed3x3(const FVector4<float32>& v) const
{
	return v128Util::ColumnMajor::TransformTransposed3x3(m_c[0].v, m_c[1].v, m_c[2].v, v.v);
}

// ----------------------------------------------------------------
// Function:	operator *
// Description:	SIMD-optimized matrix multiplication
// ----------------------------------------------------------------
template <>
F_INLINE FMatrix4x4<float32> FMatrix4x4<float32>::operator * (const FMatrix4x4<float32>& M) const
{
	FMatrix4x4<float32> R;

	v128Util::ColumnMajor::MatrixMultiply(
		m_c[0].v, m_c[1].v, m_c[2].v, m_c[3].v,
		M.m_c[0].v, M.m_c[1].v, M.m_c[2].v, M.m_c[3].v,
		R.m_c[0].v, R.m_c[1].v, R.m_c[2].v, R.m_c[3].v
	);

	return R;
}

// ----------------------------------------------------------------
// Function:	operator *
// Description:	SIMD-optimized matrix-vector multiplication
// ----------------------------------------------------------------
template <>
F_INLINE FVector4<float32> FMatrix4x4<float32>::operator * (const FVector4<float32>& v) const
{
	return v128Util::ColumnMajor::Transform(m_c[0].v, m_c[1].v, m_c[2].v, m_c[3].v, v.v);
}

// ----------------------------------------------------------------
// Function:	operator *
// Description:	SIMD-optimized vector-matrix multiplication
// ----------------------------------------------------------------
template <>
F_INLINE FVector4<float32> operator * (const FVector4<float32>& v, const FMatrix4x4<float32>& M)
{
	return v128Util::ColumnMajor::TransformTransposed(M.m_c[0].v, M.m_c[1].v, M.m_c[2].v, M.m_c[3].v, v.v);
}

// ----------------------------------------------------------------
// Function:	operator *=
// Description:	SIMD-optimized multiply and assign
// ----------------------------------------------------------------
template <>
F_INLINE void FMatrix4x4<float32>::operator *= (const FMatrix4x4<float32>& M)
{
	v128Util::ColumnMajor::MatrixMultiply(
		m_c[0].v, m_c[1].v, m_c[2].v, m_c[3].v,
		M.m_c[0].v, M.m_c[1].v, M.m_c[2].v, M.m_c[3].v,
		m_c[0].v, m_c[1].v, m_c[2].v, m_c[3].v
	);
}

// ----------------------------------------------------------------
// Function:	operator ==
// Description:	SIMD-optimized equality comparison
// ----------------------------------------------------------------
template <>
F_INLINE bool FMatrix4x4<float32>::operator == (const FMatrix4x4<float32>& M) const
{
	const v128 Cmp0 = v128::CompareEQ(m_c[0].v, M.m_c[0].v);
	const v128 Cmp1 = v128::CompareEQ(m_c[1].v, M.m_c[1].v);
	const v128 Cmp2 = v128::CompareEQ(m_c[2].v, M.m_c[2].v);
	const v128 Cmp3 = v128::CompareEQ(m_c[3].v, M.m_c[3].v);
	return v128::All(v128::And(v128::And(Cmp0, Cmp1), v128::And(Cmp2, Cmp3)));
}

// ----------------------------------------------------------------
// Function:	operator !=
// Description:	SIMD-optimized inequality comparison
// ----------------------------------------------------------------
template <>
F_INLINE bool FMatrix4x4<float32>::operator != (const FMatrix4x4<float32>& M) const
{
	const v128 Cmp0 = v128::CompareNEQ(m_c[0].v, M.m_c[0].v);
	const v128 Cmp1 = v128::CompareNEQ(m_c[1].v, M.m_c[1].v);
	const v128 Cmp2 = v128::CompareNEQ(m_c[2].v, M.m_c[2].v);
	const v128 Cmp3 = v128::CompareNEQ(m_c[3].v, M.m_c[3].v);
	return v128::Any(v128::Or(v128::Or(Cmp0, Cmp1), v128::Or(Cmp2, Cmp3)));
}

// ----------------------------------------------------------------
// Function:	operator =
// Description:	SIMD-optimized assignment
// ----------------------------------------------------------------
template <>
F_INLINE const FMatrix4x4<float32>& FMatrix4x4<float32>::operator = (const FMatrix4x4<float32>& M)
{
	m_c[0].v = M.m_c[0].v;
	m_c[1].v = M.m_c[1].v;
	m_c[2].v = M.m_c[2].v;
	m_c[3].v = M.m_c[3].v;
	return *this;
}

// ----------------------------------------------------------------
// Function:	SetColumn
// Description:	SIMD-optimized column setter
// ----------------------------------------------------------------
template <>
F_INLINE constexpr void FMatrix4x4<float32>::SetColumn(int i, const FVector4<float32>& v)
{
	m_c[i].v = v.v;
}

// ----------------------------------------------------------------
// Function:	GetColumn
// Description:	SIMD-optimized column getter
// ----------------------------------------------------------------
template <>
F_INLINE FVector4<float32> FMatrix4x4<float32>::GetColumn(int i) const
{
	return m_c[i].v;
}

// ----------------------------------------------------------------
// Function:	Determinant
// Description:	SIMD-optimized determinant calculation
// ----------------------------------------------------------------
template <>
F_INLINE float32 FMatrix4x4<float32>::Determinant(const FMatrix4x4<float32>& M)
{
	return v128::Extract<0>(
		v128Util::ColumnMajor::MatrixDeterminant(M.m_c[0].v, M.m_c[1].v, M.m_c[2].v, M.m_c[3].v)
	);
}

// ----------------------------------------------------------------
// Function:	Inverse
// Description:	SIMD-optimized inverse matrix
// ----------------------------------------------------------------
template <>
F_INLINE FMatrix4x4<float32> FMatrix4x4<float32>::Inverse(const FMatrix4x4<float32>& M, float32 Epsilon)
{
	FMatrix4x4<float32> Result;
	v128Util::ColumnMajor::MatrixInverse(
		M.m_c[0].v, M.m_c[1].v, M.m_c[2].v, M.m_c[3].v,
		Result.m_c[0].v, Result.m_c[1].v, Result.m_c[2].v, Result.m_c[3].v,
		v128::Scalar(Epsilon)
	);
	return Result;
}

// ----------------------------------------------------------------
// Function:	InverseOrthogonal
// Description:	SIMD-optimized inverse orthogonal matrix
// ----------------------------------------------------------------
template <>
F_INLINE FMatrix4x4<float32> FMatrix4x4<float32>::InverseOrthogonal(const FMatrix4x4<float32>& M)
{
	FMatrix4x4<float32> Result;
	v128Util::ColumnMajor::MatrixInverseOrthogonal(
		M.m_c[0].v, M.m_c[1].v, M.m_c[2].v, M.m_c[3].v,
		Result.m_c[0].v, Result.m_c[1].v, Result.m_c[2].v, Result.m_c[3].v
	);
	return Result;
}

// ----------------------------------------------------------------
// Function:	Transpose
// Description:	SIMD-optimized transpose
// ----------------------------------------------------------------
template <>
F_INLINE FMatrix4x4<float32> FMatrix4x4<float32>::Transpose(const FMatrix4x4<float32>& M)
{
	FMatrix4x4<float32> Result;
	v128Util::Transpose(M.m_c[0].v, M.m_c[1].v, M.m_c[2].v, M.m_c[3].v, Result.m_c[0].v, Result.m_c[1].v, Result.m_c[2].v, Result.m_c[3].v);
	return Result;
}

#endif // F_WITH_MATH_SIMD

// Type definitions for common vector types using GLSL style names
using mat4 = FMatrix4x4<float32>;
using mat4x4 = FMatrix4x4<float32>;
