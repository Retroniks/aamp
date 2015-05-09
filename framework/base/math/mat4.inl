// ----------------------------------------------------------------
// File: mat4.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/memory/memory.h>
#include "quaternion.h"
#include "mat4.h"

const fp64 MAT4_INVERSE_EPSILON = 1e-14;

template <typename T>
FMatrix4x4<T> FMatrix4x4<T>::ms_Identity(FVector4<T>(1,0,0,0), FVector4<T>(0,1,0,0), FVector4<T>(0,0,1,0), FVector4<T>(0,0,0,1));

// ----------------------------------------------------------------
// Function:	FMatrix4x4
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
FMatrix4x4<T>::FMatrix4x4()
{
}

// ----------------------------------------------------------------
// Function:	FMatrix4x4
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
FMatrix4x4<T>::FMatrix4x4(const FVector3<T>& X, const FVector3<T>& Y, const FVector3<T>& Z)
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
FMatrix4x4<T>::FMatrix4x4(const FVector4<T>& X, const FVector4<T>& Y, const FVector4<T>& Z, const FVector4<T>& W)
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
FMatrix4x4<T>::FMatrix4x4(const T* pMatrix)
{
	for (int y = 0; y < 4; y++)
		for (int x = 0; x < 4; x++)
			m_c[y][x] = *pMatrix++;
}

// ----------------------------------------------------------------
// Function:	FMatrix4x4
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
template <typename T2>
FMatrix4x4<T>::FMatrix4x4(const FMatrix4x4<T2>& M)
{
	for (int y = 0; y < 4; y++)
		for (int x = 0; x < 4; x++)
			m_c[y][x] = (T)M[y][x];
}

// ----------------------------------------------------------------
// Function:	operator *=
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
void FMatrix4x4<T>::operator *= (const FMatrix4x4<T>& M)
{
	*this = *this * M;
}

// ----------------------------------------------------------------
// Function:	operator *
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
FMatrix4x4<T> FMatrix4x4<T>::operator * (const FMatrix4x4<T>& M) const
{
	FMatrix4x4<T> R;

	for (int i = 0; i < 4; i++)
		for (int j = 0; j < 4; j++)
		{
			R.m_c[i][j] = 0;

			for (int a = 0; a < 4; a++)
				R.m_c[i][j] += m_c[a][j] * M.m_c[i][a];
		}

	return R;
}

// ----------------------------------------------------------------
// Function:	operator *
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
FVector3<T> FMatrix4x4<T>::operator * (const FVector3<T>& v) const
{
	return FVector3<T>(
		v.x*m_c[0][0] + v.y*m_c[1][0] + v.z*m_c[2][0] + m_c[3][0],
		v.x*m_c[0][1] + v.y*m_c[1][1] + v.z*m_c[2][1] + m_c[3][1],
		v.x*m_c[0][2] + v.y*m_c[1][2] + v.z*m_c[2][2] + m_c[3][2]
	);
}

// ----------------------------------------------------------------
// Function:	operator *
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
FVector4<T> FMatrix4x4<T>::operator * (const FVector4<T>& v) const
{
	return FVector4<T>(
		v.x*m_c[0][0] + v.y*m_c[1][0] + v.z*m_c[2][0] + v.w*m_c[3][0],
		v.x*m_c[0][1] + v.y*m_c[1][1] + v.z*m_c[2][1] + v.w*m_c[3][1],
		v.x*m_c[0][2] + v.y*m_c[1][2] + v.z*m_c[2][2] + v.w*m_c[3][2],
		v.x*m_c[0][3] + v.y*m_c[1][3] + v.z*m_c[2][3] + v.w*m_c[3][3]
	);
}

// ----------------------------------------------------------------
// Function:	operator *
// Description: N/A
// ----------------------------------------------------------------
template <typename T2>
FVector3<T2> operator * (const FVector3<T2>& v, const FMatrix4x4<T2>& M)
{
	return FVector3<T2>(
		v.x*M.m_c[0][0] + v.y*M.m_c[0][1] + v.z*M.m_c[0][2] + M.m_c[0][3],
		v.x*M.m_c[1][0] + v.y*M.m_c[1][1] + v.z*M.m_c[1][2] + M.m_c[1][3],
		v.x*M.m_c[2][0] + v.y*M.m_c[2][1] + v.z*M.m_c[2][2] + M.m_c[2][3]
	);
}

// ----------------------------------------------------------------
// Function:	operator *
// Description: N/A
// ----------------------------------------------------------------
template <typename T2>
FVector4<T2> operator * (const FVector4<T2>& v, const FMatrix4x4<T2>& M)
{
	return FVector4<T2>(
		v.x*M.m_c[0][0] + v.y*M.m_c[0][1] + v.z*M.m_c[0][2] + v.w*M.m_c[0][3],
	    v.x*M.m_c[1][0] + v.y*M.m_c[1][1] + v.z*M.m_c[1][2] + v.w*M.m_c[1][3],
	    v.x*M.m_c[2][0] + v.y*M.m_c[2][1] + v.z*M.m_c[2][2] + v.w*M.m_c[2][3],
	    v.x*M.m_c[3][0] + v.y*M.m_c[3][1] + v.z*M.m_c[3][2] + v.w*M.m_c[3][3]
	);
}

// ----------------------------------------------------------------
// Function:	VectorMultiply3x3
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
FVector3<T> FMatrix4x4<T>::VectorMultiply3x3(const FVector3<T>& v) const
{
	return FVector3<T>(
		v.x*m_c[0][0] + v.y*m_c[1][0] + v.z*m_c[2][0],
		v.x*m_c[0][1] + v.y*m_c[1][1] + v.z*m_c[2][1],
		v.x*m_c[0][2] + v.y*m_c[1][2] + v.z*m_c[2][2]
	);
}

// ----------------------------------------------------------------
// Function:	VectorMultiply3x3Transpose
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
FVector3<T> FMatrix4x4<T>::VectorMultiply3x3Transpose(const FVector3<T>& v) const
{
	return FVector3<T>(
		v.x*m_c[0][0] + v.y*m_c[0][1] + v.z*m_c[0][2],
		v.x*m_c[1][0] + v.y*m_c[1][1] + v.z*m_c[1][2],
		v.x*m_c[2][0] + v.y*m_c[2][1] + v.z*m_c[2][2]
	);
}

// ----------------------------------------------------------------
// Function:	ConstructZero
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
void FMatrix4x4<T>::ConstructZero()
{
	FMemory::Zero(m_c, sizeof(m_c));
}

// ----------------------------------------------------------------
// Function:	ConstructIdentity
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
void FMatrix4x4<T>::ConstructIdentity()
{
	m_c[0][1] = m_c[0][2] = m_c[0][3] = 0;
	m_c[1][0] = m_c[1][2] = m_c[1][3] = 0;
	m_c[2][0] = m_c[2][1] = m_c[2][3] = 0;
	m_c[3][0] = m_c[3][1] = m_c[3][2] = 0;
	m_c[0][0] = m_c[1][1] = m_c[2][2] = m_c[3][3] = 1;
}

// ----------------------------------------------------------------
// Function:	ConstructScaling
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
void FMatrix4x4<T>::ConstructScaling(const FVector3<T>& Scaling)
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
void FMatrix4x4<T>::ConstructRotationX(T Angle)
{
	T Sin;
	T Cos;
	FMath::SinCos(Angle, Sin, Cos);

	ConstructIdentity();

	m_c[1][1] = Cos; m_c[2][1] =-Sin;
	m_c[1][2] = Sin; m_c[2][2] = Cos;
}

// ----------------------------------------------------------------
// Function:	ConstructRotationY
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
void FMatrix4x4<T>::ConstructRotationY(T Angle)
{
	T Sin;
	T Cos;
	FMath::SinCos(Angle, Sin, Cos);

	ConstructIdentity();

	m_c[0][0] = Cos; m_c[0][2] =-Sin;
	m_c[2][0] = Sin; m_c[2][2] = Cos;
}

// ----------------------------------------------------------------
// Function:	ConstructRotationZ
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
void FMatrix4x4<T>::ConstructRotationZ(T Angle)
{
	T Sin;
	T Cos;
	FMath::SinCos(Angle, Sin, Cos);


	ConstructIdentity();

	m_c[0][0] = Cos; m_c[1][0] =-Sin;
	m_c[0][1] = Sin; m_c[1][1] = Cos;
}

// ----------------------------------------------------------------
// Function:	ConstructRotationXYZ
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
void FMatrix4x4<T>::ConstructRotationXYZ(T AngleX, T AngleY, T AngleZ)
{
	ConstructRotationX(AngleX);
	RotateY(AngleY);
	RotateZ(AngleZ);
}

// ----------------------------------------------------------------
// Function:	ConstructTranslation
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
void FMatrix4x4<T>::ConstructTranslation(const FVector3<T>& Translation)
{
	ConstructIdentity();
	SetTranslation(Translation);
}

// ----------------------------------------------------------------
// Function:	Translate
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
void FMatrix4x4<T>::Translate(const FVector3<T>& Translation)
{
	FMatrix4x4<T> M;
	M.ConstructTranslation(Translation);

	*this = *this * M;
}

// ----------------------------------------------------------------
// Function:	Scale
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
void FMatrix4x4<T>::Scale(const FVector3<T>& Scaling)
{
	FMatrix4x4<T> M;
	M.ConstructScaling(Scaling);

	*this = *this * M;
}

// ----------------------------------------------------------------
// Function:	RotateX
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
void FMatrix4x4<T>::RotateX(T Angle)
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
void FMatrix4x4<T>::RotateY(T Angle)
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
void FMatrix4x4<T>::RotateZ(T Angle)
{
	FMatrix4x4<T> M;
	M.ConstructRotationZ(Angle);

	*this = *this * M;
}

// ----------------------------------------------------------------
// Function:	Rotate
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
void FMatrix4x4<T>::Rotate(const FVector3<T>& Origin, const FVector3<T>& Axis, T Angle)
{
	FQuaternion<T> Q(Axis, Angle);
	const FMatrix4x4<T> R = Q.GetMatrix();
	const FVector3<T> t = GetTranslation();

	SetTranslation(t - Origin);
	*this = R * *this;
	SetTranslation(t);
}

// ----------------------------------------------------------------
// Function:	Inverse
// Description: Code from DOOM 3 SDK
// ----------------------------------------------------------------
template <typename T>
bool FMatrix4x4<T>::Inverse()
{
	T det, invDet;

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

	det = ( - det3_201_123 * m_c[3][0] + det3_201_023 * m_c[3][1] - det3_201_013 * m_c[3][2] + det3_201_012 * m_c[3][3] );

	if ( FMath::Abs( det ) < MAT4_INVERSE_EPSILON ) {
		return false;
	}

	invDet = 1.0f / det;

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

	m_c[0][0] = - det3_213_123 * invDet;
	m_c[1][0] = + det3_213_023 * invDet;
	m_c[2][0] = - det3_213_013 * invDet;
	m_c[3][0] = + det3_213_012 * invDet;

	m_c[0][1] = + det3_203_123 * invDet;
	m_c[1][1] = - det3_203_023 * invDet;
	m_c[2][1] = + det3_203_013 * invDet;
	m_c[3][1] = - det3_203_012 * invDet;

	m_c[0][2] = + det3_301_123 * invDet;
	m_c[1][2] = - det3_301_023 * invDet;
	m_c[2][2] = + det3_301_013 * invDet;
	m_c[3][2] = - det3_301_012 * invDet;

	m_c[0][3] = - det3_201_123 * invDet;
	m_c[1][3] = + det3_201_023 * invDet;
	m_c[2][3] = - det3_201_013 * invDet;
	m_c[3][3] = + det3_201_012 * invDet;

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
//	mTranspose(Translation, Translation[0], Translation[1], Translation[2], Translation[3]);

	T Tmp;

	for (int i = 0; i < 4; i++)
	{
		for (int j = i+1; j < 4; j++)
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
		for (int j = i+1; j < 3; j++)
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
	F_VERIFY( M.Inverse() );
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
